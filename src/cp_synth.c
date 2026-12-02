/* Compodin FM1 - le son interne : FM 2 operateurs (accords), oscillateurs (arpege, basse),
 * filtre resonant par element, vibrato, echo. Entiers seulement. */
#include "cp_synth.h"
#include "fm1.h"
#include "synth_dx7.h"
#include "cp_dx7bank.h"
#include "cp_store.h"

#define VOICES 20
#define TB 10                      /* tables de 1024 points */
#define TSIZE (1 << TB)
#define ENV_ONE (1 << 24)          /* enveloppes en Q24 */
#define LEVEL 6900                 /* niveau d'une note a pleine velocite */

const char *const WAVE_NAMES[NB_WAVES] = {"sinus", "triangle", "carre", "scie"};
const char *const FM_RATIO_NAMES[NB_FM_RATIOS] = {"1/2", "1", "2", "3", "4", "5", "7"};
static const uint16_t FM_RATIOS[NB_FM_RATIOS] = {128, 256, 512, 768, 1024, 1280, 1792}; /* x 256 */

static int16_t waves[NB_WAVES][TSIZE] POOL;

typedef struct {
  uint32_t phase, mphase, inc;
  int32_t env, idx;      /* enveloppe d'amplitude et de brillance (Q24) */
  int32_t gain, gain_to; /* niveau final ; il glisse vers gain_to (relance sans clic) */
  uint8_t bright_up;     /* relance : la brillance remonte en ~2 ms au lieu de sauter */
  uint16_t left;         /* tics avant la fin de la note */
  uint8_t stage;         /* 0 libre, 1 attaque, 2 tenue, 3 relache */
  uint8_t stream, note;
  uint32_t age;
} voice_t;

static voice_t v[VOICES];
static uint32_t age_counter;
static uint32_t click_phase, click_inc;
static int32_t click_env, click_gain;
static uint32_t lfo_phase;
static int32_t flt_lp[NB_STREAMS], flt_bp[NB_STREAMS], flt_F[NB_STREAMS];
/* enveloppe de filtre par instrument (0..65536), relancee a chaque note ; derniere note (suivi du clavier) */
static int32_t fenv[NB_STREAMS];
static uint8_t fenv_up[NB_STREAMS], last_note[NB_STREAMS] = {60, 60, 60};
/* enveloppe de modulation par instrument (0..65536) : 1 attaque, 2 declin, 3 maintien, 4 relache */
static int32_t menv[NB_STREAMS];
static uint8_t menv_st[NB_STREAMS];
static void filter_trigger(int k, int note) {
  if ((unsigned)k < NB_STREAMS) fenv_up[k] = 1, last_note[k] = (uint8_t)note, menv_st[k] = 1;
}
/* LFO commun */
const char *const LFO_WAVE_NAMES[NB_LFO_WAVES] = {"sinus", "triangle", "carre", "scie", "aleatoire"};
const char *const LFO_SYNC_NAMES[NB_LFO_SYNC] = {"libre", "1/16", "1/8", "1/4", "1/2", "1 mesure", "2 mesures", "4 mesures"};
static const uint8_t LFO_SYNC_Q4[NB_LFO_SYNC] = {0, 1, 2, 4, 8, 16, 32, 64}; /* duree en quarts de temps */
static uint32_t lfo_ph, lfo_rnd = 12345;
static int32_t lfo_out, lfo_hold; /* valeur du LFO (Q15) ; aleatoire : valeur tenue */
static int32_t mod_cut[NB_STREAMS]; /* decalage de cutoff venu de la modulation (crans) */
int synth_lfo_hz100(int rate) { /* 0,1 Hz x 1,055^rate : 0,1 .. ~21 Hz */
  int h = 10;
  for (int i = 0; i < rate; i++) h += h * 55 / 1000 + (i & 1);
  return h;
}
void synth_lfo_reset(void) { lfo_ph = 0; }
static void lfo_step(const sound_t *snd, uint32_t frames, int tempo) {
  uint32_t inc;
  int q4 = LFO_SYNC_Q4[snd->lfo_sync % NB_LFO_SYNC];
  if (q4) /* synchro : une periode = q4 quarts de temps ; 2^32 / (q4/4 x 60/tempo x 44100) par echantillon */
    inc = 6493u * (uint32_t)(tempo < 30 ? 30 : tempo) / (uint32_t)q4; /* 2^32 / (60 x 44100 / 4) = 6492,8 */
  else
    inc = 973u * (uint32_t)synth_lfo_hz100(snd->lfo_rate); /* 2^32 / 44100 / 100 = 973,9 par centieme de Hz */
  uint32_t old = lfo_ph;
  lfo_ph += inc * frames;
  if (lfo_ph < old) { /* un tour : nouvelle valeur aleatoire */
    lfo_rnd = lfo_rnd * 1103515245u + 12345u;
    lfo_hold = (int32_t)(lfo_rnd >> 16 & 0xFFFF) - 32768;
  }
  switch (snd->lfo_wave) {
    case 1: lfo_out = lfo_ph < 0x80000000u ? (int32_t)(lfo_ph >> 15) - 32768 : 98303 - (int32_t)(lfo_ph >> 15); break;
    case 2: lfo_out = lfo_ph < 0x80000000u ? 32767 : -32767; break;
    case 3: lfo_out = (int32_t)(lfo_ph >> 16) - 32768; break;
    case 4: lfo_out = lfo_hold; break;
    default: lfo_out = sine(lfo_ph); break;
  }
}
#define ECHO_MAX 25000 /* echo a demi-cadence (22 kHz) : 0,75 temps a 40 BPM */
static int16_t echo_buf[ECHO_MAX] POOL;
/* temps de l'echo, en quarts de temps (noire = 4) */
static const uint8_t ECHO_Q4[NB_ECHO_TIMES] = {1, 2, 3, 4, 6, 8};
const char *const ECHO_TIME_NAMES[NB_ECHO_TIMES] = {"1/16", "1/8", "1/8 pointee", "1/4", "1/4 pointee", "1/2"};
/* chorus : une ligne de 23 ms, deux lectures balayees (gauche, droite) */
#define CHO_MAX 1024
static int16_t cho_buf[CHO_MAX] POOL;
static uint32_t cho_pos, cho_phase;
static int32_t echo_acc;
static uint8_t echo_odd;
static int32_t echo_pos, echo_damp;
static int32_t bus[NB_STREAMS][256];
static void filter_init(void);

