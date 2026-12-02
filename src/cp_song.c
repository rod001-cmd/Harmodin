/* Compodin FM1 - le morceau, le sequenceur euclidien, les reglages de l'arpege.
 * Traduction de song.py, euclid.py et arp.py (reglages). Entiers seulement. */
#include "cp_song.h"
#include "fm1.h" /* POOL */

/* ======================================================================== sequenceur euclidien */
const char *const RES_NAMES[NB_RES] = {"1/32", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "1/1"};
const uint16_t RES_TICKS[NB_RES] = {12, 24, 32, 48, 64, 96, 192, 384};

void eu_default(euclid_t *e) {
  e->steps = 16, e->hits = 4, e->rotation = 0, e->accents = 0;
  e->resolution = RES_1_16, e->reset = RESET_GRID;
  e->gate_cs = 50, e->legato = 0, e->ghosts = 0, e->humanize = 0;
  for (int i = 0; i < EU_MAX_STEPS; i++) e->edits[i] = -1;
}

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

void eu_clamp(euclid_t *e) {
  e->steps = (uint8_t)clampi(e->steps, 1, EU_MAX_STEPS);
  e->hits = (uint8_t)clampi(e->hits, 0, e->steps);
  e->rotation = (uint8_t)(e->rotation % e->steps);
  e->accents = (uint8_t)clampi(e->accents, 0, e->hits);
  e->ghosts = (uint8_t)clampi(e->ghosts, 0, e->steps - e->hits);
  e->gate_cs = (uint16_t)clampi(e->gate_cs, 10, 500);
  e->humanize = (uint8_t)clampi(e->humanize, 0, NB_HUMAN - 1);
  for (int i = 0; i < EU_MAX_STEPS; i++)
    if (i >= e->steps)
      e->edits[i] = -1;
    else if (e->edits[i] > 3)
      e->edits[i] = 3;
}

/* `steps` pas avec `hits` coups repartis au mieux, decales de `rotation` */
void eu_pattern(int steps, int hits, int rotation, uint8_t *out) {
  if (steps <= 0) return;
  hits = clampi(hits, 0, steps);
  int r = rotation % steps;
  for (int i = 0; i < steps; i++) {
    int k = ((i - r) % steps + steps) % steps;
    out[i] = ((k * hits) % steps) < hits;
  }
}

/* distance (en pas, sur le cercle) de i au groupe ; groupe vide = n */
static int dist(int i, const uint8_t *group, int count, int n) {
  int best = n;
  for (int k = 0; k < count; k++) {
    int a = ((i - group[k]) % n + n) % n, b = ((group[k] - i) % n + n) % n, d = a < b ? a : b;
    if (d < best) best = d;
  }
  return count ? best : n;
}

/* coups fantomes : chacun le plus loin possible des coups, puis des autres fantomes */
static void ghost_pattern(const euclid_t *e, const uint8_t *main, uint8_t *out) {
  int n = e->steps, nh = 0, ng = 0;
  uint8_t all[EU_MAX_STEPS * 2], ghosts[EU_MAX_STEPS];
  for (int i = 0; i < n; i++) {
    out[i] = 0;
    if (main[i]) all[nh++] = (uint8_t)i;
  }
  for (int g = 0; g < e->ghosts; g++) {
    int best = -1, b1 = 0, b2 = 0;
    for (int i = 0; i < n; i++) {
      if (main[i] || out[i]) continue;
      int d1 = dist(i, all, nh + ng, n), d2 = dist(i, ghosts, ng, n);
      /* max de (d1, d2, -i) : a egalite, le plus petit i (on parcourt dans l'ordre) */
      if (best < 0 || d1 > b1 || (d1 == b1 && d2 > b2)) best = i, b1 = d1, b2 = d2;
    }
    if (best < 0) break;
    ghosts[ng] = (uint8_t)best;
    all[nh + ng] = (uint8_t)best;
    ng++;
    out[best] = 1;
  }
}

void eu_base_levels(const euclid_t *e, uint8_t *out) {
  uint8_t pat[EU_MAX_STEPS], acc[EU_MAX_STEPS], gh[EU_MAX_STEPS];
  int n = e->steps, h = 0;
  eu_pattern(n, e->hits, e->rotation, pat);
  if (e->hits > 0) eu_pattern(e->hits, e->accents, 0, acc);
  if (e->ghosts)
    ghost_pattern(e, pat, gh);
  else
    for (int i = 0; i < n; i++) gh[i] = 0;
  for (int i = 0; i < n; i++) {
    int a = 0;
    if (pat[i]) a = h < e->hits ? acc[h] : 0, h++;
    out[i] = a ? 3 : pat[i] ? 2 : gh[i] ? 1 : 0;
  }
}