static void ms_init(void);
/* ======================================================================== moteur DX7 (FM1 Open de M-VAVE)
 * Un moteur par element (ses voix lui sont reservees). Il calcule par blocs de 64 echantillons : on les garde
 * dans dxbuf et on les verse dans le bus au fil des appels (les debuts de notes tombent sur ce pas de 1,5 ms). */
#define DX_BLOCK 64
#define DX_HELD 16
#define DX_SHIFT 10 /* sortie Q24 -> notre echelle */
typedef struct {
  synth_dx7_t *dx;
  uint8_t patch[156];
  int16_t cur;        /* son charge (-1 : aucun) */
  uint8_t mod, env_on, env[4], voices, key[9], mono, glide, gleg;
  int16_t bend; /* hauteur envoyee (pitch bend, +-12 demi-tons) */
  int32_t buf[DX_BLOCK];
  int bpos, gain;
  struct {
    uint8_t note;
    uint16_t left; /* tics avant la fin (0 : tenue) */
  } held[DX_HELD];
  uint8_t nheld;
} dxs_t;
static dxs_t dxs[NB_STREAMS];
static int32_t mod_bend[NB_STREAMS]; /* hauteur venue de la modulation, en pas de pitch bend (8192 = 12 demi-tons) */
/* Harmodin v0.26 : PUNCH IN */
static int pn_mute, pn_throw, pn_bend;           /* les consignes (synth_punch) */
static int32_t pn_mg[NB_STREAMS] = {32768, 32768, 32768}; /* gain de chaque instrument, Q15 */
static int32_t pn_td;                            /* THROW, Q15, en rampe */
void synth_punch(int mute_mask, int throw_pct, int bend_cents) {
  pn_mute = mute_mask, pn_throw = throw_pct, pn_bend = bend_cents;
}
static const sound_t *cur_snd;
static int dx_ok;

int synth_dx7_ok(void) { return dx_ok; }
/* ---- la banque : 0 .. DX7_FACT_N-1 = sons d'usine (128-143 : places du pack 8-bit retire) ; puis U1-U16 = sons retouches (flash) */
static volatile uint8_t bank_gen;
void synth_bank_changed(void) { bank_gen++; }
int synth_patch_count(void) { return DX7_BANK_N + STORE_USER; }
int synth_patch_valid(int i) { return i >= 0 && (i < DX7_FACT_N || (i >= DX7_BANK_N && i < DX7_BANK_N + STORE_USER && store_user(i - DX7_BANK_N))); }
static const uint8_t *patch_src(int i) {
  if (i >= 0 && i < DX7_FACT_N) return DX7_BANK[i];
  if (i < DX7_BANK_N) return DX7_BANK[0]; /* (v0.38 : l'ancien pack 8-bit) */
  const uint8_t *u = store_user(i - DX7_BANK_N);
  return u ? u : DX7_BANK[0];
}
const char *synth_patch_name(int i, char *o) {
  const uint8_t *p = patch_src(i);
  int n = 10;
  for (int k = 0; k < 10; k++) o[k] = (char)(p[145 + k] >= 32 && p[145 + k] < 127 ? p[145 + k] : ' ');
  while (n > 0 && o[n - 1] == ' ') n--;
  o[n] = 0;
  return o;
}
/* porteurs par algorithme (tires de la table de dx7core.c ; bit i = i-eme bloc du son, OP6 d'abord) */
static const uint8_t CARRIERS[32] = {0x28, 0x28, 0x24, 0x24, 0x2a, 0x2a, 0x28, 0x28, 0x28, 0x24, 0x24,
                                     0x28, 0x28, 0x28, 0x28, 0x20, 0x20, 0x20, 0x26, 0x34, 0x36, 0x2e,
                                     0x36, 0x3e, 0x3e, 0x34, 0x34, 0x29, 0x3a, 0x39, 0x3e, 0x3f};
int synth_carriers(int alg) { return CARRIERS[alg & 31]; }
static int clamp99(int v) { return v < 0 ? 0 : v > 99 ? 99 : v; }
/* le son de l'element k avec ses retouches : Brillance = niveau des modulateurs, Feedback, Algorithme ;
 * Harmodin v0.28 : Attaque / Declin / Maintien / Relache ne touchent plus que les PORTEURS (l'enveloppe de volume du
 * son), plus les modulateurs (qui font le timbre) : vitesses R1, R2 + R3, R4 (+ = plus lent) et niveau L3 */
void synth_patch_build(int k, const sound_t *snd, uint8_t *out) {
  const uint8_t *src = patch_src(snd->patch[k] < DX7_BANK_N + STORE_USER ? snd->patch[k] : 0);
  for (int i = 0; i < 155; i++) out[i] = src[i] & 0x7F;
  if (snd->e_alg[k] < 32) out[134] = snd->e_alg[k];
  if (snd->e_fb[k] < 8) out[135] = snd->e_fb[k];
  int car = CARRIERS[out[134] & 31];
  for (int op = 0; op < 6; op++) {
    uint8_t *o = out + op * 21;
    if (!(car >> op & 1)) {
      o[16] = (uint8_t)clamp99(o[16] + snd->e_bright[k]);
      continue;
    }
    o[0] = (uint8_t)clamp99(o[0] - snd->e_atk[k]);
    o[1] = (uint8_t)clamp99(o[1] - snd->e_dec[k]), o[2] = (uint8_t)clamp99(o[2] - snd->e_dec[k]);
    o[3] = (uint8_t)clamp99(o[3] - snd->e_rel[k]);
    o[6] = (uint8_t)clamp99(o[6] + snd->e_sus[k]);
  }
}
static void dx_send(dxs_t *d, uint8_t a, uint8_t b, uint8_t c) {
  uint8_t m[3] = {a, b, c};
  synth_dx7_midi(d->dx, d->patch, m, 3);
}
static void dx_note_off(dxs_t *d, int i) {
  dx_send(d, 0x80, d->held[i].note, 0);
  d->held[i] = d->held[--d->nheld];
}
/* le son, la modulation (molette) et l'enveloppe ajoutee suivent les reglages */
static void dx_sync(int k) {
  dxs_t *d = &dxs[k];
  const sound_t *s = cur_snd;
  if (!d->dx || !s) return;
  /* le son ou ses retouches ont change : on le refait (les notes deja jouees gardent le leur) */
  uint8_t key[9] = {s->patch[k], (uint8_t)s->e_bright[k], (uint8_t)s->e_atk[k], (uint8_t)s->e_dec[k],
                    (uint8_t)s->e_rel[k], s->e_fb[k], s->e_alg[k], bank_gen, (uint8_t)s->e_sus[k]};
  int same = d->cur >= 0;
  for (int i = 0; i < 9 && same; i++) same = d->key[i] == key[i];
  if (!same) {
    synth_patch_build(k, s, d->patch);
    d->patch[155] = 0x3F; /* les 6 operateurs */
    for (int i = 0; i < 9; i++) d->key[i] = key[i];
    if (d->cur != s->patch[k]) synth_dx7_lfo_reset(d->dx, d->patch);
    d->cur = (int16_t)s->patch[k];
  }
  if (k == ST_CHORD) {
    int nv = s->dx_voices ? s->dx_voices : SYNTH_DX7_VOICES_CHORD;
    if (nv != d->voices) d->voices = (uint8_t)nv, synth_dx7_limit(d->dx, (unsigned)nv);
  }
  int m = (s->mod_on >> k & 1) && s->dx_wheel ? s->mod : 0; /* KNOB3 -> molette DX7 : instruments choisis */
  uint8_t mono = (uint8_t)(s->mono >> k & 1), gl = s->glide[k], gf = (uint8_t)(s->glide_leg >> k & 1);
  if (mono != d->mono || gl != d->glide || gf != d->gleg) {
    if (mono != d->mono) synth_dx7_all_notes_off(d->dx);
    synth_dx7_set_poly_mode(d->dx, mono), synth_dx7_set_glide(d->dx, gl, gf);
    d->mono = mono, d->glide = gl, d->gleg = gf;
  }
  if (m != d->mod) d->mod = (uint8_t)m, dx_send(d, 0xB0, 1, (uint8_t)(m * 127 / 100));
}
/* v0.12 : le DX7 joue tout (nos oscillateurs et la FM 2 op. sont mis de cote : ils ne servent plus que si le DX7
 * n'a pas pu demarrer) */
static int is_dx(int k) { return (void)k, cur_snd && dx_ok; }
static void dx_note(int k, int note, int vel, int dur, int gain) {
  dxs_t *d = &dxs[k];
  dx_sync(k);
  filter_trigger(k, note);
  for (int i = 0; i < d->nheld; i++)
    if (d->held[i].note == note) {
      dx_note_off(d, i);
      break;
    }
  if (d->nheld >= DX_HELD) dx_note_off(d, 0);
  dx_send(d, 0x90, (uint8_t)note, (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel));
  d->held[d->nheld].note = (uint8_t)note, d->held[d->nheld].left = (uint16_t)(dur > 0 && dur < 60000 ? dur : 0);
  d->nheld++;
  d->gain = gain;
}
static void dx_init(void) {
  for (int k = 0; k < NB_STREAMS; k++) {
    dxs[k].dx = synth_dx7_create(k == ST_CHORD ? SYNTH_DX7_VOICES_CHORD : SYNTH_DX7_VOICES_OTHER, 44100, DX_BLOCK);
    dxs[k].cur = -1, dxs[k].bpos = DX_BLOCK, dxs[k].mod = 255, dxs[k].env_on = 255, dxs[k].gain = 80, dxs[k].bend = 8192;
    dxs[k].mono = 255;
    if (dxs[k].dx) synth_dx7_set_pitch_bend_range(dxs[k].dx, 12, 12); /* la modulation de hauteur passe par la */
    if (!dxs[k].dx) return;
  }
  dx_ok = 1;
}
/* verse n echantillons du moteur DX7 de l'element k dans b */
static void dx_render(int k, int32_t *b, uint32_t n) {
  dxs_t *d = &dxs[k];
  int32_t g = d->gain;
  for (uint32_t f = 0; f < n; f++) {
    if (d->bpos >= DX_BLOCK) {
      int pb = 8192 + mod_bend[k];
      pb = pb < 0 ? 0 : pb > 16383 ? 16383 : pb;
      if (pb != d->bend) d->bend = (int16_t)pb, dx_send(d, 0xE0, (uint8_t)(pb & 127), (uint8_t)(pb >> 7));
      for (int i = 0; i < DX_BLOCK; i++) d->buf[i] = 0;
      synth_dx7_render(d->dx, d->buf, DX_BLOCK);
      d->bpos = 0;
    }
    b[f] += (d->buf[d->bpos++] >> DX_SHIFT) * g / 100;
  }
}
void synth_sound(const sound_t *snd) {
  cur_snd = snd;
  if (dx_ok)
    for (int k = 0; k < NB_STREAMS; k++) dx_sync(k);
}