void eu_levels(const euclid_t *e, uint8_t *out) {
  eu_base_levels(e, out);
  for (int i = 0; i < e->steps; i++)
    if (e->edits[i] >= 0) out[i] = (uint8_t)e->edits[i];
}

void eu_set_level(euclid_t *e, int i, int v) {
  uint8_t base[EU_MAX_STEPS];
  if (i < 0 || i >= e->steps) return;
  v = clampi(v, 0, 3);
  eu_base_levels(e, base);
  e->edits[i] = (int8_t)(v == base[i] ? -1 : v);
}

int eu_step_ticks(const euclid_t *e) { return RES_TICKS[e->resolution]; }

/* ======================================================================== arpege : reglages */
const char *const ARES_NAMES[NB_ARES] = {"1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4"};
const uint8_t ARES_TICKS[NB_ARES] = {12, 16, 24, 32, 48, 64, 96};
const char *const DIR_NAMES[NB_DIRS] = {"montant", "descendant", "mont/desc", "desc/mont", "aleatoire", "ordre joue",
                                        "par 3",   "sauts 2/1",  "pouce",     "converge",  "diverge"};

const char *const MOTIFS[NB_MOTIFS][2] = {
    {"Droit", "xxxxxxxx"},
    {"Croches", "x.x.x.x."},
    {"Contretemps", ".x.x.x.x"},
    {"E(3,8) tresillo", "x..x..x."},
    {"E(5,8)", "x.xx.xx."},
    {"E(7,8)", "xxxxxxx."},
    {"Tresillo lie", "x-.x-.x-"},
    {"Pointe lie", "x--x--x-"},
    {"Lies 2+2", "x-x-x-x-"},
    {"Long lie", "x---x---"},
    {"Galop", "x.xxx.xx"},
    {"Syncope", "x.x..x.x"},
    {"Funk", "xx.x.xx."},
    {"Bossa", "x.xx.x.x"},
    {"Rebond lie", "x.x-xx-."},
    {"Charleston", "x..x...."},
    {"3-3-2 x2", "x..x..x.x..x..x."},
    {"Montuno", "x.x..x.x..x.x..."},
    {"Clave 3-2", "x..x...x..x.x..."},
    {"Clave 2-3", "..x.x...x..x...x"},
    {"Lies longs 16", "x---x-x---x-x---"},
    {"Funk 16", "xxx.xx.xxx.xx.x."},
    {"Rafale + echo", "xxxx....xx..x..."},
    {"Syncope 16", "x.xx.x.xx.x.x.x."},
};

const char *const BASS_MOTIFS[NB_BASS_MOTIFS][2] = {
    {"Ronde", "x---------------"},
    {"Blanches", "x-------x-------"},
    {"Noires", "x---x---x---x---"},
    {"Pointee + croche", "x-----x-x-------"},
    {"Tresillo lent", "x-----x-----x---"},
    {"3-3-2 court", "x..x..x.x..x..x."},
    {"Charleston", "x-----x---------"},
    {"Contretemps", "..x-..x-..x-..x-"},
    {"Anticipation", "x-------x-----x-"},
    {"Bossa", "x--x----x--x----"},
    {"Reggae (temps 3)", "........x-------"},
    {"Funk lent", "x-..x-....x-x-.."},
    {"Marche", "x-.-x-.-x-.-x-.-"},
    {"Syncope longue", "x-------..x-----"},
    {"Galop lent", "x---x-x-x---x-x-"},
    {"Soul", "x-----x-..x-x---"},
};

void arp_default(arp_t *a) {
  a->on = 0, a->motif = 0, a->source = SRC_CHORD, a->direction = DIR_UP, a->resolution = ARES_1_16;
  a->octaves = 1, a->interval_prob = 0, a->interval_type = ITV_MIX, a->bass = 0;
  a->gate_pct = 60, a->swing_pct = 0, a->volume = 80, a->retrig = 1, a->hold = 1;
}