void synth_init(void) {
  ms_init();
  dx_init();
  static int32_t acc[TSIZE] POOL;
  for (int w = 0; w < NB_WAVES; w++) {
    int32_t peak = 1;
    for (int i = 0; i < TSIZE; i++) {
      int32_t x = 0;
      uint32_t ph = (uint32_t)i << (32 - TB);
      if (w == WAVE_SINE) {
        x = sine(ph);
      } else { /* formes "douces" : 15 harmoniques au plus (pas de repliement dans le grave et le medium) */
        for (int h = 1; h <= 15; h++) {
          if (w != WAVE_SAW && !(h & 1)) continue;
          int32_t a = 32767 / h;
          if (w == WAVE_TRI) a = 32767 / (h * h) * ((h / 2) % 2 ? -1 : 1);
          x += sine(ph * (uint32_t)h) * a / 32767;
        }
      }
      acc[i] = x;
      if (x > peak) peak = x;
      if (-x > peak) peak = -x;
    }
    for (int i = 0; i < TSIZE; i++) waves[w][i] = (int16_t)(acc[i] * 32767 / peak);
  }
  for (int i = 0; i < VOICES; i++) v[i].stage = 0;
  filter_init();
}

void synth_note(int stream, int note, int vel, int dur, int gain) {
  if (note < 0 || note > 127) return;
  filter_trigger(stream, note);
  if (is_dx(stream)) {
    dx_note(stream, note, vel, dur, gain);
    return;
  }
  voice_t *best = 0;
  for (int i = 0; i < VOICES; i++) /* la meme note du meme element : on la relance */
    if (v[i].stage && v[i].stream == stream && v[i].note == note) best = &v[i];
  if (!best)
    for (int i = 0; i < VOICES; i++)
      if (!v[i].stage) {
        best = &v[i];
        break;
      }
  if (!best) { /* plus de voix libre : on reprend la plus ancienne */
    best = &v[0];
    for (int i = 1; i < VOICES; i++)
      if (v[i].age < best->age) best = &v[i];
  }
  if (!best->stage) best->phase = 0, best->mphase = 0, best->env = 0;
  best->inc = note_inc(note);
  int32_t g = LEVEL * vel / 127 * gain / 100;
  if (stream == ST_CHORD) g = g * 3 / 4; /* les accords ont beaucoup de notes */
  /* une voix qui sonne deja (meme note relancee, ou voix reprise) : niveau et brillance glissent, sinon clic */
  if (best->stage) {
    best->gain_to = g, best->bright_up = 1;
  } else {
    best->gain = best->gain_to = g, best->idx = ENV_ONE, best->bright_up = 0;
  }
  best->left = (uint16_t)(dur < 1 ? 1 : dur);
  best->stage = 1;
  best->stream = (uint8_t)stream, best->note = (uint8_t)note;
  best->age = ++age_counter;
}

void synth_click(int accent) {
  click_phase = 0;
  click_inc = note_inc(accent ? 96 : 89);
  click_env = ENV_ONE;
  click_gain = accent ? 5000 : 3000;
}

void synth_tick(void) {
  for (int i = 0; i < VOICES; i++)
    if ((v[i].stage == 1 || v[i].stage == 2) && v[i].left && --v[i].left == 0) v[i].stage = 3;
  if (dx_ok)
    for (int k = 0; k < NB_STREAMS; k++)
      for (int i = 0; i < dxs[k].nheld; i++)
        if (dxs[k].held[i].left && --dxs[k].held[i].left == 0) dx_note_off(&dxs[k], i--);
}

void synth_release(int stream, int note) {
  if (dx_ok && stream >= 0 && stream < NB_STREAMS)
    for (int i = 0; i < dxs[stream].nheld; i++)
      if (dxs[stream].held[i].note == note) dx_note_off(&dxs[stream], i--);
  for (int i = 0; i < VOICES; i++)
    if (v[i].stage && v[i].stage != 3 && v[i].stream == stream && v[i].note == note) v[i].stage = 3;
}

void synth_all_off(void) {
  for (int i = 0; i < VOICES; i++)
    if (v[i].stage) v[i].stage = 3;
  if (dx_ok)
    for (int k = 0; k < NB_STREAMS; k++) {
      while (dxs[k].nheld) dx_note_off(&dxs[k], 0);
      synth_dx7_all_notes_off(dxs[k].dx);
    }
}

int synth_active(void) {
  int n = 0;
  for (int i = 0; i < VOICES; i++) n += v[i].stage != 0;
  return n;
}

/* coefficient d'une enveloppe exponentielle (Q24 par echantillon) pour une constante de temps en ms */
static int32_t coef_ms(int ms) { return 380435 / (ms < 1 ? 1 : ms); }
/* 0-100 -> 10 ms ... ~6 s (courbe exponentielle, x 1,06 par cran) : table remplie par synth_init */
static int16_t ms_tab[101];
static void ms_init(void) {
  int ms = 10;
  for (int i = 0; i <= 100; i++) ms_tab[i] = (int16_t)ms, ms += ms * 6 / 100 + 1;
}
static int time_ms(int p) { return ms_tab[p < 0 ? 0 : p > 100 ? 100 : p]; }
int synth_time_ms(int p) { return time_ms(p); }
static inline int16_t tab(const int16_t *t, uint32_t ph) { return t[ph >> (32 - TB)]; }

/* coefficient f du filtre (Q14) pour un cutoff 0-100 : 60 Hz ... 12 kHz (filtre calcule 2 fois par echantillon)
 * f = 2 sin(pi fc / 2fs) ; sine() fait un tour sur 2^32, donc pi x correspond a la phase x 2^31 */
static int32_t f_tab[101];
static void filter_init(void) {
  uint32_t fc = 60u << 8; /* Hz en Q8 */
  for (int c = 0; c <= 100; c++) {
    uint32_t ph = fc * 95u;  /* (fc / 2fs) x 2^31 = fc_Q8 x 2^23 / 88200 */
    f_tab[c] = sine(ph);     /* 2 x sin en Q14 = sin en Q15 : meme nombre */
    fc = fc * 1081u / 1024u; /* x 2^(7,64 / 100) par cran */
  }
}

static void voice_render(voice_t *x, const sound_t *snd, int32_t *dst, uint32_t frames, int32_t vib) {
  int s = x->stream;
  /* attaque : le temps affiche est celui pour atteindre le sommet (~2,2 constantes de temps) */
  int32_t a_k = coef_ms((time_ms(snd->attack[s]) - 8) * 10 / 22), r_k = coef_ms(time_ms(snd->release[s]) / 3 + 5);
  int32_t d_k = coef_ms(time_ms(snd->decay[s]));
  int32_t sustain = (ENV_ONE / 100) * (snd->sustain[s] > 100 ? 100 : snd->sustain[s]);
  int32_t ik = coef_ms(time_ms(snd->fm_decay) / 2 + 20);
  uint32_t inc = (uint32_t)((int32_t)x->inc + (int32_t)(((int64_t)x->inc * vib) >> 32));
  uint32_t minc = (uint32_t)(((uint64_t)inc * FM_RATIOS[snd->fm_ratio % NB_FM_RATIOS]) >> 8);
  int32_t ipeak = snd->fm_index * 834; /* brillance 100 : indice 4 (x 20861 par radian / 100) */
  const int16_t *wt = waves[s == ST_CHORD ? WAVE_SINE : snd->wave[s] % NB_WAVES];
  for (uint32_t f = 0; f < frames; f++) {
    if (x->stage == 1) {
      x->env += (int32_t)(((int64_t)(ENV_ONE + ENV_ONE / 8 - x->env) * a_k) >> 24);
      if (x->env >= ENV_ONE) x->env = ENV_ONE, x->stage = 2;
    } else if (x->stage == 2) {
      x->env += (int32_t)(((int64_t)(sustain - x->env) * d_k) >> 24);
    } else {
      x->env -= (int32_t)(((int64_t)x->env * r_k) >> 24);
      if (x->env < 4096) {
        x->stage = 0, x->env = 0;
        break;
      }
    }
    int32_t smp;
    if (x->gain != x->gain_to) x->gain += (x->gain_to - x->gain) / 64 + (x->gain_to > x->gain ? 1 : -1);
    if (s == ST_CHORD) { /* FM : la porteuse lue a une phase deplacee par le modulateur */
      if (x->bright_up) {
        x->idx += (ENV_ONE - x->idx) >> 6; /* ~1,5 ms */
        if (x->idx >= ENV_ONE - ENV_ONE / 64) x->bright_up = 0;
      } else {
        x->idx -= (int32_t)(((int64_t)(x->idx - ENV_ONE * 3 / 10) * ik) >> 24);
      }
      int32_t m = tab(waves[WAVE_SINE], x->mphase);
      int32_t I = (int32_t)(((int64_t)ipeak * (x->idx >> 8)) >> 16);
      smp = tab(wt, x->phase + (uint32_t)((int64_t)m * I));
      x->mphase += minc;
    } else {
      smp = tab(wt, x->phase);
    }
    x->phase += inc;
    smp = (int32_t)(((int64_t)smp * x->gain) >> 15);
    smp = (int32_t)(((int64_t)smp * (x->env >> 9)) >> 15);
    dst[f] += smp;
  }
}

/* filtre d'etat (Chamberlin), 2 passes par echantillon, un par instrument.
 * Cutoff = KNOB1 + decalage de l'instrument + enveloppe de filtre + suivi du clavier (1 cran ~ 0,9 demi-ton) ;
 * resonance = KNOB2 + decalage. Le coefficient glisse sur le bloc (pas de marches). Type : passe-bas (100 =
 * ouvert), passe-haut, passe-bande ; 0 = coupe. */