void arp_clamp(arp_t *a) {
  a->motif %= NB_MOTIFS;
  a->octaves = (uint8_t)clampi(a->octaves, 1, 4);
  a->interval_prob = (int8_t)clampi(a->interval_prob, -100, 100);
  a->bass = (uint8_t)clampi(a->bass, 0, BASS_MAX);
  a->gate_pct = (uint8_t)clampi(a->gate_pct, 10, 100);
  a->swing_pct = (uint8_t)clampi(a->swing_pct, 0, 50);
  a->volume = (uint8_t)clampi(a->volume, 0, 100);
}

/* ======================================================================== le morceau */
/* v0.31 : les effets du PUNCH IN par defaut, touche par touche (F3 G3 A3 B3 C4 C#4 D4 D#4 E4 F4 F#4 G4 | G#4 A4 A#4 B4
 * C5 C#5 D5 D#5 E5 F5 F#5 G5) */
void punch_default(uint8_t *type, int8_t *val) {
  /* v0.32 : REPEAT 1/4..1/64, REVERSE 1/8, ROLL 1/8, FLEX Shuffle, LPF, HPF, GATE 1/16, FLEX Stut up |
   * TAPE - 500 ms, 2 s, TAPE + 2 s, quinte + / - 1,5 s, octave + / - 1 s, PITCH +12, PHASER, FLANGER, PUMP, GRAINS 120 ms */
  static const uint8_t T[PK_N] = {1, 1, 1, 1, 1, 2, 9, 10, 7, 8, 15, 10, 4, 4, 5, 11, 12, 13, 14, 3, 20, 21, 16, 6};
  static const int8_t V[PK_N] = {0, 1, 2, 3, 4, 1, 1, 7, 2, 2, 2, 20, 5, 9, 9, 7, 7, 6, 6, 12, 1, 2, 2, 4};
  for (int k = 0; k < PK_N; k++) type[k] = T[k], val[k] = V[k];
}

void song_init(song_t *s) {
  punch_default(s->pk_type, s->pk_val);
  s->tempo = 100, s->beats_per_bar = 4, s->bars = 4, s->nslots = 0;
  eu_default(&s->euclid);
  arp_default(&s->arp);
  s->chord_volume = 100, s->bass_volume = 90, s->volume = 90; /* v0.38 : 80 -> 90 */
  s->oct_chord = s->oct_arp = s->oct_bass = 0;
  s->sound.cutoff = 75, s->sound.reso = 15, s->sound.mod = 0, s->sound.send = 20;
  s->sound.fm_ratio = 1, s->sound.fm_index = 35, s->sound.fm_decay = 50;
  s->sound.wave[0] = WAVE_SINE, s->sound.wave[1] = WAVE_TRI, s->sound.wave[2] = WAVE_SAW;
  s->sound.release[0] = 35, s->sound.release[1] = 20, s->sound.release[2] = 15;
  s->sound.decay[0] = 50, s->sound.decay[1] = 50, s->sound.decay[2] = 61;
  s->sound.sustain[0] = 33, s->sound.sustain[1] = 60, s->sound.sustain[2] = 85;
  s->sound.attack[0] = s->sound.attack[1] = s->sound.attack[2] = 0;
  s->sound.echo_time = 2, s->sound.echo_fb = 40, s->sound.echo_tone = 28, s->sound.echo_on = 7; /* 1/8 pointee */
  s->sound.cho_mix = 0, s->sound.cho_rate = 25, s->sound.cho_depth = 50, s->sound.cho_on = 1;
  s->sound.drv_amt = 0, s->sound.drv_level = 50, s->sound.drv_on = 1;
  s->sound.engine[0] = ENG_DX7, s->sound.engine[1] = s->sound.engine[2] = ENG_OWN;
  s->sound.patch[0] = 0, s->sound.patch[1] = 2, s->sound.patch[2] = 35; /* PIANO 1, SYN LEAD 1, SYN BASS1 */
  s->sound.dx_env = 0;
  for (int k = 0; k < 3; k++)
    s->sound.e_bright[k] = s->sound.e_atk[k] = s->sound.e_dec[k] = s->sound.e_rel[k] = 0, s->sound.e_fb[k] = s->sound.e_alg[k] = 255;
  for (int k = 0; k < 3; k++) {
    s->sound.f_type[k] = 1, s->sound.f_cut[k] = s->sound.f_res[k] = s->sound.f_env[k] = 0;
    s->sound.f_att[k] = 0, s->sound.f_dec[k] = 40, s->sound.f_kt[k] = 0;
    s->sound.s_echo[k] = k == 2 ? 0 : 100; /* v0.17 : pas d'echo sur la basse par defaut */
  }
  s->sound.mod_on = 7;
  s->sound.s_rev[0] = 60, s->sound.s_rev[1] = 40, s->sound.s_rev[2] = 0;
  s->sound.echo_pre = s->sound.rev_pre = 0;
  s->sound.rev_mix = 30, s->sound.rev_size = 60, s->sound.rev_tone = 40, s->sound.echo_rev = 0;
  s->sound.mono = 0, s->sound.glide_leg = 0, s->sound.glide[0] = s->sound.glide[1] = s->sound.glide[2] = 0;
  s->sound.lfo_wave = 0, s->sound.lfo_rate = 50, s->sound.lfo_sync = 0;
  s->sound.me_att = 0, s->sound.me_dec = 50, s->sound.me_sus = 0, s->sound.me_rel = 30;
  s->sound.lfo_pitch = 0, s->sound.lfo_cut = s->sound.env_pitch = s->sound.env_cut = 0, s->sound.dx_wheel = 0; /* v0.17 : molette DX7 coupee par defaut */
  s->sound.k3_dest = 0;  /* Harmodin v0.20 : KNOB3 dans EDIT = enveloppe de filtre */
  s->sound.e_sus[0] = s->sound.e_sus[1] = s->sound.e_sus[2] = 0; /* Harmodin v0.28 */
  s->metronome = 1;
  s->voices[0] = s->voices[1] = s->voices[2] = 0;
  s->key_tonic = 0, s->key_minor = 0, s->render_active = 0;
  for (int i = 0; i < MAX_SLOTS; i++) s->rendered[i].sig = 0, s->rendered[i].alt_n = 0, s->rendered[i].voiced.n = 0;
  song_fit(s);
}