static void filter(int k, int32_t *b, uint32_t frames, const sound_t *snd) {
  int type = snd->f_type[k];
  /* l'enveloppe avance d'un bloc : montee en Attaque, puis descente en Declin */
  if (fenv_up[k]) {
    int32_t st = (int32_t)(65536u * frames / (44u * (uint32_t)time_ms(snd->f_att[k]) + 1u));
    fenv[k] += st > 0 ? st : 1;
    if (fenv[k] >= 65536) fenv[k] = 65536, fenv_up[k] = 0;
  } else if (fenv[k] > 0) {
    int32_t d = fenv[k] * (int32_t)frames / (44 * time_ms(snd->f_dec[k]) + 1); /* < 2^24 : en 32 bits */
    fenv[k] -= d > 0 ? d : 1;
    if (fenv[k] < 0) fenv[k] = 0;
  }
  if (!type) return;
  int c = snd->cutoff + snd->f_cut[k] + (snd->f_env[k] * fenv[k] >> 16) + (last_note[k] - 60) * snd->f_kt[k] / 100 + mod_cut[k];
  c = c < 0 ? 0 : c > 100 ? 100 : c;
  int r = snd->reso + snd->f_res[k];
  r = r < 0 ? 0 : r > 100 ? 100 : r;
  if (type == 1 && c >= 100 && flt_F[k] == f_tab[100]) return; /* passe-bas grand ouvert */
  int32_t F1 = f_tab[c], F0 = flt_F[k] ? flt_F[k] : F1, Q = 16384 * 14 / 10 - 16384 * 13 / 10 * r / 100;
  int32_t dF = (F1 - F0) / (int32_t)frames;
  int32_t lp = flt_lp[k], bp = flt_bp[k], F = F0;
  for (uint32_t i = 0; i < frames; i++) {
    int32_t hp = 0;
    F += dF;
    for (int p = 0; p < 2; p++) {
      lp += (int32_t)(((int64_t)F * bp) >> 14);
      hp = b[i] - lp - (int32_t)(((int64_t)Q * bp) >> 14);
      bp += (int32_t)(((int64_t)F * hp) >> 14);
      if (bp > 400000) bp = 400000;
      if (bp < -400000) bp = -400000;
    }
    if (lp > 200000) lp = 200000;
    if (lp < -200000) lp = -200000;
    b[i] = type == 1 ? lp : type == 2 ? (hp > 200000 ? 200000 : hp < -200000 ? -200000 : hp) : bp / 2;
  }
  flt_lp[k] = lp, flt_bp[k] = bp, flt_F[k] = F1;
}

/* ---- reverbe : 4 filtres en peigne amortis + 2 passe-tout par cote, a demi-cadence (22 kHz), ~9 Ko */
#define RV_N 4
static const uint16_t RV_COMB[RV_N] = {837, 891, 958, 1017};
static const uint16_t RV_AP[4] = {278, 170, 220, 112}; /* gauche : 0, 1 ; droite : 2, 3 */
static int16_t rv_cbuf[837 + 891 + 958 + 1017] POOL;
static int16_t rv_abuf[278 + 170 + 220 + 112] POOL;
static uint16_t rv_cpos[RV_N], rv_apos[4];
static int32_t rv_cflt[RV_N], rv_acc, rv_L, rv_R, rv_pL, rv_pR;
static uint8_t rv_odd;
static int16_t *rv_comb_at(int i) {
  int o = 0;
  for (int k = 0; k < i; k++) o += RV_COMB[k];
  return rv_cbuf + o;
}
static int16_t *rv_ap_at(int i) {
  int o = 0;
  for (int k = 0; k < i; k++) o += RV_AP[k];
  return rv_abuf + o;
}
static int16_t sat16(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v); }
static int32_t allpass(int i, int32_t x) {
  int16_t *b = rv_ap_at(i);
  int32_t y = b[rv_apos[i]];
  b[rv_apos[i]] = sat16(x + (y >> 1));
  if (++rv_apos[i] >= RV_AP[i]) rv_apos[i] = 0;
  return y - x;
}
/* un echantillon (demi-cadence) : x en entree, sorties dans rv_L / rv_R */
static void reverb_step(int32_t x, int32_t fb, int32_t damp) {
  int32_t c[RV_N];
  for (int i = 0; i < RV_N; i++) {
    int16_t *b = rv_comb_at(i);
    int32_t y = b[rv_cpos[i]];
    rv_cflt[i] = (y * (32768 - damp) + rv_cflt[i] * damp) >> 15;
    b[rv_cpos[i]] = sat16(x + ((rv_cflt[i] * fb) >> 15));
    if (++rv_cpos[i] >= RV_COMB[i]) rv_cpos[i] = 0;
    c[i] = y;
  }
  int32_t l = (c[0] - c[1] + c[2] - c[3]) >> 1, r = (c[0] + c[1] - c[2] - c[3]) >> 1;
  rv_L = allpass(1, allpass(0, l)), rv_R = allpass(3, allpass(2, r));
}

/* ---- effets */
#define SAT_T 8000 /* plafond de la saturation */
static void saturate(int32_t *b, uint32_t frames, const sound_t *snd) {
  int32_t g = 256 + snd->drv_amt * 18, lv = snd->drv_level; /* gain Q8 : 1x .. 8x */
  for (uint32_t i = 0; i < frames; i++) {
    int32_t u = (int32_t)((int64_t)b[i] * g >> 8);
    u = u > 60000 ? 60000 : u < -60000 ? -60000 : u;
    int32_t x = (u * 131) >> 8; /* Q12, 1.0 = plafond (4096 / 8000 ~ 131 / 256) */
    int32_t y;
    if (x >= 6144) y = 4096;
    else if (x <= -6144) y = -4096;
    else y = x - ((x * x >> 12) * x >> 12) * 4 / 27;
    b[i] = (y * 125 >> 6) * lv / 50; /* x SAT_T / 4096 */
  }
}
/* une lecture du chorus : retard 12 ms + sinus x profondeur, interpole */
static int32_t cho_tap(uint32_t pos, uint32_t ph, int32_t dep) {
  int32_t dq8 = (529 << 8) + ((sine(ph) * dep) >> 7); /* echantillons, Q8 */
  int32_t di = dq8 >> 8, fr = dq8 & 255;
  int32_t a = cho_buf[(pos - (uint32_t)di) & (CHO_MAX - 1)], c = cho_buf[(pos - (uint32_t)di - 1) & (CHO_MAX - 1)];
  return a + (((c - a) * fr) >> 8);
}

void synth_render(int32_t *out, uint32_t frames, const sound_t *snd, int tempo) {
  if (!frames) return;
  if (frames > 256) frames = 256;
  /* vibrato : LFO sinus a ~5 Hz, +-3 % au maximum (Modulation) */
  int32_t lfo = sine(lfo_phase);
  lfo_phase += (uint32_t)(5u * 97391u) * frames; /* 2^32 / 44100 = 97391 par Hz */
  int32_t vib = (int32_t)(((int64_t)lfo * snd->mod * 39));
  for (int k = 0; k < NB_STREAMS; k++)
    for (uint32_t f = 0; f < frames; f++) bus[k][f] = 0;
  for (int i = 0; i < VOICES; i++)
    if (v[i].stage) voice_render(&v[i], snd, bus[v[i].stream], frames, vib);
  if (dx_ok) /* moteur DX7 : on le fait tourner meme sans notes, pour finir les relaches */
    for (int k = 0; k < NB_STREAMS; k++)
      dx_render(k, bus[k], frames);
  for (int k = 0; k < NB_STREAMS; k++) { /* Harmodin v0.26 : un instrument coupe (PUNCH IN), rampe de 2,9 ms */
    int32_t t = pn_mute >> k & 1 ? 0 : 32768, g = pn_mg[k];
    if (g == 32768 && t == 32768) continue;
    for (uint32_t f = 0; f < frames; f++) {
      g += t > g ? (t - g > 256 ? 256 : t - g) : (g - t > 256 ? -256 : t - g);
      bus[k][f] = (int32_t)(((int64_t)bus[k][f] * g) >> 15);
    }
    pn_mg[k] = g;
  }
  /* ---- modulation : LFO commun + enveloppe de chaque instrument -> hauteur (pitch bend) et cutoff */
  lfo_step(snd, frames, tempo);
  for (int k = 0; k < NB_STREAMS; k++) {
    int gate = dxs[k].nheld > 0;
    int32_t A = 44 * time_ms(snd->me_att) + 1, D = 44 * time_ms(snd->me_dec) + 1, R = 44 * time_ms(snd->me_rel) + 1;
    int32_t S = 655 * snd->me_sus; /* 0..65500 */
    int32_t f = (int32_t)frames;
    switch (menv_st[k]) {
      case 1: menv[k] += 65536 * f / A + 1; if (menv[k] >= 65536) menv[k] = 65536, menv_st[k] = 2; break;
      case 2: menv[k] -= (65536 - S) * f / D + 1; if (menv[k] <= S) menv[k] = S, menv_st[k] = 3; break;
      case 3: if (!gate) menv_st[k] = 4; break;
      case 4: menv[k] -= 65536 * f / R + 1; if (menv[k] <= 0) menv[k] = 0, menv_st[k] = 0; break;
      default: break;
    }
    if (menv_st[k] && menv_st[k] < 4 && !gate && menv_st[k] != 1) menv_st[k] = 4;
    if (!(snd->mod_on >> k & 1)) {
      mod_bend[k] = 0, mod_cut[k] = 0;
      continue;
    }
    /* hauteur en cents : LFO (profondeur^2, x KNOB3) +- enveloppe ; 1200 cents = 8192 pas de pitch bend */
    int32_t lp = snd->lfo_pitch * snd->lfo_pitch * 12 / 100 * snd->mod / 100; /* cents max */
    int32_t ep = snd->env_pitch * (snd->env_pitch < 0 ? -snd->env_pitch : snd->env_pitch) * 12 / 100;
    int32_t cents = (lfo_out * lp >> 15) + (int32_t)(((int64_t)menv[k] * ep) >> 16);
    mod_bend[k] = cents * 8192 / 1200;
    /* cutoff : +-50 crans au maximum */
    mod_cut[k] = (lfo_out * snd->lfo_cut / 100 * snd->mod / 100 * 50 >> 15) + (menv[k] * snd->env_cut / 2 >> 16); /* < 2^23 : en 32 bits */
  }
  for (int k = 0; k < NB_STREAMS; k++) mod_bend[k] += pn_bend * 8192 / 1200; /* Harmodin v0.26 : PUNCH IN, la quinte */
  /* departs pris avant le filtre : une copie du son brut */
  static int32_t pre[NB_STREAMS][256];
  int need_pre = (snd->echo_pre || snd->rev_pre) && (snd->send > 0);
  if (need_pre)
    for (int k = 0; k < NB_STREAMS; k++)
      for (uint32_t f = 0; f < frames; f++) pre[k][f] = bus[k][f];
  for (int k = 0; k < NB_STREAMS; k++) filter(k, bus[k], frames, snd);
  /* clic du metronome (hors filtre) */
  int32_t clk[256];
  for (uint32_t f = 0; f < frames; f++) {
    clk[f] = 0;
    if (click_env > 0) {
      clk[f] = (int32_t)(((int64_t)sine(click_phase) * click_gain) >> 15);
      clk[f] = (int32_t)(((int64_t)clk[f] * (click_env >> 9)) >> 15);
      click_phase += click_inc;
      click_env -= ENV_ONE / 900;
    }
  }
  /* ---- effets : saturation (par element), chorus (stereo), echo ; *_on = elements concernes */
  /* saturation : gain d'entree 1x..8x, courbe douce x - 4/27 x^3 (plafond SAT_T), puis niveau */
  if (snd->drv_amt)
    for (int k = 0; k < NB_STREAMS; k++)
      if (snd->drv_on >> k & 1) saturate(bus[k], frames, snd);
  /* echo : la ligne garde un echantillon sur deux (moyenne de deux) : moitie moins de memoire */
  int32_t len = (int32_t)(330750u * ECHO_Q4[snd->echo_time % NB_ECHO_TIMES] / (uint32_t)(tempo < 40 ? 40 : tempo));
  if (len >= ECHO_MAX - 1) len = ECHO_MAX - 2; /* trop long a ce tempo : raccourci */
  int32_t tone = 4 + snd->echo_tone * 60 / 100, fb = snd->echo_fb > 95 ? 95 : snd->echo_fb; /* tonalite : Q6 */
  /* chorus : 12 ms +- jusqu'a 4 ms, 0,1 a 5 Hz ; les deux lectures sont a 90 degres */
  int32_t cdep = 176 * snd->cho_depth / 100, cmix = snd->cho_mix;
  int32_t rmix = snd->rev_mix, rfb = 22938 + snd->rev_size * 92, rdamp = 22938 - snd->rev_tone * 213; /* Q15 */
  uint32_t cinc = 97391u * (10u + snd->cho_rate * 490u / 100u) / 100u;
  for (uint32_t f = 0; f < frames; f++) {
    int32_t b0 = bus[0][f], b1 = bus[1][f], b2 = bus[2][f];
    int32_t dry = b0 + b1 + b2;
    int32_t L = dry, R = dry;
    if (cmix) {
      int32_t c = (snd->cho_on & 1 ? b0 : 0) + (snd->cho_on & 2 ? b1 : 0) + (snd->cho_on & 4 ? b2 : 0);
      cho_buf[cho_pos] = (int16_t)(c > 32767 ? 32767 : c < -32767 ? -32767 : c);
      int32_t wl = cho_tap(cho_pos, cho_phase, cdep), wr = cho_tap(cho_pos, cho_phase + 0x40000000u, cdep);
      cho_pos = (cho_pos + 1) & (CHO_MAX - 1), cho_phase += cinc;
      /* le son direct un peu baisse, les deux lectures ecartees a gauche et a droite */
      L += -c * cmix / 400 + wl * cmix / 100;
      R += -c * cmix / 400 + wr * cmix / 100;
    }
    /* departs : quantite par instrument (avant ou apres le filtre) x KNOB4 (Send) */
    int32_t e0 = snd->echo_pre ? pre[0][f] : b0, e1 = snd->echo_pre ? pre[1][f] : b1, e2 = snd->echo_pre ? pre[2][f] : b2;
    int32_t ein = (e0 * snd->s_echo[0] + e1 * snd->s_echo[1] + e2 * snd->s_echo[2]) / 100;
    int32_t rd = echo_pos - len, rd2;
    if (rd < 0) rd += ECHO_MAX;
    rd2 = rd + 1 >= ECHO_MAX ? 0 : rd + 1;
    int32_t d = echo_odd ? (echo_buf[rd] + echo_buf[rd2]) / 2 : echo_buf[rd];
    echo_damp += ((d - echo_damp) * tone) >> 6;
    int32_t w = ein * snd->send / 100 + echo_damp * fb / 100;
    { /* Harmodin v0.26 : THROW (PUNCH IN), le son sec dans l'echo et la reverbe */
      int32_t tt = pn_throw * 327;
      pn_td += tt > pn_td ? (tt - pn_td > 256 ? 256 : tt - pn_td) : (pn_td - tt > 256 ? -256 : tt - pn_td);
    }
    int32_t thr = pn_td ? (int32_t)(((int64_t)dry * pn_td) >> 15) : 0;
    w += thr;
    if (rmix) { /* reverbe : son des departs + echo ; calculee un echantillon sur deux */
      int32_t r0 = snd->rev_pre ? pre[0][f] : b0, r1 = snd->rev_pre ? pre[1][f] : b1, r2 = snd->rev_pre ? pre[2][f] : b2;
      int32_t rin = (r0 * snd->s_rev[0] + r1 * snd->s_rev[1] + r2 * snd->s_rev[2]) / 100 * snd->send / 100 +
                    echo_damp * snd->echo_rev / 100 + thr;
      if (!rv_odd) {
        rv_acc = rin;
      } else {
        rv_pL = rv_L, rv_pR = rv_R;
        reverb_step((rin + rv_acc) >> 2, rfb, rdamp);
      }
      rv_odd ^= 1;
      int32_t ol = rv_odd ? (rv_pL + rv_L) >> 1 : rv_L, or_ = rv_odd ? (rv_pR + rv_R) >> 1 : rv_R;
      L += ol * rmix / 50, R += or_ * rmix / 50;
    }
    if (!echo_odd) {
      echo_acc = w;
    } else {
      w = (w + echo_acc) / 2;
      echo_buf[echo_pos] = (int16_t)(w > 32767 ? 32767 : w < -32767 ? -32767 : w);
      if (++echo_pos >= ECHO_MAX) echo_pos = 0;
    }
    echo_odd ^= 1;
    out[2 * f] += L + echo_damp + clk[f];
    out[2 * f + 1] += R + echo_damp + clk[f];
  }
}