int song_grid_beats(const song_t *s) { return s->bars * s->beats_per_bar; }

int song_layout(const song_t *s, layout_t *out) {
  int pos = 0, grid = song_grid_beats(s), n = 0;
  for (int i = 0; i < s->nslots; i++) {
    if (pos >= grid) break;
    int len = s->slots[i].beats < grid - pos ? s->slots[i].beats : grid - pos;
    out[n].index = (uint16_t)i, out[n].start = (uint16_t)pos, out[n].length = (uint16_t)len;
    n++;
    pos += s->slots[i].beats;
  }
  return n;
}

int song_start_of(const song_t *s, int i) {
  int t = 0;
  for (int k = 0; k < i && k < s->nslots; k++) t += s->slots[k].beats;
  return t;
}

static slot_t tmp_a[MAX_SLOTS] POOL, tmp_b[MAX_SLOTS] POOL;

void slot_set(slot_t *x, const chord_t *c, int beats) {
  if (c)
    x->chord = *c;
  else
    x->chord.n = 0;
  x->beats = (uint8_t)beats;
  x->dens = 0, x->var = -VAR_MAX;
}
int slot_plain(const slot_t *x) { return x->dens == 0 && x->var == -VAR_MAX; }

/* ajoute une case ; src = case d'origine dont on garde la couleur (ou 0) */
static void push_from(slot_t *arr, int *n, const slot_t *src, int beats) {
  if (*n >= MAX_SLOTS) return;
  slot_t *x = &arr[(*n)++];
  if (src) {
    *x = *src;
    x->beats = (uint8_t)beats;
  } else {
    slot_set(x, 0, beats);
  }
}
static void push(slot_t *arr, int *n, const chord_t *c, int beats) {
  if (*n >= MAX_SLOTS) return;
  slot_set(&arr[(*n)++], c, beats);
}

/* les cases vides qui se suivent sont fusionnees ; un vide de plus d'une mesure est recoupe sur les barres */
static int regroup_empties(const song_t *s, const slot_t *in, int nin, slot_t *out) {
  int bpb = s->beats_per_bar, n = 0, pos = 0, run_start = 0, run_len = 0;
  for (int k = 0; k <= nin; k++) {
    int is_empty = k < nin && in[k].chord.n == 0;
    if (is_empty) {
      if (run_len == 0) run_start = pos;
      run_len += in[k].beats;
    } else {
      if (run_len > 0 && run_len <= bpb) {
        push(out, &n, 0, run_len);
      } else {
        int p = run_start, r = run_len;
        while (r > 0) {
          int b = bpb - p % bpb < r ? bpb - p % bpb : r;
          push(out, &n, 0, b);
          p += b, r -= b;
        }
      }
      run_len = 0;
      if (k < nin) push_from(out, &n, &in[k], in[k].beats);
    }
    if (k < nin) pos += in[k].beats;
  }
  return n;
}

static int same_slots(const slot_t *a, int na, const slot_t *b, int nb) {
  if (na != nb) return 0;
  for (int i = 0; i < na; i++)
    if (a[i].beats != b[i].beats || !ch_equal(&a[i].chord, &b[i].chord)) return 0;
  return 1;
}

int song_fit(song_t *s) {
  int grid = song_grid_beats(s), bpb = s->beats_per_bar, pos = 0, n = 0, changed = 0;
  for (int i = 0; i < s->nslots; i++) {
    int b = s->slots[i].beats;
    if (pos >= grid) {
      changed = 1;
      break;
    }
    if (pos + b > grid) b = grid - pos, changed = 1;
    push_from(tmp_a, &n, &s->slots[i], b);
    pos += b;
  }
  while (pos < grid) {
    int b = bpb - pos % bpb < grid - pos ? bpb - pos % bpb : grid - pos;
    push(tmp_a, &n, 0, b);
    pos += b;
    changed = 1;
  }
  int m = regroup_empties(s, tmp_a, n, tmp_b);
  const slot_t *res = tmp_a;
  if (!same_slots(tmp_a, n, tmp_b, m)) res = tmp_b, n = m, changed = 1;
  if (changed) {
    for (int i = 0; i < n; i++) s->slots[i] = res[i];
    s->nslots = (uint16_t)n;
  }
  return changed;
}

void song_set_beats_per_bar(song_t *s, int n) {
  n = clampi(n, 1, 12);
  int old = s->beats_per_bar;
  if (n == old) return;
  for (int i = 0; i < s->nslots; i++)
    if (s->slots[i].chord.n && s->slots[i].beats == old) s->slots[i].beats = (uint8_t)n;
  s->beats_per_bar = (uint8_t)n;
  song_fit(s);
}

void song_set_bars(song_t *s, int bars) {
  s->bars = (uint8_t)clampi(bars, 1, MAX_BARS);
  song_fit(s);
}

/* Tonalite la plus probable (chords.detect_key). Score en 1/840 : part des notes dans la gamme
 * (ponderee par la duree), + 0,6 x duree si l'accord est sur la tonique avec la bonne couleur,
 * + 1,5 x duree en plus pour le 1er et le dernier accord. 840 est divisible par 1 a 8 (nombre de notes). */
void song_detect_key(const song_t *s, int *tonic, int *minor) {
  static const uint8_t MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, MIN[7] = {0, 2, 3, 5, 7, 8, 10};
  int idx[MAX_SLOTS], nc = 0, roots[MAX_SLOTS], quals[MAX_SLOTS];
  for (int i = 0; i < s->nslots; i++)
    if (s->slots[i].chord.n) {
      idx[nc] = i;
      if (!ch_recognize(&s->slots[i].chord, &roots[nc], &quals[nc])) roots[nc] = -1;
      nc++;
    }
  *tonic = 0, *minor = 0;
  if (!nc) return;
  int32_t best = -1;
  for (int mi = 0; mi < 2; mi++) {
    const uint8_t *sc = mi ? MIN : MAJ;
    for (int t = 0; t < 12; t++) {
      unsigned pcs = 0;
      for (int k = 0; k < 7; k++) pcs |= 1u << ((t + sc[k]) % 12);
      int32_t score = 0;
      for (int k = 0; k < nc; k++) {
        const slot_t *x = &s->slots[idx[k]];
        int inside = 0;
        for (int j = 0; j < x->chord.n; j++) inside += (pcs >> (x->chord.notes[j] % 12)) & 1u;
        score += x->beats * inside * (840 / x->chord.n);
        if (roots[k] == t && ch_is_minor(quals[k]) == mi) {
          score += 504 * x->beats;
          if (k == 0 || k == nc - 1) score += 1260 * x->beats;
        }
      }
      if (best < 0 || score > best) best = score, *tonic = t, *minor = mi;
    }
  }
}
