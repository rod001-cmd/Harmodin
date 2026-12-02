/* Harmodin FM1 - v0.34 : page MIDI : le Bluetooth dit si l'appareil connecte ecoute aussi ce que le FM-1 envoie.
 * v0.28 : l'enveloppe agit directement sur celle du son (porteurs seulement), en duree (+ = plus long),
 *   avec le Maintien ; changer de son repart de ses vraies valeurs ; ENV : « Revenir au son ».
 * v0.27 : Bluetooth MIDI (le FM-1 comme appareil BLE MIDI : OP-1 Field, Mac, iPad...), HARMONIE : ALGORITHM
 *   seul = le mode du clavier, le son de l'ordinateur (USB) joue dans le FM-1.
 * v0.26 : PUNCH IN : coupures accords / arpege / basse (F#3 G#3 A#3), THROW (KNOB3), quinte + / - en glissando
 *   (B4 / C5), la charge du son affichee.
 * v0.25 : PUNCH IN (SEL + FX) : les effets de Felucca sur la sortie, une touche = un effet tant qu'on la tient.
 * v0.24 : niveau de batterie dans l'en-tete, ecran de demarrage.
 * v0.23 : acceleration des potards KNOB1-4 ; SEQ et ARP a la nouvelle charte.
 * v0.21 : la "matrice" partout (SELECT choisit, ALGORITHM modifie, PRESETS reserve au son) ; FX = reglages
 *   et departs de l'effet sur une page, FX en appuis successifs = l'effet suivant ; LFO a la matrice ; SAUVEGARDE :
 *   ALGORITHM = l'option, SEL choisit, SEL valide, SAVE sauve sans valider ; nouvelle charte sur FX et LFO.
 * v0.20 : ENV = 6 pages (enveloppe puis enveloppe de filtre de chaque instrument, dessinees), EDIT = les
 *   3 instruments en appuis successifs (KNOB1-4 : cutoff, resonance, KNOB3 au choix, departs de l'instrument), plus de page
 *   EDIT FILTRE ; PRESETS = le son de l'instrument ; nouvelle charte sur ENV et EDIT.
 * v0.19 : SEL + PRESETS / ALGORITHM (HARMONIE), PRESETS = son des accords, HARMONIE = page d'accueil de HOME,
 *   pages en 2 parties (CHORDGPT, SEQ) : le bouton du menu bascule, SELECT choisit, ALGORITHM modifie.
 * v0.18 : le Compodin avec la couche graphique de ChoralRoot (src/hm) ; HARMONIE = edition aux touches,
 *   CHORDGPT = generation et reglages des accords ; OCT-/OCT+ = octave du clavier ; SEL + OCT / SEL + REC.
 * Compodin v0.17 : plantage ALGORITHM sur page sans reglage, motif perime apres Nouveau, SELECT dans LFO ; v0.16 glide d'accords en poly ; v0.15 LFO, enveloppe de modulation, glide ; v0.14 menus ENV / EDIT / FX, reverbe, filtre par instrument.
 *
 * Fichiers :
 *   cp_chords.c  accords (noms, reconnaissance, degres)            <- chords.py, degrees.py
 *   cp_song.c    le morceau, le sequenceur euclidien, l'arpege    <- song.py, euclid.py, arp.py
 *   cp_engine.c  le moteur : quels sons a chaque tic              <- engine.py, arp.py, voices.py
 *   cp_render.c  densite, couleurs, Variation, voix max            <- render.py, cgm/chords.py, voices.py
 *   cp_edit.c    edition, deplacer, supprimer, variations, annuler <- editing.py, variations.py, history.py
 *   cp_gpt.c     ChordGPT v2 : styles, Caractere, Transformer       <- style_engine.py, generate.py
 *   cp_matrices.c  les matrices du corpus (generees par tools_cp/gen_matrices.py)
 *   cp_synth.c   le son : FM 2 op. (accords), oscillateurs (arpege, basse), filtre, vibrato, echo
 *   main.c       horloge, ecran, boutons
 *
 * Commandes :
 *   HOME HARMONIE, REGLAGES, SAUVEGARDE, MIDI   GLO CHORDGPT   ENV SON   SEQ   ARP   PLAY lecture   LFO   FX
 *   SELECT    curseur dans la grille (ou les pas) ; SEL tenu + SELECT : etendre ; SEL seul : une case
 *   HARMONIE  SEL tenu + PRESETS = deplacer la selection, SEL tenu + ALGORITHM = sa duree (pas de liste) ;
 *             ALGORITHM seul = le mode du clavier (normal, ChoralRoot, fondamentale a gauche)
 *   HARMONIE, CHORDGPT, SEQ : PRESETS seul = le son des accords (banque DX7) ; ENV, EDIT : le son de l'instrument
 *   ENV  appuis successifs : enveloppe accords, arpege, basse, puis enveloppe de filtre accords, arpege, basse
 *   EDIT appuis successifs : accords, arpege, basse (depuis FX : l'effet) ; KNOB1-4 = cutoff, resonance, KNOB3 (au
 *        choix dans LFO, defaut : enveloppe de filtre), departs FX de l'instrument
 *   ENV, EDIT : SELECT choisit, ALGORITHM modifie
 *   CHORDGPT, SEQ : 2 parties ; le bouton du menu (GLO, SEQ) bascule entre les accords (les pas) et les reglages ;
 *             SELECT choisit, ALGORITHM modifie (SEQ, sur les pas : l'intensite du pas)
 *   partout   SELECT = choisir le parametre, ALGORITHM = le regler (ligne "action" : tourner a droite = executer)
 *   PRESETS   reserve au son (pour ne pas perdre un son en cours par erreur) : ENV, EDIT = l'instrument choisi,
 *             ARP = l'arpege, ailleurs les accords
 *   FX   appuis successifs : ECHO, REVERBE, CHORUS, SATURATION (reglages puis departs)   LFO : LFO, ENV MOD, DEST.
 *   SEL + FX  PUNCH IN (v0.34) : 24 touches = un effet reglable chacune (REPEAT, REVERSE, PITCH, TAPE -, TAPE +, FREEZE,
 *             LPF, HPF) ; la touche jouee est choisie : SELECT son effet, ALGORITHM sa valeur ; appui court = verrou ;
 *             F#3 G#3 A#3 = couper accords / arpege / basse ; KNOB1 filtre, KNOB2 crush, KNOB3 throw, KNOB4 depth ;
 *             un bouton de menu en sort
 *   SAUVEGARDE  SELECT = la memoire, ALGORITHM = l'option, SEL = choisir, SEL = valider ; SAVE = sauver sans valider
 *   KNOB1-4   le son : Cutoff, Resonance, Modulation (vibrato), Send (echo)
 *   OCT-/OCT+ octave du clavier (pages SON : octave de l'instrument)
 *   SEL + OCT- / OCT+ : court = couper / coller, long = annuler / retablir
 *   SEL + REC (HARMONIE, CHORDGPT) : court = ChordGPT propose dans la selection, long = remplit les vides
 *   SAVE sauve dans la memoire en cours (aucune : page SAUVEGARDE) ; SEL tenu + SAVE : tout remettre a zero
 *        (SAVE a nouveau pour valider, SEL pour annuler)
 *   REC  HARMONIE, CHORDGPT, ACCUEIL : a l'arret, ecrit l'accord tenu au clavier dans la selection (sans touche :
 *        ecouter) ; en lecture, arme l'enregistrement a la volee */
#include "fm1.h"
#include "cp_engine.h"
#include "cp_render.h"
#include "cp_edit.h"
#include "cp_gpt.h"
#include "cp_synth.h"
#include "cp_store.h"
#include "cp_dx7bank.h"
#define HM_VERSION "0.38"
#include "hm/hm_tr.h"  /* v0.38 : l'anglais (la langue est un reglage) */
#include "hm/hm_gfx.h" /* Harmodin : la couche graphique de ChoralRoot */
#include "hm/hm_perf.h" /* v0.25 : les effets PUNCH IN (perform.c de Felucca) */
static volatile uint8_t pn_held;  /* PUNCH IN, coupures tenues : bit 0 accords, 1 arpege, 2 basse */
static int32_t enc_accel_d(int e, int32_t d);
static int32_t enc_accel(int e);
static int numeric_value(const char *v);
#define DX7_FACTORY DX7_BANK_N /* les sons retouches U1-U16 viennent apres la banque */

/* ======================================================================== couleurs (charte blocs) */
#define C_FOND RGB(14, 18, 34)
#define C_TEXTE WHITE
#define C_GRIS RGB(120, 124, 140)
#define C_FILET RGB(50, 56, 80)
#define C_AMBRE RGB(255, 176, 32)
#define C_VERT RGB(60, 220, 110)
#define C_TONIQUE RGB(70, 130, 230)
#define C_SOUSDOM RGB(70, 190, 100)
#define C_DOMIN RGB(230, 70, 60)
#define C_EMPRUNT RGB(160, 90, 220)
#define C_VIDE RGB(24, 30, 52)
#define C_SURF RGB(30, 36, 60)
#define C_PUNCH RGB(224, 75, 216) /* v0.25 : PUNCH IN */

static uint16_t dim(uint16_t c) {
  uint16_t r = (uint16_t)((c >> 11) & 31), g = (uint16_t)((c >> 5) & 63), b = (uint16_t)(c & 31);
  return (uint16_t)(((r / 4) << 11) | ((g / 4) << 5) | (b / 4));
}

/* ======================================================================== le morceau (2 copies)
 * L'horloge lit songs[play] pendant que les boutons modifient l'autre copie ; puis on echange.
 * Ainsi le son ne lit jamais un morceau a moitie modifie. Le rendu (densite) est calcule
 * ici, avant l'echange, jamais pendant le son. */
static song_t songs[2];
static volatile uint8_t play;
static engine_t en;
static volatile uint8_t en_dirty; /* v0.17 : le morceau a change -> le moteur refait ses caches (le pointeur seul ne suffit pas :
                                   * apres 2 modifications on retombe sur la meme copie et l'ancien motif rejouait) */
static int key_index = 0;              /* Gamme : 0 = auto, puis 1 = C maj, 2 = C min, 3 = C# maj ... */
static int auto_tonic = 0, auto_minor = 0;
static int key_frozen;                  /* la Gamme auto ne bouge pas pendant qu'on ecrit */
static uint32_t key_frozen_until;
#define NOHIST (-100)                   /* modification sans photo pour Annuler (tempo, arpege...) */

/* variation en cours (COULEUR : nudge / revoicing), toujours calculee depuis l'original */
static slot_t var_orig[MAX_SLOTS] POOL;
static int var_lo, var_n, var_count;
static chord_t var_prev;

static const song_t *cur_song(void) { return &songs[play]; }

/* hist_key : NOHIST, -1 (une photo), ou un numero (les crans rapproches font une seule photo) */
static song_t *edit_begin(int hist_key) {
  if (hist_key != NOHIST) hist_push(&songs[play], hist_key, millis());
  songs[1 - play] = songs[play];
  return &songs[1 - play];
}

static int song_dirty; /* le morceau a change depuis la derniere sauvegarde / le dernier chargement */
static void edit_end(void) {
  song_t *s = &songs[1 - play];
  if (key_index == 0 && !key_frozen) song_detect_key(s, &auto_tonic, &auto_minor);
  int t = key_index ? (key_index - 1) / 2 : auto_tonic, m = key_index ? (key_index - 1) % 2 : auto_minor;
  s->key_tonic = (uint8_t)t, s->key_minor = (uint8_t)m;
  render_song(s);
  en.tonic = (uint8_t)t, en.minor = (uint8_t)m;
  play = (uint8_t)(1 - play);
  en_dirty = 1;
  song_dirty = 1;
}

static void rerender(void) {
  edit_begin(NOHIST);
  edit_end();
}

static void freeze_key(void) {
  if (key_index) return;
  key_frozen = 1;
  key_frozen_until = millis() + 2000;
}

/* ======================================================================== demandes vers le son
 * loop() ne touche jamais aux voix : il depose des demandes, audio() les execute. */
enum { RQ_NOTE, RQ_RELEASE, RQ_START, RQ_STOP };
typedef struct {
  uint8_t type, stream, note, vel;
  uint16_t dur;
} request_t;
#define NREQ 32
static request_t reqs[NREQ];
static volatile uint8_t rq_w, rq_r;

static void request(int type, int stream, int note, int vel, int dur) {
  uint8_t w = rq_w, nw = (uint8_t)((w + 1) % NREQ);
  if (nw == rq_r) return; /* file pleine : on oublie */
  reqs[w].type = (uint8_t)type, reqs[w].stream = (uint8_t)stream, reqs[w].note = (uint8_t)note;
  reqs[w].vel = (uint8_t)vel, reqs[w].dur = (uint16_t)dur;
  rq_w = nw;
}

/* ======================================================================== horloge (dans audio) */
static volatile uint8_t playing;
static volatile uint32_t now_tick; /* tic en cours (pour l'affichage) */
static volatile uint8_t loop_on;    /* SEL + PLAY : ne lire que la selection, en boucle */
static volatile uint32_t loop_a, loop_b; /* ses tics de debut et de fin */
static uint32_t clock_acc;
#define TICK_THRESHOLD (60u * SAMPLE_RATE) /* tempo x 96 par echantillon ; un tic tous les 60 x 44100 */

typedef struct {
  event_t ev;
  uint8_t left;
} pending_t;
static pending_t pend[16];

/* ---- MIDI : reglages (page MIDI, gardes avec les morceaux) */
enum { MP_MAGIC, MP_CLOCK, MP_SEND, MP_OUT_CHORD, MP_OUT_ARP, MP_OUT_BASS, MP_OUT_KEYS, MP_IN, MP_LOCAL,
       MP_KBD, MP_LOCK, /* v0.23 : le clavier (KB_*) et son Lock ; 0 dans les anciens reglages = normal, sans Lock */
       MP_BTOFF,        /* v0.27 : 1 = Bluetooth coupe (0, la valeur des anciens reglages : allume) */
       MP_USBA,         /* v0.37 : l'audio USB, code (0 = sortie, la valeur des anciens reglages ; USBA_*) */
       MP_LANG,         /* v0.38 : la langue : 0 anglais (la valeur des anciens reglages), 1 francais */
       MP_N };
#define MIDI_IN_ALL 17
static uint8_t mp[MP_N] = {'M', 0, 0, 0, 0, 0, 0, MIDI_IN_ALL, 1};
static volatile uint8_t ext_clock; /* 1 : l'horloge vient de l'aide MIDI (suivie, ou envoyee) */

/* notes envoyees en MIDI : leur fin, en tics */
typedef struct {
  uint8_t ch, note;
  uint16_t left;
} moff_t;
#define NMOFF 48
static moff_t moff[NMOFF];

static void midi_note(int ch, int note, int vel, int dur) { /* ch 1-16 */
  if (note < 0 || note > 127) return;
  moff_t *f = 0;
  for (int i = 0; i < NMOFF; i++)
    if (moff[i].left && moff[i].ch == ch && moff[i].note == note) { /* deja tenue : on la relance */
      midi_send((uint8_t)(0x80 | (ch - 1)), (uint8_t)note, 0);
      f = &moff[i];
    }
  for (int i = 0; i < NMOFF && !f; i++)
    if (!moff[i].left) f = &moff[i];
  if (!f) return; /* trop de notes : on oublie celle-ci */
  midi_send((uint8_t)(0x90 | (ch - 1)), (uint8_t)note, (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel));
  f->ch = (uint8_t)ch, f->note = (uint8_t)note, f->left = (uint16_t)(dur < 1 ? 1 : dur);
}
static void midi_tick(void) {
  for (int i = 0; i < NMOFF; i++)
    if (moff[i].left && --moff[i].left == 0) midi_send((uint8_t)(0x80 | (moff[i].ch - 1)), moff[i].note, 0);
}
static void midi_all_off(void) {
  for (int i = 0; i < NMOFF; i++)
    if (moff[i].left) moff[i].left = 0, midi_send((uint8_t)(0x80 | (moff[i].ch - 1)), moff[i].note, 0);
}

static void play_event(const event_t *e) {
  const song_t *s = cur_song();
  int vol = s->volume, local = mp[MP_LOCAL];
  switch (e->type) {
    case EV_CLICK:
      synth_click(e->vel);
      break;
    case EV_CHORD:
      for (int i = 0; i < e->notes.n; i++) {
        int n = e->notes.notes[i] + 12 * s->oct_chord;
        if (local) synth_note(ST_CHORD, n, e->vel, e->dur, s->chord_volume * vol / 100);
        if (mp[MP_OUT_CHORD]) midi_note(mp[MP_OUT_CHORD], n, e->vel, e->dur);
      }
      break;
    case EV_ARP:
      for (int i = 0; i < e->notes.n; i++) {
        int n = e->notes.notes[i] + 12 * s->oct_arp;
        if (local) synth_note(ST_ARP, n, e->vel, e->dur, s->arp.volume * vol / 100);
        if (mp[MP_OUT_ARP]) midi_note(mp[MP_OUT_ARP], n, e->vel, e->dur);
      }
      break;
    case EV_BASS: {
      int n = e->notes.notes[0] + 12 * s->oct_bass;
      if (local) synth_note(ST_BASS, n, e->vel, e->dur, s->bass_volume * vol / 100);
      if (mp[MP_OUT_BASS]) midi_note(mp[MP_OUT_BASS], n, e->vel, e->dur);
      break;
    }
  }
}

static void clock_tick(void) {
  synth_tick();
  midi_tick();
  if (!playing) return;
  for (int i = 0; i < 16; i++) /* evenements retardes (humanisation) */
    if (pend[i].left && --pend[i].left == 0) play_event(&pend[i].ev);
  event_t ev[MAX_EVENTS];
  int n = engine_events_at(&en, now_tick, ev);
  for (int k = 0; k < n; k++) {
    if (ev[k].delay) {
      for (int i = 0; i < 16; i++)
        if (!pend[i].left) {
          pend[i].ev = ev[k], pend[i].left = ev[k].delay;
          break;
        }
    } else {
      play_event(&ev[k]);
    }
  }
  now_tick++;
  if (loop_on && now_tick >= loop_b) now_tick = loop_a; /* fin de la selection : on revient a son debut */
}

static void start_play(void) {
  synth_lfo_reset();
  perf_start(); /* v0.25 : la double-croche des effets repart avec la lecture */
  en.song = cur_song(), en.cached = 0;
  engine_reset(&en);
  now_tick = loop_on ? loop_a : 0, clock_acc = TICK_THRESHOLD; /* le 1er tic tombe tout de suite */
  for (int i = 0; i < 16; i++) pend[i].left = 0;
  playing = 1;
}
static void stop_play(void) { playing = 0, synth_all_off(), midi_all_off(); }

/* le son jusqu'a l'echantillon f, puis un tic */
static void tick_at(int32_t *out, uint32_t *pos, uint32_t f) {
  synth_render(out + 2 * *pos, f - *pos, &cur_song()->sound, cur_song()->tempo);
  *pos = f;
  clock_tick();
}

/* horloge MIDI (suivie, ou la notre quand on l'envoie) : 24 tics par temps ; chacun donne 4 de nos tics (96 par
 * temps), le 1er a l'heure du tic MIDI, les 3 autres repartis d'apres le tempo */
static uint32_t sub_q8; /* echantillon (Q8, dans ce bloc) du prochain tic intermediaire */
static uint8_t sub_left;
static void midi_clock_block(int32_t *out, uint32_t frames, uint32_t *pos) {
  const clock_event_t *ev;
  int ne = clock_events(&ev), e = 0;
  uint32_t bpm = clock_bpm(), gap = bpm >= 100 ? 705600000u / bpm : 0; /* 44100 x 60 x 100 / 96, Q8 */
  for (uint32_t f = 0; f < frames; f++) {
    while (sub_left && (sub_q8 >> 8) <= f) tick_at(out, pos, f), sub_left--, sub_q8 += gap;
    for (; e < ne && ev[e].at <= f; e++) {
      switch (ev[e].what) {
        case CLOCK_TICK:
          if (!playing) break;
          while (sub_left) tick_at(out, pos, f), sub_left--; /* tempo qui accelere : on rattrape */
          tick_at(out, pos, f);
          sub_left = gap ? 3 : 0, sub_q8 = (f << 8) + gap;
          break;
        case CLOCK_START: start_play(), sub_left = 0; break;
        case CLOCK_CONTINUE: playing = 1; break;
        case CLOCK_STOP: stop_play(), sub_left = 0; break;
      }
    }
  }
  if (sub_left) sub_q8 -= frames << 8;
}

static volatile uint32_t load_avg, load_max; /* charge audio en % x 10 (moyenne, pointe) */
void audio(int32_t *out, uint32_t frames) {
  uint32_t t0 = micros();
  synth_sound(&cur_song()->sound);
  while (rq_r != rq_w) { /* les demandes de loop() */
    request_t *r = &reqs[rq_r];
    if (r->type == RQ_NOTE) synth_note(r->stream, r->note, r->vel, r->dur, 80);
    if (r->type == RQ_RELEASE) synth_release(r->stream, r->note);
    if (r->type == RQ_START) start_play();
    if (r->type == RQ_STOP) stop_play();
    rq_r = (uint8_t)((rq_r + 1) % NREQ);
  }
  if (en.song != cur_song() || en_dirty) en.song = cur_song(), en.cached = 0, en_dirty = 0; /* le moteur voit le morceau modifie */
  uint32_t pos = 0;
  if (ext_clock) {
    midi_clock_block(out, frames, &pos);
  } else {
    uint32_t inc = (uint32_t)cur_song()->tempo * PPQN;
    for (uint32_t f = 0; f < frames; f++) {
      clock_acc += inc;
      if (clock_acc >= TICK_THRESHOLD) clock_acc -= TICK_THRESHOLD, tick_at(out, &pos, f);
    }
  }
  int32_t pn_gain = 32768;
  { /* v0.34 : PUNCH IN par la hauteur des synthes : PITCH (tout de suite), glissandos quinte / octave (en le temps
     * choisi ; retour en 0,3 s au plus), TAPE + long (de -12 a 0 avec un fondu d'entree) ; la derniere touche tenue ;
     * coupures, THROW (KNOB3 ou le RISER) */
    static uint32_t tup_t, tup_s = PS_N, back_T;
    static int32_t c16; /* la hauteur, cents x 16 */
    uint32_t held = perf_kill ? 0u : perf_held, best = PS_N;
    int32_t tgt = 0, step = -1;
    for (uint32_t s = 0; held && s < PS_N; s++) {
      uint32_t t = perf_type[s];
      if ((held >> s & 1) && (t == PT_PITCH || (t >= PT_G5U && t <= PT_GOD) || (t == PT_TUP && !perf_is_buf(s))) &&
          (best == PS_N || perf_ord[s] - perf_ord[best] < 0x80000000u))
        best = s;
    }
    if (best == PS_N) {
      tup_s = PS_N;
      step = back_T ? (int32_t)(19200u * frames / back_T) + 1 : -1;
    } else if (perf_type[best] == PT_PITCH) {
      tgt = perf_val[best] * 1600, tup_s = PS_N, back_T = 0;
    } else if (perf_type[best] == PT_TUP) {
      uint32_t T = perf_tape_ms(best) * 441u / 10u, u, d;
      if (tup_s != best) tup_s = best, tup_t = 0;
      u = tup_t >= T ? 65536u : (uint32_t)(((uint64_t)tup_t * (0xFFFFFFFFu / T)) >> 16);
      d = 65536u - u;
      tgt = -(int32_t)(((uint64_t)19200u * d * d) >> 32);
      pn_gain = u >= 8192u ? 32768 : (int32_t)(u << 2);
      tup_t += frames, back_T = 0;
    } else { /* glissando : la distance en le temps choisi */
      static const int16_t GL_C[4] = {700, -500, 1200, -1200};
      uint32_t t = perf_type[best], T = (uint32_t)PV_GL_MS[pv_index(best, PV_GL_N)] * 441u / 10u;
      tgt = GL_C[t - PT_G5U] * 16, tup_s = PS_N;
      step = (int32_t)((uint32_t)(tgt < 0 ? -tgt : tgt) * frames / T) + 1;
      back_T = T < 13230u ? T : 13230u;
    }
    if (step < 0) c16 = tgt; /* tout de suite */
    else if ((tgt > c16 ? tgt - c16 : c16 - tgt) <= step) c16 = tgt;
    else c16 += tgt > c16 ? step : -step;
    synth_punch(pn_held & 7, perf_k[2] > (int)perf_throw ? perf_k[2] : (int)perf_throw, c16 / 16);
  }
  synth_render(out + 2 * pos, frames - pos, &cur_song()->sound, cur_song()->tempo);
#if FOMA_USB_AUDIO
  { /* v0.27 : le son de l'ordinateur (USB) joue dans le FM-1, avant les effets PUNCH IN */
    const int32_t *ai = audio_in();
    if (ai)
      for (uint32_t f = 0; f < 2 * frames; f++) out[f] += ai[f];
  }
#endif
  pf_tempo = (uint32_t)cur_song()->tempo, pf_playing = (uint8_t)playing; /* v0.25 : PUNCH IN, sur toute la sortie */
  if (perf_begin(frames)) perf_block(out, frames);
  if (pn_gain < 32768)
    for (uint32_t i = 0; i < 2 * frames; i++) out[i] = (int32_t)(((int64_t)out[i] * pn_gain) >> 15);
  for (uint32_t i = 0; i < 2 * frames; i++) out[i] = out[i] > 32767 ? 32767 : out[i] < -32767 ? -32767 : out[i];
  /* charge : temps passe ici / duree du bloc (frames / 44100 s), en % x 10 */
  uint32_t x = frames ? (micros() - t0) * 441u / (frames * 10u) : 0;
  load_avg += ((int32_t)x - (int32_t)load_avg) / 16;
  if (x > load_max) load_max = x;
}


/* ======================================================================== interface (provisoire)
 * Grammaire : SELECT = curseur dans la zone graphique (grille, pas) ; PRESETS = choisir le parametre ;
 * ALGORITHM = le regler (sur une ligne "action", tourner a droite = executer) ; KNOB1-4 = le son. */
enum { PAGE_HARMO, PAGE_CHORD, PAGE_SEQ, PAGE_ARP, PAGE_SON, PAGE_HOME, PAGE_ENV, PAGE_ACCUEIL, PAGE_SAVE, PAGE_MIDI, PAGE_FX, PAGE_FILT, PAGE_FXED, PAGE_LFO, PAGE_MENV, PAGE_MDEST, PAGE_PUNCH, NB_PAGES };
static const char *const PAGE_NAMES[NB_PAGES] = {"HARMONIE", "CHORDGPT", "SEQ",      "ARP",        "ENV",
                                                 "REGLAGES", "EDIT", "ACCUEIL",  "SAUVEGARDE", "MIDI",
                                                 "FX", "EDIT FILTRE", "EDIT EFFET", "LFO",
                                                 "ENV. MODULATION", "DESTINATIONS", "PUNCH IN"};
static int fx_sel = 0;   /* FX : 0 mix (v0.34), 1 echo, 2 reverbe, 3 chorus, 4 saturation (FX a nouveau : le suivant) */
#define FX_PAGES 5
static int son_elem = 0; /* SON et ENVELOPPE : 0 accords, 1 arpege, 2 basse */
static int env_sub;       /* v0.20 : page ENV : 0-2 enveloppe (accords, arpege, basse), 3-5 enveloppe de filtre */
static uint8_t focus_set; /* v0.19 : CHORDGPT et SEQ, la partie active : bit PAGE = 1 -> les reglages, 0 -> les accords / les pas */
#define FOCUS_SET(p) ((focus_set >> (p)) & 1)
static int page = PAGE_HARMO;
static int pidx[NB_PAGES];          /* parametre choisi sur chaque page (PRESETS) */
static int cursor = 0, anchor = 0, step_cursor = 0;
static int dirty = 1;
static int shown_slot = -2, shown_step = -2, shown_beat = -2, shown_arp = -2;
static char msg[32];
static uint32_t msg_until;
static int reset_pending; /* SEL + SAVE : la remise a zero attend SAVE (valider) ou SEL (annuler) */
static int reset_pending_now(void) { return reset_pending; }
static int sel_turned; /* SELECT tourne (ou une combinaison SEL + bouton) pendant que SEL est tenu : SEL relache ne resserre pas */
static int kb_oct;            /* v0.18 : octave du clavier, -3..+3 (OCT- / OCT+) */
static uint8_t key_note[KEY_COUNT]; /* la note jouee par chaque touche, prise a l'appui (l'octave peut changer entre-temps) */
static int msg_dirty;         /* v0.18 : seul le message a change (HARMONIE / CHORDGPT : on ne redessine que le bas) */
static uint32_t draw_us, draw_us_max; /* v0.18 : temps du dernier dessin complet d'une page HARMONIE / CHORDGPT, et le pire */
static int var_kind = -1, var_value = 0; /* variation en cours : -1 aucune, 0 melange, 1 revoicing, 2 Transformer */
static gpt_t gpt;                        /* reglages de ChordGPT */
static gpt_rng_t gpt_rng;
static uint32_t rec_down;                /* REC : moment de l'appui (bref / long) */
static int rec_armed;                    /* enregistrement a la volee pendant la lecture */
static int take_slot = -1;               /* case visee par l'accord en train d'etre joue (-1 : aucun) */
static int mem_sel = 0, mem_cur = -1;    /* SAUVEGARDE : memoire choisie ; memoire du morceau en cours (-1 : aucune) */
static int confirm_act = -1, confirm_mem; /* action qui attend un 2e cran pour confirmer */
static uint32_t confirm_until;
static int prefs_dirty;                  /* reglages MIDI changes, pas encore ecrits */
static uint32_t midi_held[4];            /* notes tenues sur l'entree MIDI */
static int midi_new;                     /* une note MIDI est arrivee pendant ce passage de loop() */

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int sgn(int v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
static int sel_lo(void) { return cursor < anchor ? cursor : anchor; }
static int sel_hi(void) { return cursor > anchor ? cursor : anchor; }
static int in_sel(int i) { return i >= sel_lo() && i <= sel_hi(); }
static void clamp_sel(void) {
  int n = cur_song()->nslots;
  cursor = clampi(cursor, 0, n - 1), anchor = clampi(anchor, 0, n - 1);
}

/* ---- la Gamme : 0 = auto (detectee sur la grille), puis 24 tonalites */
static int key_tonic(void) { return key_index ? (key_index - 1) / 2 : auto_tonic; }
static int key_minor(void) { return key_index ? (key_index - 1) % 2 : auto_minor; }
static void key_text(char *out, int size) {
  cp_strcpy(out, key_index ? "" : "auto ", size);
  cp_strcat(out, NOTE_NAMES[key_tonic()], size);
  cp_strcat(out, key_minor() ? " min" : " maj", size);
}

static void say(const char *s) {
  cp_strcpy(msg, s, sizeof msg);
  msg_until = millis() + 1500;
  msg_dirty = 1;
}
static void say_n(int n, const char *s) {
  char b[32];
  cp_itoa(n, b);
  cp_strcat(b, s, sizeof b);
  say(b);
}
static void say_kv(const char *k, int v) {
  char b[32], d[12];
  cp_strcpy(b, k, sizeof b);
  cp_itoa(v, d);
  cp_strcat(b, d, sizeof b);
  say(b);
}

/* couleur de fonction d'un accord dans la Gamme */
static uint16_t function_color(const chord_t *c) {
  static const uint8_t MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, MIN[7] = {0, 2, 3, 5, 7, 8, 10};
  static const uint16_t BY_DEGREE[7] = {C_TONIQUE, C_SOUSDOM, C_TONIQUE, C_SOUSDOM, C_DOMIN, C_TONIQUE, C_DOMIN};
  int root, color;
  if (!c->n) return C_FILET;
  dg_analyse(key_tonic(), key_minor(), c, &root, &color);
  const uint8_t *sc = key_minor() ? MIN : MAJ;
  for (int i = 0; i < 7; i++)
    if (sc[i] == root) return BY_DEGREE[i];
  return C_EMPRUNT;
}

static void text_center(int cx, int y, const char *s, uint16_t c) {
  text(cx - text_width(s, FONT_SMALL) / 2, y, s, c, FONT_SMALL);
}
static void text_fit8(int x, int y, int w, const char *s, uint16_t c) {
  char b[40];
  cp_strcpy(b, s, sizeof b);
  int n = cp_strlen(b);
  while (n > 0 && text_width(b, FONT_SMALL) > w) b[--n] = 0;
  text(x, y, b, c, FONT_SMALL);
}

static int page_has_grid(void);
static void hm_header(void);
static int hm_page(void) {
  return page == PAGE_HARMO || page == PAGE_CHORD || page == PAGE_SON || page == PAGE_ENV || page == PAGE_FX ||
         page == PAGE_LFO || page == PAGE_MENV || page == PAGE_MDEST || page == PAGE_SEQ || page == PAGE_ARP ||
         page == PAGE_HOME || page == PAGE_SAVE || page == PAGE_MIDI || page == PAGE_PUNCH;
}
static void draw_header(void) {
  char b[16], t[8];
  if (hm_page()) { /* v0.18 : HARMONIE et CHORDGPT ont la nouvelle charte ; v0.20 : ENV et EDIT aussi */
    hm_header();
    return;
  }
  rect(0, 0, SCREEN_W, 21, C_FOND);
  int xp = text(4, 2, PAGE_NAMES[page], C_AMBRE, FONT_SMALL);
  if (rec_armed) rect(xp + 8, 6, 8, 8, C_DOMIN), text(xp + 20, 2, "REC", C_DOMIN, FONT_SMALL);
  else if (loop_on && playing) text(xp + 8, 2, "SEL", C_VERT, FONT_SMALL);
  const song_t *s = cur_song();
  if (mp[MP_CLOCK]) { /* horloge suivie : son tempo */
    uint32_t bpm = clock_bpm();
    if (bpm >= 100) cp_itoa((int)((bpm + 50) / 100), b);
    else cp_strcpy(b, "ext", sizeof b);
  } else {
    cp_itoa(s->tempo, b);
  }
  if (playing) {
    uint32_t beat = (now_tick % (uint32_t)engine_grid_ticks(&en)) / PPQN;
    cp_strcat(b, "  ", 16);
    cp_itoa((int)(beat / s->beats_per_bar) + 1, t);
    cp_strcat(b, t, 16);
    cp_strcat(b, ".", 16);
    cp_itoa((int)(beat % s->beats_per_bar) + 1, t);
    cp_strcat(b, t, 16);
  }
  text(SCREEN_W - text_width(b, FONT_SMALL) - 4, 2, b, playing ? C_VERT : C_TEXTE, FONT_SMALL);
  rect(0, 20, SCREEN_W, 1, C_FILET);
}

static void draw_footer(const char *help) {
  rect(0, SCREEN_H - 20, SCREEN_W, 20, C_FOND);
  rect(0, SCREEN_H - 20, SCREEN_W, 1, C_FILET);
  int m = msg[0] && (int32_t)(millis() - msg_until) < 0;
  text_center(SCREEN_W / 2, SCREEN_H - 18, m ? msg : help, m ? C_AMBRE : C_GRIS);
}

/* ---- la grille compacte : 4 lignes de 4 mesures (pages au-dela). Ambre = curseur, blanc = selection,
 * vert = lecture, points = densite, carre violet = Variation au hasard */
#define G_X 4
#define G_W 232
#define G_Y 25
#define G_ROW 24
#define G_H 21

static int grid_page(const song_t *s) { return song_start_of(s, cursor) / (16 * s->beats_per_bar); }

static void draw_slot(int i, int head) {
  const song_t *s = cur_song();
  int row_beats = 4 * s->beats_per_bar, first = grid_page(s) * 4;
  int a = song_start_of(s, i), b = a + s->slots[i].beats, named = 0;
  const slot_t *x = &s->slots[i];
  const chord_t *c = &x->chord;
  uint16_t vive = function_color(c);
  while (a < b) {
    int row = a / row_beats, end = (row + 1) * row_beats < b ? (row + 1) * row_beats : b;
    int r = row - first;
    if (r >= 0 && r < 4) {
      int x0 = G_X + (a % row_beats) * G_W / row_beats, x1 = G_X + ((end - 1) % row_beats + 1) * G_W / row_beats;
      int y = G_Y + r * G_ROW, w = x1 - x0 - 3;
      rect(x0, y, w, G_H, c->n ? dim(vive) : C_VIDE);
      if (c->n) rect(x0, y, 3, G_H, vive);
      if (c->n && !named) {
        char name[16];
        ch_name(c, name, sizeof name);
        text_fit8(x0 + 5, y + (G_H - 16) / 2, w - 6, name, C_TEXTE);
        named = 1;
        int d = x->var < 0 ? (x->dens + 1) / 2 : 0;
        for (int k = 0; k < d && k < 6; k++) rect(x0 + w - 5 - k * 4, y + G_H - 4, 2, 2, x->dens % 2 ? C_TEXTE : C_AMBRE);
        if (x->var > 0) rect(x0 + w - 6, y + 3, 3, 3, C_EMPRUNT);
      }
      if (head) rect(x0, y + G_H - 3, w, 3, C_VERT);
      if (in_sel(i)) frame(x0, y, w, G_H, C_TEXTE);
      if (i == cursor) frame(x0 + 1, y + 1, w - 2, G_H - 2, C_AMBRE), frame(x0 + 2, y + 2, w - 4, G_H - 4, C_AMBRE);
    }
    a = end;
  }
}

static void draw_grid(void) {
  const song_t *s = cur_song();
  rect(0, G_Y - 4, SCREEN_W, 4 * G_ROW + 2, C_FOND);
  int head = playing ? engine_slot_at(&en, now_tick) : -1;
  for (int i = 0; i < s->nslots; i++) draw_slot(i, i == head);
}

/* ligne d'info sous la grille : accord du curseur, chiffrage, duree ou taille de la selection */
static void draw_chord_info(int y) {
  const song_t *s = cur_song();
  const chord_t *c = &s->slots[cursor].chord;
  char b[40], r[24];
  rect(0, y - 2, SCREEN_W, 18, C_FOND);
  rect(0, y - 2, SCREEN_W, 1, C_FILET);
  if (sel_hi() > sel_lo()) {
    cp_itoa(sel_hi() - sel_lo() + 1, r);
    cp_strcat(r, " cases", sizeof r);
  } else {
    cp_itoa(s->slots[cursor].beats, r);
    cp_strcat(r, " tps", sizeof r);
  }
  int wr = text_width(r, FONT_SMALL);
  text(SCREEN_W - 6 - wr, y, r, C_GRIS, FONT_SMALL);
  if (!c->n) {
    text(6, y, "case vide", C_GRIS, FONT_SMALL);
    return;
  }
  ch_name(c, b, sizeof b);
  int x = text(6, y, b, C_TEXTE, FONT_SMALL) + 8;
  dg_label(key_tonic(), key_minor(), c, b, sizeof b);
  text_fit8(x, y, SCREEN_W - 14 - wr - x, b, C_AMBRE);
}

/* ======================================================================== parametres (PRESETS / ALGORITHM) */
typedef struct {
  const char *label;
  void (*value)(char *out, int size);
  void (*change)(int d);
  uint8_t action; /* ligne action : ALGORITHM vers la droite = executer */
} param_t;

static const char *const ONOFF[2] = {"non", "oui"};

/* ---- actions sur la grille */
static void harmo_rec(void);
static void listen(void) {
  const chord_t *c = render_voicing(cur_song(), cursor, 0);
  for (int i = 0; i < c->n; i++) request(RQ_NOTE, ST_CHORD, c->notes[i], 100, PPQN);
}

static void map_selection(song_t *s, int what, int d) {
  for (int i = sel_lo(); i <= sel_hi(); i++) {
    chord_t *c = &s->slots[i].chord;
    if (!c->n) continue;
    int root, color;
    if (what == 0) { /* couleur */
      dg_analyse(key_tonic(), key_minor(), c, &root, &color);
      dg_build(key_tonic(), key_minor(), root, color + d, c);
    } else if (what == 1) { /* renversement */
      d > 0 ? ch_invert_up(c) : ch_invert_down(c);
    } else { /* transposer d'un demi-ton */
      ch_transpose(c, d);
      ch_sort(c);
    }
  }
}

static void start_variation(int kind) {
  if (var_kind == kind) return;
  const song_t *s = cur_song();
  var_kind = kind, var_value = 0;
  var_lo = sel_lo();
  var_n = edit_copy(s, sel_lo(), sel_hi(), var_orig);
  var_count = var_n;
  var_prev.n = 0;
  for (int j = var_lo - 1; j >= 0; j--)
    if (s->slots[j].chord.n) {
      var_prev = s->slots[j].chord;
      break;
    }
}

static void apply_variation(int d) {
  static slot_t out[MAX_SLOTS] POOL;
  int m;
  if (var_kind == 2) { /* Transformer : variantes 0 ... 32 depuis l'original */
    const song_t *cs = cur_song();
    const chord_t *nxt = 0;
    for (int j = var_lo + var_count; j < cs->nslots && !nxt; j++)
      if (cs->slots[j].chord.n) nxt = &cs->slots[j].chord;
    var_value = clampi(var_value + d, 0, VAR_SPAN);
    gpt.tonic = (uint8_t)key_tonic(), gpt.minor = (uint8_t)key_minor();
    m = gpt_transform(var_orig, var_n, &gpt, var_value, var_prev.n ? &var_prev : 0, nxt, out);
  } else {
    var_value = clampi(var_value + d, -VAR_SPAN, VAR_SPAN);
    m = var_apply(var_kind, var_orig, var_n, var_value, var_prev.n ? &var_prev : 0, out);
  }
  song_t *s = edit_begin(20 + var_kind);
  edit_replace_range(s, var_lo, var_count, out, m);
  song_fit(s);
  edit_end();
  var_count = m;
  anchor = var_lo, cursor = clampi(var_lo + m - 1, 0, cur_song()->nslots - 1);
}

static void var_label(int kind, char *o, int n) {
  char d[8];
  if (var_kind != kind || !var_value) {
    cp_strcpy(o, "original", n);
    return;
  }
  cp_strcpy(o, kind == 0 ? (var_value < 0 ? "decale " : "melange ") : "variante ", n);
  cp_itoa(var_value < 0 ? -var_value : var_value, d);
  cp_strcat(o, d, n);
}

/* ---- HARMONIE */
static void v_degree(char *o, int n) {
  const chord_t *c = &cur_song()->slots[cursor].chord;
  if (!c->n)
    cp_strcpy(o, "vide", n);
  else
    dg_label(key_tonic(), key_minor(), c, o, n);
}
static void c_degree(int d) { /* case du curseur. Sous le I, la case se vide ; une case vide repart du I */
  song_t *s = edit_begin(10);
  chord_t *c = &s->slots[cursor].chord;
  int root, color;
  if (!c->n) {
    if (d > 0) dg_build(key_tonic(), key_minor(), 0, 0, c);
  } else {
    dg_analyse(key_tonic(), key_minor(), c, &root, &color);
    if (root == 0 && d < 0)
      slot_set(&s->slots[cursor], 0, s->slots[cursor].beats);
    else
      dg_build(key_tonic(), key_minor(), dg_step(key_tonic(), key_minor(), root, sgn(d), 0), color, c);
  }
  freeze_key();
  edit_end();
  listen();
}
static void v_color(char *o, int n) {
  int root, color;
  const chord_t *c = &cur_song()->slots[cursor].chord;
  dg_analyse(key_tonic(), key_minor(), c, &root, &color);
  cp_strcpy(o, c->n ? COLOR_NAMES[color] : "-", n);
}
static void c_color(int d) {
  song_t *s = edit_begin(11);
  map_selection(s, 0, sgn(d));
  freeze_key();
  edit_end(), listen();
}
static void v_updown(char *o, int n) { cp_strcpy(o, "haut / bas", n); }
static void c_inversion(int d) {
  song_t *s = edit_begin(12);
  map_selection(s, 1, sgn(d));
  edit_end(), listen();
}
static void v_length(char *o, int n) {
  cp_itoa(cur_song()->slots[cursor].beats, o);
  cp_strcat(o, " tps", n);
}
static void c_length(int d) {
  song_t *s = edit_begin(13);
  if (!edit_set_length(s, sel_lo(), sel_hi(), sgn(d))) say("fin de grille : HOME longueur");
  edit_end(), clamp_sel();
}
static void v_move(char *o, int n) { cp_strcpy(o, "<  1 temps  >", n); }
static void c_move(int d) {
  int lo = sel_lo(), hi = sel_hi();
  song_t *s = edit_begin(17);
  int ok = edit_move(s, &lo, &hi, sgn(d));
  edit_end();
  if (ok)
    anchor = lo, cursor = hi;
  else
    say("bord de la grille");
  clamp_sel();
}
static void v_semitone(char *o, int n) { cp_strcpy(o, "1/2 ton", n); }
static void c_transpose(int d) {
  song_t *s = edit_begin(14);
  map_selection(s, 2, sgn(d));
  edit_end(), listen();
}
static void v_key(char *o, int n) { key_text(o, n); }
static void c_key(int d) { key_index = (key_index + (d > 0 ? 1 : 24)) % 25, rerender(); }
static void v_mix(char *o, int n) { var_label(0, o, n); }
static void c_mix(int d) { start_variation(0), apply_variation(d); }
static void v_revoice(char *o, int n) { var_label(1, o, n); }
static void c_revoice(int d) { start_variation(1), apply_variation(d), listen(); }
static void v_action(char *o, int n) { cp_strcpy(o, "tourner >", n); }
static void c_delete(int d) {
  (void)d;
  song_t *s = edit_begin(-1);
  int n = edit_delete(s, sel_lo(), sel_hi());
  edit_end();
  anchor = cursor = sel_lo(), clamp_sel();
  say_n(n, " case(s) supprimee(s)");
}
/* v0.19 : listes inutilisees depuis la v0.14 retirees (P_SON_*, P_ENV_*, P_FX_*) : plus d'avertissements a la compilation.
 * v0.18 : HARMONIE n'a plus de liste (PRESETS deplace, ALGORITHM regle la duree) ; ses reglages d'accords
 * (degre, couleur, renversement, transposer, gamme, melange, revoicing) sont passes dans CHORDGPT */

/* ---- CHORDGPT */
static void v_style(char *o, int n) { cp_strcpy(o, GPT_STYLE_NAMES[gpt.style], n); }
static void c_style(int d) { gpt.style = (uint8_t)((gpt.style + sgn(d) + GPT_STYLES) % GPT_STYLES), var_kind = -1; }
static void v_level(char *o, int n) { gpt_level_label(gpt.level, o, n); }
static void c_level(int d) { gpt.level = (int8_t)clampi(gpt.level + d, -GPT_LEVELS, GPT_LEVELS), var_kind = -1; }
static void v_transform(char *o, int n) {
  if (!gpt.level)
    cp_strcpy(o, "(Caractere 0)", n);
  else
    var_label(2, o, n);
}
static void c_transform(int d) { start_variation(2), apply_variation(d), listen(); }
static void v_density(char *o, int n) { render_step_label(cur_song()->slots[cursor].dens, o, n); }
static void c_density(int d) {
  int st = clampi(cur_song()->slots[cursor].dens + d, 0, DENS_STEPS);
  song_t *s = edit_begin(15);
  render_set_density(s, sel_lo(), sel_hi(), st);
  edit_end(), listen();
}
static void v_variation(char *o, int n) { render_variation_label(cur_song()->slots[cursor].var, o, n); }
static void c_variation(int d) {
  int v = clampi(cur_song()->slots[cursor].var + d, -VAR_MAX, VAR_MAX);
  song_t *s = edit_begin(16);
  render_set_variation(s, sel_lo(), sel_hi(), v);
  edit_end();
}
static void gpt_ready(void) {
  if (!gpt_rng) gpt_rng = millis() * 2654435761u + 7u;
  gpt.tonic = (uint8_t)key_tonic(), gpt.minor = (uint8_t)key_minor();
}
static void c_propose(int d) {
  (void)d;
  gpt_ready();
  song_t *s = edit_begin(-1);
  int n = gpt_propose(s, sel_lo(), sel_hi(), &gpt, &gpt_rng);
  freeze_key();
  edit_end(), var_kind = -1, listen();
  say_n(n, " accord(s) ChordGPT");
}
static void c_fill(int d) {
  (void)d;
  gpt_ready();
  song_t *s = edit_begin(-1);
  int n = gpt_fill_empties(s, &gpt, &gpt_rng);
  freeze_key();
  edit_end(), var_kind = -1;
  n ? say_n(n, " accord(s) aux vides") : say("aucune case vide");
}
/* v0.18 : la generation d'abord, puis tout ce qui modifie les accords (SEL + REC : proposer / remplir, aussi) */
static const param_t P_CHORD[] = {
    {"Proposer", v_action, c_propose, 1},  {"Remplir vides", v_action, c_fill, 1}, {"Style", v_style, c_style, 0},
    {"Caractere", v_level, c_level, 0},    {"Renversement", v_updown, c_inversion, 0}, {"Densite", v_density, c_density, 0},
    {"Variation", v_variation, c_variation, 0}, {"Transformer", v_transform, c_transform, 0}, /* v0.34 : remontes */
    {"Gamme", v_key, c_key, 0},            {"Degre", v_degree, c_degree, 0},       {"Couleur", v_color, c_color, 0},
    {"Transposer", v_semitone, c_transpose, 0}, {"Melange", v_mix, c_mix, 0},     {"Revoicing", v_revoice, c_revoice, 0},
    {0, 0, 0, 0}};

/* ---- SEQ (les reglages passent par une copie du sequenceur) */
static euclid_t *seq_edit(void) { return &edit_begin(30)->euclid; }
static void seq_done(void) {
  eu_clamp(&songs[1 - play].euclid);
  edit_end();
  step_cursor = clampi(step_cursor, 0, cur_song()->euclid.steps - 1);
}
#define EUC (cur_song()->euclid)
static void v_hits(char *o, int n) { (void)n, cp_itoa(EUC.hits, o); }
static void c_hits(int d) { euclid_t *e = seq_edit(); e->hits = (uint8_t)clampi(e->hits + d, 0, e->steps), seq_done(); }
static void v_steps(char *o, int n) { (void)n, cp_itoa(EUC.steps, o); }
static void c_steps(int d) { euclid_t *e = seq_edit(); e->steps = (uint8_t)clampi(e->steps + d, 1, EU_MAX_STEPS), seq_done(); }
static void v_rot(char *o, int n) { (void)n, cp_itoa(EUC.rotation, o); }
static void c_rot(int d) { euclid_t *e = seq_edit(); e->rotation = (uint8_t)((e->rotation + d + 64 * e->steps) % e->steps), seq_done(); }
static void v_acc(char *o, int n) { (void)n, cp_itoa(EUC.accents, o); }
static void c_acc(int d) { euclid_t *e = seq_edit(); e->accents = (uint8_t)clampi(e->accents + d, 0, e->hits), seq_done(); }
static void v_ghost(char *o, int n) { (void)n, cp_itoa(EUC.ghosts, o); }
static void c_ghost(int d) { euclid_t *e = seq_edit(); e->ghosts = (uint8_t)clampi(e->ghosts + d, 0, e->steps - e->hits), seq_done(); }
static void v_res(char *o, int n) { cp_strcpy(o, RES_NAMES[EUC.resolution], n); }
static void c_res(int d) { euclid_t *e = seq_edit(); e->resolution = (uint8_t)clampi(e->resolution + sgn(d), 0, NB_RES - 1), seq_done(); }
static void v_gate(char *o, int n) {
  if (EUC.legato) {
    cp_strcpy(o, "LEG", n);
    return;
  }
  char d[4] = {',', (char)('0' + EUC.gate_cs / 10 % 10), (char)('0' + EUC.gate_cs % 10), 0};
  cp_itoa(EUC.gate_cs / 100, o);
  cp_strcat(o, d, n);
  cp_strcat(o, " s", n);
}
static void c_gate(int d) { /* 0,1 s ... 5 s puis LEG */
  euclid_t *e = seq_edit();
  if (e->legato) {
    if (d < 0) e->legato = 0;
  } else if (d > 0 && e->gate_cs >= 500) {
    e->legato = 1;
  } else {
    e->gate_cs = (uint16_t)clampi(e->gate_cs + d * 10, 10, 500);
  }
  seq_done();
}
static void v_reset(char *o, int n) {
  static const char *const R[4] = {"grille", "mesure", "accord", "libre"};
  cp_strcpy(o, R[EUC.reset % 4], n);
}
static void c_reset(int d) { euclid_t *e = seq_edit(); e->reset = (uint8_t)((e->reset + sgn(d) + 4) % 4), seq_done(); }
static void v_human(char *o, int n) {
  static const char *const H[NB_HUMAN] = {"coupee", "legere", "moyenne", "forte", "tres forte"};
  cp_strcpy(o, H[EUC.humanize], n);
}
static void c_human(int d) { euclid_t *e = seq_edit(); e->humanize = (uint8_t)clampi(e->humanize + sgn(d), 0, NB_HUMAN - 1), seq_done(); }
static const param_t P_SEQ[] = {
    {"Coups", v_hits, c_hits, 0},     {"Pas", v_steps, c_steps, 0},         {"Rotation", v_rot, c_rot, 0},
    {"Accents", v_acc, c_acc, 0},     {"Fantomes", v_ghost, c_ghost, 0},    {"Resolution", v_res, c_res, 0},
    {"Duree note", v_gate, c_gate, 0}, {"Redemarrage", v_reset, c_reset, 0}, {"Humain", v_human, c_human, 0},
    {0, 0, 0, 0}};

/* ---- ARP */
static arp_t *arp_edit(void) { return &edit_begin(NOHIST)->arp; }
static void arp_done(void) { arp_clamp(&songs[1 - play].arp), edit_end(); }
#define ARP (cur_song()->arp)
static void v_arp_on(char *o, int n) { cp_strcpy(o, ARP.on ? "marche" : "arret", n); }
static void c_arp_on(int d) { arp_t *a = arp_edit(); a->on = d > 0, arp_done(); }
static void v_motif(char *o, int n) { cp_strcpy(o, MOTIFS[ARP.motif][0], n); }
static void c_motif(int d) { arp_t *a = arp_edit(); a->motif = (uint8_t)((a->motif + d + 10 * NB_MOTIFS) % NB_MOTIFS), arp_done(); }
static void v_dir(char *o, int n) { cp_strcpy(o, DIR_NAMES[ARP.direction], n); }
static void c_dir(int d) { arp_t *a = arp_edit(); a->direction = (uint8_t)((a->direction + sgn(d) + NB_DIRS) % NB_DIRS), arp_done(); }
static void v_ares(char *o, int n) { cp_strcpy(o, ARES_NAMES[ARP.resolution], n); }
static void c_ares(int d) { arp_t *a = arp_edit(); a->resolution = (uint8_t)clampi(a->resolution + sgn(d), 0, NB_ARES - 1), arp_done(); }
static void v_oct(char *o, int n) { (void)n, cp_itoa(ARP.octaves, o); }
static void c_oct(int d) { arp_t *a = arp_edit(); a->octaves = (uint8_t)clampi(a->octaves + sgn(d), 1, 4), arp_done(); }
static void v_src(char *o, int n) {
  static const char *const S[3] = {"accord", "tonalite", "libre"};
  cp_strcpy(o, S[ARP.source % 3], n);
}
static void c_src(int d) { arp_t *a = arp_edit(); a->source = (uint8_t)((a->source + sgn(d) + 3) % 3), arp_done(); }
static void v_bass(char *o, int n) {
  char d[4];
  if (ARP.bass == 0) {
    cp_strcpy(o, "coupee", n);
  } else if (ARP.bass <= BASS_COUNT_MAX) {
    cp_strcpy(o, "forts ", n);
    cp_itoa(ARP.bass, d);
    cp_strcat(o, d, n);
    cp_strcat(o, "/8", n);
  } else {
    cp_strcpy(o, BASS_MOTIFS[ARP.bass - BASS_COUNT_MAX - 1][0], n);
  }
}
static void c_bass(int d) { arp_t *a = arp_edit(); a->bass = (uint8_t)clampi(a->bass + sgn(d), 0, BASS_MAX), arp_done(); }
static void v_agate(char *o, int n) {
  cp_itoa(ARP.gate_pct, o);
  cp_strcat(o, " %", n);
}
static void c_agate(int d) { arp_t *a = arp_edit(); a->gate_pct = (uint8_t)clampi(a->gate_pct + 5 * sgn(d), 10, 100), arp_done(); }
static void v_swing(char *o, int n) {
  cp_itoa(ARP.swing_pct, o);
  cp_strcat(o, " %", n);
}
static void c_swing(int d) { arp_t *a = arp_edit(); a->swing_pct = (uint8_t)clampi(a->swing_pct + 5 * sgn(d), 0, 50), arp_done(); }
static void v_retrig(char *o, int n) { cp_strcpy(o, ONOFF[ARP.retrig != 0], n); }
static void c_retrig(int d) { arp_t *a = arp_edit(); a->retrig = d > 0, arp_done(); }
static const param_t P_ARP[] = {
    {"Arpege", v_arp_on, c_arp_on, 0}, {"Motif", v_motif, c_motif, 0},     {"Sens", v_dir, c_dir, 0},
    {"Resolution", v_ares, c_ares, 0}, {"Octaves", v_oct, c_oct, 0},       {"Source", v_src, c_src, 0},
    {"Basse", v_bass, c_bass, 0},      {"Duree note", v_agate, c_agate, 0}, {"Swing", v_swing, c_swing, 0},
    {"Relance", v_retrig, c_retrig, 0}, {0, 0, 0, 0}};

/* ---- HOME */
static void v_tempo(char *o, int n) { (void)n, cp_itoa(cur_song()->tempo, o); }
static void c_tempo(int d) {
  song_t *s = edit_begin(NOHIST);
  s->tempo = (uint16_t)clampi(s->tempo + d, 40, 240);
  edit_end();
}
static void v_bpb(char *o, int n) {
  cp_itoa(cur_song()->beats_per_bar, o);
  cp_strcat(o, "/4", n);
}
static void c_bpb(int d) {
  song_t *s = edit_begin(40);
  song_set_beats_per_bar(s, s->beats_per_bar + sgn(d));
  edit_end(), clamp_sel();
}
static void v_bars(char *o, int n) {
  cp_itoa(cur_song()->bars, o);
  cp_strcat(o, " mes.", n);
}
static void c_bars(int d) {
  song_t *s = edit_begin(41);
  song_set_bars(s, s->bars + sgn(d));
  edit_end(), clamp_sel();
}
static void v_metro(char *o, int n) { cp_strcpy(o, ONOFF[cur_song()->metronome != 0], n); }
static void c_metro(int d) {
  song_t *s = edit_begin(NOHIST);
  s->metronome = d > 0;
  edit_end();
}
static void v_voices(int k, char *o, int n) {
  if (cur_song()->voices[k])
    cp_itoa(cur_song()->voices[k], o);
  else
    cp_strcpy(o, "toutes", n);
}
static void c_voices(int k, int d) {
  song_t *s = edit_begin(NOHIST);
  s->voices[k] = (uint8_t)clampi(s->voices[k] + sgn(d), 0, 8);
  edit_end();
}
static void v_vo0(char *o, int n) { v_voices(0, o, n); }
static void c_vo0(int d) { c_voices(0, d); }
static void v_vo1(char *o, int n) { v_voices(1, o, n); }
static void c_vo1(int d) { c_voices(1, d); }
/* v0.27 : Bluetooth MIDI. Le FM-1 s'annonce comme appareil BLE MIDI (l'OP-1 Field, un Mac, un iPad s'y connectent) ;
 * les notes recues passent par midi_read comme celles de l'USB, midi_send part aussi en Bluetooth. bt_enable se
 * demande depuis loop() et peut repondre "occupe" : on redemande toutes les 1/2 s jusqu'a ce qu'il accepte */
static int bt_pending = 1;      /* (re)demander bt_enable */
static uint32_t bt_try;
static int bt_shown = -1;       /* le dernier etat annonce */
static void bt_service(void) {
#if FOMA_BLUETOOTH
  if (bt_pending && (int32_t)(millis() - bt_try) >= 0) {
    bt_try = millis() + 500u;
    if (bt_enable(mp[MP_BTOFF] ? 0 : BT_MIDI) == 0) bt_pending = 0;
  }
  bt_status_t st;
  bt_status(&st);
  int c = st.ble_state == BLE_READY || st.ble_state == BLE_CONNECTED;
  if (bt_shown >= 0 && c != bt_shown) say(c ? "Bluetooth connecte" : "Bluetooth deconnecte");
  bt_shown = c;
#endif
}
/* v0.37 : le commutateur audio USB (page MIDI) : off, entree (l'ordinateur joue dans le FM-1), sortie (l'ordinateur
 * enregistre le FM-1, par defaut), entree + sortie (a valider par SEL : le son peut boucler). ALGORITHM choisit ; le
 * choix s'applique 1,2 s apres (le FM-1 se debranche et se rebranche de l'ordinateur) */
static const uint8_t USBA_MODE[4] = {2, 0, 1, 3}, USBA_CODE[4] = {1, 2, 0, 3}; /* code garde -> mode, et retour */
static const char *const USBA_NAME[4] = {"off", "entree", "sortie", "entree + sortie"};
static int usba_pend = -1;
#define USBA_ROW 10 /* sa ligne dans P_MIDI */
static uint32_t usba_t;
static int usba_mode(void) { return USBA_MODE[mp[MP_USBA] & 3]; }
static void usba_apply(int m) {
  mp[MP_USBA] = USBA_CODE[m & 3], prefs_dirty = 1;
#if FOMA_USB_AUDIO
  usb_audio_mode(m, millis());
#endif
  say(m == 0 ? "audio USB coupe" : m == 1 ? "audio USB : entree" : m == 2 ? "audio USB : sortie" : "audio USB : entree + sortie");
}
static void v_usba(char *o, int n) {
  int c = usba_mode(), p = usba_pend < 0 ? c : usba_pend;
  cp_strcpy(o, USBA_NAME[p], n);
  if (p != c) cp_strcat(o, p == 3 ? " : SEL valide" : " ...", n);
}
static void c_usba(int d) {
  int p = usba_pend < 0 ? usba_mode() : usba_pend;
  usba_pend = (p + (d > 0 ? 1 : 3)) % 4, usba_t = millis();
}
static void bt_text(char *o, int n) { /* l'etat, pour la page MIDI */
#if FOMA_BLUETOOTH
  bt_status_t st;
  bt_status(&st);
  if (mp[MP_BTOFF]) cp_strcpy(o, "Bluetooth coupe", n);
  else if (!st.ready) cp_strcpy(o, "Bluetooth : demarrage", n);
  /* v0.34 : READY = l'appareil a demande les notifications : le FM-1 peut lui envoyer ; CONNECTED seul = il ne fait
   * qu'envoyer vers le FM-1 (il n'ecoute pas) */
  else if (st.ble_state == BLE_READY) cp_strcpy(o, "BT connecte : recoit et envoie", n);
  else if (st.ble_state == BLE_CONNECTED) cp_strcpy(o, "BT connecte : recoit seulement", n);
  else cp_strcpy(o, "Bluetooth : en attente", n);
#else
  cp_strcpy(o, "Bluetooth absent", n);
#endif
}
static void v_bt(char *o, int n) { cp_strcpy(o, mp[MP_BTOFF] ? "non" : "oui", n); }
static void c_bt(int d) { mp[MP_BTOFF] = (uint8_t)(d < 0), prefs_dirty = 1, bt_pending = 1; }
static void a_bt_forget(int d) {
  (void)d;
#if FOMA_BLUETOOTH
  say(ble_forget() == 0 ? "appairages oublies" : "Bluetooth occupe, recommencer");
#endif
}
/* v0.23 : le clavier (gardes avec les reglages MIDI, en quittant REGLAGES) */
static const char *const KB_LABELS[3] = {"normal", "ChoralRoot", "fond. a gauche"};
static void kb_reset_state(void);
static void v_kbd(char *o, int n) { cp_strcpy(o, KB_LABELS[mp[MP_KBD] % 3], n); }
static void c_kbd(int d) { mp[MP_KBD] = (uint8_t)clampi(mp[MP_KBD] + sgn(d), 0, 2), prefs_dirty = 1, kb_reset_state(); }
static void v_klock(char *o, int n) { cp_strcpy(o, mp[MP_LOCK] ? "oui" : "non", n); }
static void c_klock(int d) { mp[MP_LOCK] = (uint8_t)(d > 0), prefs_dirty = 1, kb_reset_state(); }
/* v0.38 : la langue de l'interface (hm_tr.h) */
static void v_lang(char *o, int n) { (cp_strcpy)(o, hm_lang ? "Francais" : "English", n); }
static void c_lang(int d) { (void)d, hm_lang ^= 1, mp[MP_LANG] = hm_lang, prefs_dirty = 1, dirty = 1; }
static const param_t P_HOME[] = {
    {"Tempo", v_tempo, c_tempo, 0},        {"Mesure", v_bpb, c_bpb, 0},          {"Longueur", v_bars, c_bars, 0},
    {"Metronome", v_metro, c_metro, 0},    {"Gamme", v_key, c_key, 0},           {"Voix accords", v_vo0, c_vo0, 0},
    {"Voix arpege", v_vo1, c_vo1, 0},      {"Clavier", v_kbd, c_kbd, 0},          {"Lock", v_klock, c_klock, 0},
    {"Language / Langue", v_lang, c_lang, 0}, {0, 0, 0, 0}};


/* ---- SON (bouton ENV) : un element choisi avec SELECT ; OCT-/OCT+ = son octave */
static sound_t *snd_edit(void) { return &edit_begin(NOHIST)->sound; }
#define SND (cur_song()->sound)
static uint8_t *elem_volume(song_t *s) { return son_elem == 0 ? &s->chord_volume : son_elem == 1 ? &s->arp.volume : &s->bass_volume; }
static int8_t *elem_octave(song_t *s) { return son_elem == 0 ? &s->oct_chord : son_elem == 1 ? &s->oct_arp : &s->oct_bass; }
static void v_vol(char *o, int n) { (void)n, cp_itoa(*elem_volume((song_t *)cur_song()), o); }
static void c_vol(int d) {
  song_t *s = edit_begin(NOHIST);
  uint8_t *v = elem_volume(s);
  *v = (uint8_t)clampi(*v + 2 * d, 0, 100);
  edit_end();
}
static void v_octave(char *o, int n) {
  int x = *elem_octave((song_t *)cur_song());
  cp_strcpy(o, x > 0 ? "+" : "", n);
  char d[6];
  cp_itoa(x, d);
  cp_strcat(o, d, n);
}
static void c_octave(int d) {
  song_t *s = edit_begin(NOHIST);
  int8_t *o = elem_octave(s);
  *o = (int8_t)clampi(*o + sgn(d), -2, 2);
  edit_end();
}
static void v_ratio(char *o, int n) { cp_strcpy(o, FM_RATIO_NAMES[SND.fm_ratio % NB_FM_RATIOS], n); }
static void c_ratio(int d) { sound_t *x = snd_edit(); x->fm_ratio = (uint8_t)clampi(x->fm_ratio + sgn(d), 0, NB_FM_RATIOS - 1), edit_end(); }
static void v_index(char *o, int n) { (void)n, cp_itoa(SND.fm_index, o); }
static void c_index(int d) { sound_t *x = snd_edit(); x->fm_index = (uint8_t)clampi(x->fm_index + 2 * d, 0, 100), edit_end(); }
static void v_wave(char *o, int n) { cp_strcpy(o, WAVE_NAMES[SND.wave[son_elem] % NB_WAVES], n); }
static void c_wave(int d) { sound_t *x = snd_edit(); x->wave[son_elem] = (uint8_t)((x->wave[son_elem] + sgn(d) + NB_WAVES) % NB_WAVES), edit_end(); }
/* moteur de l'element : le notre, ou un son DX7 de la banque */
static void v_engine(char *o, int n) {
  int dx = SND.engine[son_elem] == ENG_DX7;
  cp_strcpy(o, dx ? "DX7" : son_elem ? "oscillateur" : "FM 2 op.", n);
}
static void c_engine(int d) {
  sound_t *x = snd_edit();
  x->engine[son_elem] = (uint8_t)(d > 0 ? ENG_DX7 : ENG_OWN);
  edit_end();
  dirty = 1;
}
/* numero d'un son : 1-144 pour la banque, U1-U16 pour les sons retouches */
static void patch_no(int p, char *o, int n) {
  char d[6];
  if (p >= DX7_FACTORY) cp_strcpy(o, "U", n), cp_itoa(p - DX7_FACTORY + 1, d), cp_strcat(o, d, n);
  else cp_itoa(p + 1, o);
}
static void v_patch(char *o, int n) {
  char b[12];
  patch_no(SND.patch[son_elem], o, n), cp_strcat(o, " ", n);
  cp_strcat(o, synth_patch_name(SND.patch[son_elem], b), n);
}
static void c_patch(int d);
static void v_patch(char *o, int n);
/* v0.19 : PRESETS seul (HARMONIE, CHORDGPT, SEQ) = le son des accords ; v0.20 : ENV, EDIT = le son de l'instrument */
static void elem_patch(int e, int d) {
  static const char *const N[3] = {"Accords : ", "Arpege : ", "Basse : "};
  char b[40];
  int keep = son_elem, l;
  son_elem = e;
  c_patch(d);
  cp_strcpy(b, N[e], sizeof b);
  l = cp_strlen(b);
  v_patch(b + l, (int)sizeof b - l);
  son_elem = keep;
  say(b);
}
static void chord_patch(int d) { elem_patch(0, d); }
static void c_patch(int d) { /* passe les sons retouches vides */
  int p = SND.patch[son_elem], dir = d > 0 ? 1 : -1;
  for (int steps = d > 0 ? d : -d; steps > 0; steps--) {
    int q = p + dir;
    while (q >= 0 && q < synth_patch_count() && !synth_patch_valid(q)) q += dir;
    if (q < 0 || q >= synth_patch_count()) break;
    p = q;
  }
  sound_t *x = snd_edit();
  if (x->patch[son_elem] != (uint8_t)p) { /* v0.28 : un autre son repart de ses vraies valeurs (plus de retouches) */
    int k = son_elem;
    x->e_bright[k] = x->e_atk[k] = x->e_dec[k] = x->e_rel[k] = x->e_sus[k] = 0, x->e_fb[k] = x->e_alg[k] = 255;
  }
  x->patch[son_elem] = (uint8_t)p;
  edit_end();
  dirty = 1;
}
static void v_dxv(char *o, int n) { cp_itoa(SND.dx_voices ? SND.dx_voices : SYNTH_DX7_VOICES_CHORD, o), (void)n; }
static void c_dxv(int d) {
  sound_t *x = snd_edit();
  x->dx_voices = (uint8_t)clampi((x->dx_voices ? x->dx_voices : SYNTH_DX7_VOICES_CHORD) + d, 2, SYNTH_DX7_VOICES_CHORD);
  edit_end();
}
static void v_mod_on(char *o, int n) { cp_strcpy(o, ONOFF[SND.mod_on >> son_elem & 1], n); }
static void c_mod_on(int d) {
  sound_t *x = snd_edit();
  x->mod_on = (uint8_t)(d > 0 ? x->mod_on | 1 << son_elem : x->mod_on & ~(1 << son_elem));
  edit_end();
}

/* ---- ENVELOPPE (2e appui sur ENV) : l'enveloppe de l'element choisi */
static void fmt_ms(char *o, int ms, int n) { /* "35 ms", "1.2 s" */
  char d[8];
  if (ms < 1000) {
    cp_itoa(ms, o), cp_strcat(o, " ms", n);
    return;
  }
  cp_itoa(ms / 1000, o), cp_strcat(o, ".", n), cp_itoa(ms / 100 % 10, d), cp_strcat(o, d, n), cp_strcat(o, " s", n);
}
/* un reglage 0-100 du son de l'element choisi (pas de `step`) */
#define ENV_SET(field, step)                                                  \
  sound_t *x = snd_edit();                                                    \
  x->field = (uint8_t)clampi(x->field + (step) * d, 0, 100);                  \
  edit_end()
static void v_atk(char *o, int n) { fmt_ms(o, synth_time_ms(SND.attack[son_elem]) - 8, n); }
static void c_atk(int d) { ENV_SET(attack[son_elem], 1); }
static void v_dec(char *o, int n) { fmt_ms(o, synth_time_ms(SND.decay[son_elem]), n); }
static void c_dec(int d) { ENV_SET(decay[son_elem], 1); }
static void v_sus(char *o, int n) { cp_itoa(SND.sustain[son_elem], o), cp_strcat(o, " %", n); }
static void c_sus(int d) { ENV_SET(sustain[son_elem], 2); }
static void v_rel(char *o, int n) { fmt_ms(o, synth_time_ms(SND.release[son_elem]), n); }
static void c_rel(int d) { ENV_SET(release[son_elem], 1); }
static void v_fdecay(char *o, int n) { fmt_ms(o, synth_time_ms(SND.fm_decay), n); }
static void c_fdecay(int d) { ENV_SET(fm_decay, 1); }
/* DX7 : le son a ses propres enveloppes ; on peut y ajouter la notre */
static void v_dxenv(char *o, int n) { cp_strcpy(o, SND.dx_env >> son_elem & 1 ? "+ la notre" : "du son", n); }
static void c_dxenv(int d) {
  sound_t *x = snd_edit();
  x->dx_env = (uint8_t)(d > 0 ? x->dx_env | 1 << son_elem : x->dx_env & ~(1 << son_elem));
  edit_end();
}

/* ---- SAUVEGARDE (3e appui sur HOME) : SELECT = la memoire ; actions (tourner a droite) */
static const param_t P_EMPTY[] = {{0, 0, 0, 0}};
static void mem_name(int k, char *o, int n) {
  char d[6];
  cp_strcpy(o, "M", n), cp_itoa(k + 1, d), cp_strcat(o, d, n);
}
/* une action qui ecrase ou efface : un 1er cran demande, un 2e (dans les 3 s) confirme */
static int force_ok; /* v0.21 : SAUVEGARDE, l'action a deja ete validee avec SEL */
static int confirmed(int act, const char *question) {
  if (force_ok) return 1;
  if (confirm_act == act && confirm_mem == mem_sel && (int32_t)(millis() - confirm_until) < 0) {
    confirm_act = -1;
    return 1;
  }
  char b[32];
  mem_name(mem_sel, b, sizeof b);
  cp_strcat(b, question, sizeof b);
  confirm_act = act, confirm_mem = mem_sel, confirm_until = millis() + 3000;
  say(b);
  msg_until = confirm_until;
  return 0;
}
/* ecrit le morceau dans la memoire k, puis la flash */
static void save_to(int k) {
  char b[32];
  if (playing) {
    say("arreter la lecture d'abord");
    return;
  }
  if (store_put(k, cur_song(), &gpt, key_index) != 0) {
    say("memoire pleine");
    return;
  }
  store_set_last(k);
  for (int i = 0; i < MP_N; i++) store_prefs()[i] = mp[i];
  mem_name(k, b, sizeof b);
  if (store_commit() != 0) {
    say("erreur d'ecriture");
    return;
  }
  mem_cur = k, prefs_dirty = 0, song_dirty = 0;
  cp_strcat(b, " sauve", sizeof b);
  say(b);
}
static void a_save(int d) {
  (void)d;
  if (playing) {
    say("arreter la lecture d'abord");
    return;
  }
  if (store_used(mem_sel) && mem_sel != mem_cur && !confirmed(0, " : remplacer ? (encore)")) return;
  save_to(mem_sel);
}
static int load_mem(int k) {
  song_t *s = edit_begin(NOHIST);
  int ki = key_index;
  if (store_load(k, s, &gpt, &ki) != 0) {
    edit_end();
    return -1;
  }
  key_index = ki, key_frozen = 0;
  edit_end();
  hist_clear();
  cursor = anchor = 0, mem_cur = k, song_dirty = 0;
  return 0;
}
static void a_load(int d) {
  (void)d;
  char b[32];
  if (store_used(mem_sel) && song_dirty && !confirmed(2, " : perdre actuel ? (encore)")) return;
  mem_name(mem_sel, b, sizeof b);
  if (!store_used(mem_sel)) {
    cp_strcat(b, " est vide", sizeof b);
  } else if (load_mem(mem_sel) != 0) {
    cp_strcat(b, " illisible", sizeof b);
  } else {
    cp_strcat(b, " charge", sizeof b);
  }
  say(b);
}
static void a_erase(int d) {
  (void)d;
  if (!store_used(mem_sel)) return;
  if (playing) {
    say("arreter la lecture d'abord");
    return;
  }
  if (!confirmed(1, " : effacer ? (encore)")) return;
  store_erase(mem_sel);
  if (mem_cur == mem_sel) mem_cur = -1;
  say(store_commit() == 0 ? "efface" : "erreur d'ecriture");
}
static void a_new(int d) {
  (void)d;
  if (song_dirty && !confirmed(3, " : perdre actuel ? (encore)")) return;
  song_t *s = edit_begin(NOHIST);
  sound_t keep = s->sound;
  int tempo = s->tempo;
  song_init(s);
  s->sound = keep, s->tempo = (uint16_t)tempo, s->metronome = 0;
  edit_end();
  hist_clear();
  cursor = anchor = 0, mem_cur = -1, song_dirty = 0;
  say("nouveau morceau");
}
static void v_go(char *o, int n) { cp_strcpy(o, "tourner >", n); }
static void v_selok(char *o, int n) { cp_strcpy(o, "SEL", n); }
static const param_t P_SAVE[] = {{"Sauver", v_selok, a_save, 1}, {"Charger", v_selok, a_load, 1},
                                 {"Effacer", v_selok, a_erase, 1}, {"Nouveau morceau", v_selok, a_new, 1}, {0, 0, 0, 0}};

/* ---- MIDI (4e appui sur HOME) */
static void apply_midi(void) {
  static const uint8_t FROM[4] = {0, MIDI_USB, MIDI_TRS, MIDI_ANY};
  int ext = mp[MP_CLOCK] || mp[MP_SEND];
  if (ext != ext_clock && playing) request(RQ_STOP, 0, 0, 0, 0);
  clock_follow(FROM[mp[MP_CLOCK] & 3]);
  clock_send(mp[MP_SEND]);
  if (ext && !ext_clock) clock_stop();
  ext_clock = (uint8_t)ext;
}
static void mp_change(int i, int d, int lo, int hi) {
  mp[i] = (uint8_t)clampi(mp[i] + sgn(d), lo, hi);
  prefs_dirty = 1;
  apply_midi();
}
static void v_ch(int v, char *o, int n) {
  if (v) cp_strcpy(o, "canal ", n), cp_itoa(v, o + 6);
  else cp_strcpy(o, "coupee", n);
}
static void v_clock(char *o, int n) {
  static const char *const N[4] = {"interne", "suit USB", "suit jack", "suit tout"};
  cp_strcpy(o, N[mp[MP_CLOCK] & 3], n);
}
static void c_clock(int d) { mp_change(MP_CLOCK, d, 0, 3); }
static void v_send(char *o, int n) { cp_strcpy(o, ONOFF[mp[MP_SEND] != 0], n); }
static void c_send(int d) { mp_change(MP_SEND, d, 0, 1); }
static void v_och(char *o, int n) { v_ch(mp[MP_OUT_CHORD], o, n); }
static void c_och(int d) { mp_change(MP_OUT_CHORD, d, 0, 16); }
static void v_oar(char *o, int n) { v_ch(mp[MP_OUT_ARP], o, n); }
static void c_oar(int d) { mp_change(MP_OUT_ARP, d, 0, 16); }
static void v_oba(char *o, int n) { v_ch(mp[MP_OUT_BASS], o, n); }
static void c_oba(int d) { mp_change(MP_OUT_BASS, d, 0, 16); }
static void v_oke(char *o, int n) { v_ch(mp[MP_OUT_KEYS], o, n); }
static void c_oke(int d) { mp_change(MP_OUT_KEYS, d, 0, 16); }
static void v_in(char *o, int n) {
  if (mp[MP_IN] == MIDI_IN_ALL) cp_strcpy(o, "tous canaux", n);
  else v_ch(mp[MP_IN], o, n);
}
static void c_in(int d) { mp_change(MP_IN, d, 0, MIDI_IN_ALL); }
static void v_local(char *o, int n) { cp_strcpy(o, ONOFF[mp[MP_LOCAL] != 0], n); }
static void c_local(int d) { mp_change(MP_LOCAL, d, 0, 1); }
static const param_t P_MIDI[] = {
    {"Horloge", v_clock, c_clock, 0},      {"Envoi horloge", v_send, c_send, 0}, {"Sortie accords", v_och, c_och, 0},
    {"Sortie arpege", v_oar, c_oar, 0},    {"Sortie basse", v_oba, c_oba, 0},    {"Sortie clavier", v_oke, c_oke, 0},
    {"Entree notes", v_in, c_in, 0},       {"Son interne", v_local, c_local, 0}, {"Bluetooth MIDI", v_bt, c_bt, 0},
    {"Oublier appairages", v_action, a_bt_forget, 1}, {"Audio USB", v_usba, c_usba, 0}, {0, 0, 0, 0}};

/* ---- FX : echo, chorus, saturation (FX a nouveau : l'effet suivant) */
static const uint8_t ON_MASKS[5] = {1, 2, 4, 3, 7};
static const char *const ON_NAMES[5] = {"accords", "arpege", "basse", "acc. + arpege", "tout"};
static void v_on(uint8_t m, char *o, int n) {
  for (int i = 0; i < 5; i++)
    if (ON_MASKS[i] == m) cp_strcpy(o, ON_NAMES[i], n);
}
static uint8_t on_next(uint8_t m, int d) {
  int i = 0;
  while (i < 5 && ON_MASKS[i] != m) i++;
  return ON_MASKS[clampi((i < 5 ? i : 4) + sgn(d), 0, 4)];
}
static void v_pct(int v, char *o, int n) { cp_itoa(v, o), cp_strcat(o, " %", n); }
static void v_esend(char *o, int n) { v_pct(SND.send, o, n); }
static void c_esend(int d) { ENV_SET(send, 2); }
static void v_etime(char *o, int n) { cp_strcpy(o, ECHO_TIME_NAMES[SND.echo_time % NB_ECHO_TIMES], n); }
static void c_etime(int d) {
  sound_t *x = snd_edit();
  x->echo_time = (uint8_t)clampi(x->echo_time + sgn(d), 0, NB_ECHO_TIMES - 1);
  edit_end();
}
static void v_efb(char *o, int n) { v_pct(SND.echo_fb, o, n); }
static void c_efb(int d) {
  sound_t *x = snd_edit();
  x->echo_fb = (uint8_t)clampi(x->echo_fb + 5 * d, 0, 95);
  edit_end();
}
static void v_etone(char *o, int n) { cp_itoa(SND.echo_tone, o), (void)n; }
static void c_etone(int d) { ENV_SET(echo_tone, 2); }
static void v_eon(char *o, int n) { v_on(SND.echo_on, o, n); }
static void c_eon(int d) {
  sound_t *x = snd_edit();
  x->echo_on = on_next(x->echo_on, d);
  edit_end();
}
static void v_cmix(char *o, int n) { v_pct(SND.cho_mix, o, n); }
static void c_cmix(int d) { ENV_SET(cho_mix, 5); }
static void v_crate(char *o, int n) { /* 0,1 .. 5 Hz */
  int h = 10 + SND.cho_rate * 490 / 100;
  char d[6];
  cp_itoa(h / 100, o), cp_strcat(o, ".", n), cp_itoa(h / 10 % 10, d), cp_strcat(o, d, n), cp_strcat(o, " Hz", n);
}
static void c_crate(int d) { ENV_SET(cho_rate, 2); }
static void v_cdep(char *o, int n) { v_pct(SND.cho_depth, o, n); }
static void c_cdep(int d) { ENV_SET(cho_depth, 5); }
static void v_con(char *o, int n) { v_on(SND.cho_on, o, n); }
static void c_con(int d) {
  sound_t *x = snd_edit();
  x->cho_on = on_next(x->cho_on, d);
  edit_end();
}
static void v_damt(char *o, int n) { v_pct(SND.drv_amt, o, n); }
static void c_damt(int d) { ENV_SET(drv_amt, 2); }
static void v_dlev(char *o, int n) { cp_itoa(SND.drv_level, o), (void)n; }
static void c_dlev(int d) { ENV_SET(drv_level, 2); }
static void v_don(char *o, int n) { v_on(SND.drv_on, o, n); }
static void c_don(int d) {
  sound_t *x = snd_edit();
  x->drv_on = on_next(x->drv_on, d);
  edit_end();
}

/* ---- RETOUCHE (ENV, 2e appui) : retoucher le son DX7 de l'element, puis le sauver (U1-U16) */
static void v_off(int v, char *o, int n) {
  if (!v) {
    cp_strcpy(o, "0", n);
    return;
  }
  cp_strcpy(o, v > 0 ? "+" : "-", n), cp_itoa(v > 0 ? v : -v, o + 1);
}
static void e_nudge(int8_t *f, int d, int step) {
  *f = (int8_t)clampi(*f + step * d, -60, 60);
}
static void v_ebr(char *o, int n) { v_off(SND.e_bright[son_elem], o, n); }
static void c_ebr(int d) {
  sound_t *x = snd_edit();
  e_nudge(&x->e_bright[son_elem], d, 2);
  edit_end();
}
/* v0.28 : l'enveloppe de volume du son DX7, retouchee directement. On montre la valeur du porteur le plus fort, en
 * duree pour Attaque / Declin / Relache (0-99, + = plus long : 99 - la vitesse DX7) et en niveau pour le Maintien
 * (0-99). Un cran = un pas, de 0 a 99, sans zone morte : le decalage (e_atk...) est borne pour que le porteur
 * principal reste dans 0-99 ; les autres porteurs suivent du meme decalage. Les modulateurs (le timbre) ne bougent
 * pas. Changer de son remet ces retouches a zero : on repart des valeurs du son */
enum { EV_ATK, EV_DEC, EV_REL, EV_SUS };
static int env_main_op(const uint8_t *pb) { /* le porteur principal : le plus fort ET le plus tenu (niveau de sortie +
                                            * maintien L3) : sur un orgue, pas le clic d'attaque, mais le son tenu */
  int car = synth_carriers(pb[134]), best = 0, bl = -1;
  for (int op = 0; op < 6; op++) {
    int sc = pb[op * 21 + 16] + pb[op * 21 + 6];
    if ((car >> op & 1) && sc > bl) bl = sc, best = op;
  }
  return best;
}
static int env_value(int which, int *preset) { /* la valeur affichee, et celle du son d'origine */
  static const int IDX[4] = {0, 1, 3, 6};
  uint8_t pb[155];
  sound_t raw = SND;
  raw.e_atk[son_elem] = raw.e_dec[son_elem] = raw.e_rel[son_elem] = raw.e_sus[son_elem] = 0;
  synth_patch_build(son_elem, &raw, pb);
  int op = env_main_op(pb), pre = pb[op * 21 + IDX[which]];
  synth_patch_build(son_elem, &SND, pb);
  int v = pb[op * 21 + IDX[which]];
  if (which != EV_SUS) pre = 99 - pre, v = 99 - v; /* une vitesse devient une duree */
  *preset = pre;
  return v;
}
static void v_env(int which, char *o, int n) {
  int pre, v = env_value(which, &pre);
  char d[8];
  cp_itoa(v, o);
  if (v != pre) cp_strcat(o, "  (son ", n), cp_itoa(pre, d), cp_strcat(o, d, n), cp_strcat(o, ")", n);
}
static void c_env(int which, int d) {
  int pre;
  env_value(which, &pre);
  sound_t *x = snd_edit();
  int8_t *f = which == EV_ATK ? &x->e_atk[son_elem] : which == EV_DEC ? &x->e_dec[son_elem]
            : which == EV_REL ? &x->e_rel[son_elem] : &x->e_sus[son_elem];
  /* duree = pre + decalage (le decalage ralentit) ; maintien = pre + decalage : dans les deux cas 0..99 */
  *f = (int8_t)clampi(*f + d, -pre, 99 - pre);
  edit_end();
}
static void v_eat(char *o, int n) { v_env(EV_ATK, o, n); }
static void c_eat(int d) { c_env(EV_ATK, d); }
static void v_ede(char *o, int n) { v_env(EV_DEC, o, n); }
static void c_ede(int d) { c_env(EV_DEC, d); }
static void v_esu(char *o, int n) { v_env(EV_SUS, o, n); }
static void c_esu(int d) { c_env(EV_SUS, d); }
static void v_ere(char *o, int n) { v_env(EV_REL, o, n); }
static void c_ere(int d) { c_env(EV_REL, d); }
static void a_env_reset(int d) { /* ENV : revenir a l'enveloppe du son */
  (void)d;
  sound_t *x = snd_edit();
  x->e_atk[son_elem] = x->e_dec[son_elem] = x->e_rel[son_elem] = x->e_sus[son_elem] = 0;
  edit_end();
  say("enveloppe du son retrouvee");
}
/* Feedback et Algorithme : "du son" (valeur du son entre parentheses), puis les valeurs */
static void v_edfb(char *o, int n) {
  uint8_t pb[155];
  char d[6];
  if (SND.e_fb[son_elem] < 8) {
    cp_itoa(SND.e_fb[son_elem], o);
    return;
  }
  synth_patch_build(son_elem, &SND, pb), cp_strcpy(o, "du son (", n), cp_itoa(pb[135] & 7, d), cp_strcat(o, d, n), cp_strcat(o, ")", n);
}
static void c_edfb(int d) {
  sound_t *x = snd_edit();
  int v = x->e_fb[son_elem] < 8 ? x->e_fb[son_elem] : -1;
  v = clampi(v + sgn(d), -1, 7);
  x->e_fb[son_elem] = (uint8_t)(v < 0 ? 255 : v);
  edit_end();
}
static void v_eal(char *o, int n) {
  uint8_t pb[155];
  char d[6];
  if (SND.e_alg[son_elem] < 32) {
    cp_itoa(SND.e_alg[son_elem] + 1, o);
    return;
  }
  synth_patch_build(son_elem, &SND, pb), cp_strcpy(o, "du son (", n), cp_itoa((pb[134] & 31) + 1, d), cp_strcat(o, d, n), cp_strcat(o, ")", n);
}
static void c_eal(int d) {
  sound_t *x = snd_edit();
  int v = x->e_alg[son_elem] < 32 ? x->e_alg[son_elem] : -1;
  v = clampi(v + sgn(d), -1, 31);
  x->e_alg[son_elem] = (uint8_t)(v < 0 ? 255 : v);
  edit_end();
}
static int edited(void) {
  int k = son_elem;
  return SND.e_bright[k] || SND.e_atk[k] || SND.e_dec[k] || SND.e_rel[k] || SND.e_sus[k] || SND.e_fb[k] < 8 || SND.e_alg[k] < 32;
}
static void a_reset_edit(int d) {
  (void)d;
  sound_t *x = snd_edit();
  int k = son_elem;
  x->e_bright[k] = x->e_atk[k] = x->e_dec[k] = x->e_rel[k] = x->e_sus[k] = 0, x->e_fb[k] = x->e_alg[k] = 255;
  edit_end();
  say("retouches annulees");
}
/* sauver : sur le son retouche en cours (U), sinon dans le 1er U libre ; un 2e cran (3 s) valide */
static uint32_t snd_confirm_until;
static void a_save_sound(int d) {
  (void)d;
  char b[32], u[6];
  int cur = SND.patch[son_elem], k = cur >= DX7_FACTORY ? cur - DX7_FACTORY : -1;
  if (k < 0)
    for (int i = 0; i < STORE_USER && k < 0; i++)
      if (!store_user(i)) k = i;
  if (k < 0) {
    say("plus de place (U1-U16 pleins)");
    return;
  }
  if (playing) {
    say("arreter la lecture d'abord");
    return;
  }
  patch_no(DX7_FACTORY + k, u, sizeof u);
  if ((int32_t)(millis() - snd_confirm_until) >= 0) { /* 1er cran : la question */
    cp_strcpy(b, store_user(k) ? "remplacer " : "sauver en ", sizeof b), cp_strcat(b, u, sizeof b);
    cp_strcat(b, " ? (encore)", sizeof b);
    snd_confirm_until = millis() + 3000;
    say(b);
    msg_until = snd_confirm_until;
    return;
  }
  snd_confirm_until = 0;
  uint8_t pb[155];
  synth_patch_build(son_elem, &SND, pb);
  store_user_put(k, pb);
  for (int i = 0; i < MP_N; i++) store_prefs()[i] = mp[i];
  if (store_commit() != 0) {
    say("erreur d'ecriture");
    return;
  }
  synth_bank_changed();
  sound_t *x = snd_edit(); /* l'element joue maintenant le son sauve, sans retouches */
  x->patch[son_elem] = (uint8_t)(DX7_FACTORY + k);
  x->e_bright[son_elem] = x->e_atk[son_elem] = x->e_dec[son_elem] = x->e_rel[son_elem] = x->e_sus[son_elem] = 0;
  x->e_fb[son_elem] = x->e_alg[son_elem] = 255;
  edit_end();
  cp_strcpy(b, "son sauve en ", sizeof b), cp_strcat(b, u, sizeof b);
  say(b);
}
static void v_save_snd(char *o, int n) { cp_strcpy(o, edited() ? "modifie >" : "tourner >", n); }
/* ---- jeu mono et glide (EDIT SON) */
static void v_mono(char *o, int n) { cp_strcpy(o, SND.mono >> son_elem & 1 ? "mono" : "poly", n); }
static void c_mono(int d) {
  sound_t *x = snd_edit();
  x->mono = (uint8_t)(d > 0 ? x->mono | 1 << son_elem : x->mono & ~(1 << son_elem));
  edit_end();
}
static void v_glide(char *o, int n) {
  int g = SND.glide[son_elem];
  if (!g) {
    cp_strcpy(o, "coupe", n);
    return;
  }
  fmt_ms(o, g * 10, n);
}
static void c_glide(int d) { ENV_SET(glide[son_elem], 2); }
static void v_gleg(char *o, int n) { cp_strcpy(o, SND.glide_leg >> son_elem & 1 ? "en legato" : "toujours", n); }
static void c_gleg(int d) {
  sound_t *x = snd_edit();
  x->glide_leg = (uint8_t)(d > 0 ? x->glide_leg | 1 << son_elem : x->glide_leg & ~(1 << son_elem));
  edit_end();
}

/* ENV : l'instrument, son son et son enveloppe */
/* v0.20 : les listes INSTRUMENTS, EDIT SON et EDIT FILTRE sont remplacees par ENV (P_AENV, P_FENV) et EDIT (P_EDIT2) */
/* EDIT, 2e appui : le filtre de l'instrument */
static const char *const FT_NAMES[4] = {"coupe", "passe-bas", "passe-haut", "passe-bande"};
static void v_ftype(char *o, int n) { cp_strcpy(o, FT_NAMES[SND.f_type[son_elem] & 3], n); }
static void c_ftype(int d) {
  sound_t *x = snd_edit();
  x->f_type[son_elem] = (uint8_t)clampi(x->f_type[son_elem] + sgn(d), 0, 3);
  edit_end();
}
static void v_fcut(char *o, int n) { v_off(SND.f_cut[son_elem], o, n); }
static void c_fcut(int d) {
  sound_t *x = snd_edit();
  x->f_cut[son_elem] = (int8_t)clampi(x->f_cut[son_elem] + 2 * d, -50, 50);
  edit_end();
}
static void v_fres(char *o, int n) { v_off(SND.f_res[son_elem], o, n); }
static void c_fres(int d) {
  sound_t *x = snd_edit();
  x->f_res[son_elem] = (int8_t)clampi(x->f_res[son_elem] + 2 * d, -50, 50);
  edit_end();
}
static void v_fenv(char *o, int n) { v_off(SND.f_env[son_elem], o, n); }
static void c_fenv(int d) {
  sound_t *x = snd_edit();
  x->f_env[son_elem] = (int8_t)clampi(x->f_env[son_elem] + 4 * d, -100, 100);
  edit_end();
}
static void v_fatt(char *o, int n) { fmt_ms(o, synth_time_ms(SND.f_att[son_elem]), n); }
static void c_fatt(int d) { ENV_SET(f_att[son_elem], 2); }
static void v_fdec(char *o, int n) { fmt_ms(o, synth_time_ms(SND.f_dec[son_elem]), n); }
static void c_fdec(int d) { ENV_SET(f_dec[son_elem], 2); }
static void v_fkt(char *o, int n) { cp_itoa(SND.f_kt[son_elem], o), cp_strcat(o, " %", n); }
static void c_fkt(int d) { ENV_SET(f_kt[son_elem], 10); }
/* v0.20 : ENV = l'enveloppe de l'instrument (retouches du son DX7), puis son enveloppe de filtre */
static const param_t P_AENV[] = {{"Attaque", v_eat, c_eat, 0},    {"Declin", v_ede, c_ede, 0},
                                 {"Maintien", v_esu, c_esu, 0},   {"Relache", v_ere, c_ere, 0},
                                 {"Revenir au son", v_action, a_env_reset, 1}, {0, 0, 0, 0}};
static const param_t P_FENV[] = {{"Quantite", v_fenv, c_fenv, 0}, {"Attaque", v_fatt, c_fatt, 0},
                                 {"Declin", v_fdec, c_fdec, 0},   {0, 0, 0, 0}};
/* v0.20 : EDIT = les reglages de l'instrument, avec le type de filtre et le suivi du clavier (cutoff, resonance :
 * KNOB1 / KNOB2) ; la polyphonie seulement pour les accords */
static const param_t P_EDIT2[] = {{"Volume", v_vol, c_vol, 0},         {"Octave", v_octave, c_octave, 0},
                                  {"Polyphonie", v_dxv, c_dxv, 0},     {"Filtre", v_ftype, c_ftype, 0},
                                  {"Suivi clavier", v_fkt, c_fkt, 0},  {"Brillance", v_ebr, c_ebr, 0},
                                  {"Feedback", v_edfb, c_edfb, 0},     {"Algorithme", v_eal, c_eal, 0},
                                  {"Jeu", v_mono, c_mono, 0},          {"Glide", v_glide, c_glide, 0},
                                  {"Glide quand", v_gleg, c_gleg, 0},  {"Annuler retouches", v_go, a_reset_edit, 1},
                                  {"Sauver le son", v_save_snd, a_save_sound, 1}, {0, 0, 0, 0}};
static const param_t P_EDITB2[] = {{"Volume", v_vol, c_vol, 0},        {"Octave", v_octave, c_octave, 0},
                                   {"Filtre", v_ftype, c_ftype, 0},    {"Suivi clavier", v_fkt, c_fkt, 0},
                                   {"Brillance", v_ebr, c_ebr, 0},     {"Feedback", v_edfb, c_edfb, 0},
                                   {"Algorithme", v_eal, c_eal, 0},    {"Jeu", v_mono, c_mono, 0},
                                   {"Glide", v_glide, c_glide, 0},     {"Glide quand", v_gleg, c_gleg, 0},
                                   {"Annuler retouches", v_go, a_reset_edit, 1},
                                   {"Sauver le son", v_save_snd, a_save_sound, 1}, {0, 0, 0, 0}};

/* ---- FX : les departs (table de mixage) ; EDIT : les reglages de l'effet */
static void v_send_k(char *o, int n) { v_pct(SND.send, o, n); }
#define SEND_FN(name, field, k)                                                                                 \
  static void v_##name(char *o, int n) { v_pct(SND.field[k], o, n); }                                           \
  static void c_##name(int d) {                                                                                 \
    sound_t *x = snd_edit();                                                                                    \
    x->field[k] = (uint8_t)clampi(x->field[k] + 5 * d, 0, 100);                                                 \
    edit_end();                                                                                                 \
  }
SEND_FN(se0, s_echo, 0)
SEND_FN(se1, s_echo, 1)
SEND_FN(se2, s_echo, 2)
SEND_FN(sr0, s_rev, 0)
SEND_FN(sr1, s_rev, 1)
SEND_FN(sr2, s_rev, 2)
#define MASK_FN(name, field, k)                                                                                 \
  static void v_##name(char *o, int n) { cp_strcpy(o, ONOFF[SND.field >> k & 1], n); }                         \
  static void c_##name(int d) {                                                                                 \
    sound_t *x = snd_edit();                                                                                    \
    x->field = (uint8_t)(d > 0 ? x->field | 1 << k : x->field & ~(1 << k));                                     \
    edit_end();                                                                                                 \
  }
MASK_FN(ch0, cho_on, 0)
MASK_FN(ch1, cho_on, 1)
MASK_FN(ch2, cho_on, 2)
MASK_FN(dr0, drv_on, 0)
MASK_FN(dr1, drv_on, 1)
MASK_FN(dr2, drv_on, 2)
static void v_epre(char *o, int n) { cp_strcpy(o, SND.echo_pre ? "avant filtre" : "apres filtre", n); }
static void c_epre(int d) {
  sound_t *x = snd_edit();
  x->echo_pre = (uint8_t)(d > 0);
  edit_end();
}
static void v_rpre(char *o, int n) { cp_strcpy(o, SND.rev_pre ? "avant filtre" : "apres filtre", n); }
static void c_rpre(int d) {
  sound_t *x = snd_edit();
  x->rev_pre = (uint8_t)(d > 0);
  edit_end();
}
static void v_erev(char *o, int n) { v_pct(SND.echo_rev, o, n); }
static void c_erev(int d) { ENV_SET(echo_rev, 5); }
static void v_rmix(char *o, int n) { v_pct(SND.rev_mix, o, n); }
static void c_rmix(int d) { ENV_SET(rev_mix, 5); }
static void v_rsize(char *o, int n) { cp_itoa(SND.rev_size, o), (void)n; }
static void c_rsize(int d) { ENV_SET(rev_size, 2); }
static void v_rtone(char *o, int n) { cp_itoa(SND.rev_tone, o), (void)n; }
static void c_rtone(int d) { ENV_SET(rev_tone, 4); }
/* v0.21 : une page par effet, ses reglages d'abord, puis ses departs */
static const param_t P_X_ECHO[] = {{"Temps", v_etime, c_etime, 0},       {"Retour", v_efb, c_efb, 0},
                                   {"Tonalite", v_etone, c_etone, 0},    {"Departs (KNOB4)", v_send_k, c_esend, 0},
                                   {"Accords", v_se0, c_se0, 0},         {"Arpege", v_se1, c_se1, 0},
                                   {"Basse", v_se2, c_se2, 0},           {"Prise", v_epre, c_epre, 0},
                                   {0, 0, 0, 0}};
static const param_t P_X_REV[] = {{"Niveau retour", v_rmix, c_rmix, 0},        {"Taille", v_rsize, c_rsize, 0},
                                  {"Tonalite", v_rtone, c_rtone, 0},    {"Departs (KNOB4)", v_send_k, c_esend, 0},
                                  {"Accords", v_sr0, c_sr0, 0},         {"Arpege", v_sr1, c_sr1, 0},
                                  {"Basse", v_sr2, c_sr2, 0},           {"Prise", v_rpre, c_rpre, 0},
                                  {"Echo -> reverbe", v_erev, c_erev, 0}, {0, 0, 0, 0}};
static const param_t P_X_CHO[] = {{"Quantite", v_cmix, c_cmix, 0}, {"Vitesse", v_crate, c_crate, 0}, {"Profondeur", v_cdep, c_cdep, 0},
                                  {"Accords", v_ch0, c_ch0, 0},    {"Arpege", v_ch1, c_ch1, 0},    {"Basse", v_ch2, c_ch2, 0},
                                  {0, 0, 0, 0}};
static const param_t P_X_DRV[] = {{"Quantite", v_damt, c_damt, 0}, {"Niveau de sortie", v_dlev, c_dlev, 0},
                                  {"Accords", v_dr0, c_dr0, 0},    {"Arpege", v_dr1, c_dr1, 0},
                                  {"Basse", v_dr2, c_dr2, 0},      {0, 0, 0, 0}};

/* v0.34 : MIX (1re page de FX) = la table de mixage : volume et octave de chaque instrument, ses departs vers
 * l'echo et la reverbe, et le volume general */
static uint8_t *mix_vol(song_t *s, int k) { return k == 0 ? &s->chord_volume : k == 1 ? &s->arp.volume : k == 2 ? &s->bass_volume : &s->volume; }
static int8_t *mix_oct(song_t *s, int k) { return k == 0 ? &s->oct_chord : k == 1 ? &s->oct_arp : &s->oct_bass; }
static void v_mixv(int k, char *o, int n) { (void)n, cp_itoa(*mix_vol((song_t *)cur_song(), k), o); }
static void c_mixv(int k, int d) {
  song_t *s = edit_begin(NOHIST);
  uint8_t *v = mix_vol(s, k);
  *v = (uint8_t)clampi(*v + 2 * d, 0, 100);
  edit_end();
}
static void v_mixo(int k, char *o, int n) {
  int x = *mix_oct((song_t *)cur_song(), k);
  char d[6];
  cp_strcpy(o, x > 0 ? "+" : "", n), cp_itoa(x, d), cp_strcat(o, d, n);
}
static void c_mixo(int k, int d) {
  song_t *s = edit_begin(NOHIST);
  int8_t *o = mix_oct(s, k);
  *o = (int8_t)clampi(*o + sgn(d), -2, 2);
  edit_end();
}
#define MIX_FN(k)                                                     \
  static void v_mv##k(char *o, int n) { v_mixv(k, o, n); }            \
  static void c_mv##k(int d) { c_mixv(k, d); }                        \
  static void v_mxo##k(char *o, int n) { v_mixo(k, o, n); }            \
  static void c_mxo##k(int d) { c_mixo(k, d); }
MIX_FN(0)
MIX_FN(1)
MIX_FN(2)
static void v_mv3(char *o, int n) { v_mixv(3, o, n); }
static void c_mv3(int d) { c_mixv(3, d); }
#define MIX_ROWS 4 /* reglages par instrument dans P_X_MIX */
static const param_t P_X_MIX[] = {{"Accords volume", v_mv0, c_mv0, 0}, {"Accords octave", v_mxo0, c_mxo0, 0},
                                  {"Accords > echo", v_se0, c_se0, 0}, {"Accords > reverbe", v_sr0, c_sr0, 0},
                                  {"Arpege volume", v_mv1, c_mv1, 0},  {"Arpege octave", v_mxo1, c_mxo1, 0},
                                  {"Arpege > echo", v_se1, c_se1, 0},  {"Arpege > reverbe", v_sr1, c_sr1, 0},
                                  {"Basse volume", v_mv2, c_mv2, 0},   {"Basse octave", v_mxo2, c_mxo2, 0},
                                  {"Basse > echo", v_se2, c_se2, 0},   {"Basse > reverbe", v_sr2, c_sr2, 0},
                                  {"Volume general", v_mv3, c_mv3, 0}, {0, 0, 0, 0}};

/* ---- LFO (1er appui), ENV. MODULATION (2e), DESTINATIONS (3e) */
static void v_lwave(char *o, int n) { cp_strcpy(o, LFO_WAVE_NAMES[SND.lfo_wave % NB_LFO_WAVES], n); }
static void c_lwave(int d) {
  sound_t *x = snd_edit();
  x->lfo_wave = (uint8_t)clampi(x->lfo_wave + sgn(d), 0, NB_LFO_WAVES - 1);
  edit_end();
}
static void v_lrate(char *o, int n) {
  char d[6];
  if (SND.lfo_sync % NB_LFO_SYNC) {
    cp_strcpy(o, "(synchro)", n);
    return;
  }
  int h = synth_lfo_hz100(SND.lfo_rate);
  cp_itoa(h / 100, o), cp_strcat(o, ".", n), cp_itoa(h / 10 % 10, d), cp_strcat(o, d, n), cp_strcat(o, " Hz", n);
}
static void c_lrate(int d) { ENV_SET(lfo_rate, 1); }
static void v_lsync(char *o, int n) { cp_strcpy(o, LFO_SYNC_NAMES[SND.lfo_sync % NB_LFO_SYNC], n); }
static void c_lsync(int d) {
  sound_t *x = snd_edit();
  x->lfo_sync = (uint8_t)clampi(x->lfo_sync + sgn(d), 0, NB_LFO_SYNC - 1);
  edit_end();
}
static void v_kmod(char *o, int n) { v_pct(SND.mod, o, n); }
static void c_kmod(int d) { ENV_SET(mod, 2); }
static const char *const K3_NAMES[4] = {"env. filtre", "prof. LFO", "LFO>cutoff", "LFO>hauteur"};
static void v_k3(char *o, int n) { cp_strcpy(o, K3_NAMES[SND.k3_dest & 3], n); }
static void c_k3(int d) {
  sound_t *x = snd_edit();
  x->k3_dest = (uint8_t)clampi(x->k3_dest + sgn(d), 0, 3);
  edit_end();
}
static const param_t P_LFO[] = {{"Forme", v_lwave, c_lwave, 0},           {"Vitesse", v_lrate, c_lrate, 0},
                                {"Synchro tempo", v_lsync, c_lsync, 0},   {"Profondeur (KNOB3)", v_kmod, c_kmod, 0},
                                {"KNOB3 EDIT", v_k3, c_k3, 0},       {0, 0, 0, 0}};
static void v_meatt(char *o, int n) { fmt_ms(o, synth_time_ms(SND.me_att), n); }
static void c_meatt(int d) { ENV_SET(me_att, 2); }
static void v_medec(char *o, int n) { fmt_ms(o, synth_time_ms(SND.me_dec), n); }
static void c_medec(int d) { ENV_SET(me_dec, 2); }
static void v_mesus(char *o, int n) { v_pct(SND.me_sus, o, n); }
static void c_mesus(int d) { ENV_SET(me_sus, 5); }
static void v_merel(char *o, int n) { fmt_ms(o, synth_time_ms(SND.me_rel), n); }
static void c_merel(int d) { ENV_SET(me_rel, 2); }
static const param_t P_MENV[] = {{"Attaque", v_meatt, c_meatt, 0}, {"Declin", v_medec, c_medec, 0},
                                 {"Maintien", v_mesus, c_mesus, 0}, {"Relache", v_merel, c_merel, 0},
                                 {0, 0, 0, 0}};
static void v_lpitch(char *o, int n) { cp_itoa(SND.lfo_pitch, o), (void)n; }
static void c_lpitch(int d) { ENV_SET(lfo_pitch, 1); }
#define OFF_FN(name, field, step)                                                                             \
  static void v_##name(char *o, int n) { v_off(SND.field, o, n); }                                            \
  static void c_##name(int d) {                                                                               \
    sound_t *x = snd_edit();                                                                                  \
    x->field = (int8_t)clampi(x->field + (step) * d, -100, 100);                                              \
    edit_end();                                                                                               \
  }
OFF_FN(lcut, lfo_cut, 4)
OFF_FN(epitch, env_pitch, 2)
OFF_FN(ecut, env_cut, 4)
static void v_wheel(char *o, int n) { cp_strcpy(o, ONOFF[SND.dx_wheel != 0], n); }
static void c_wheel(int d) {
  sound_t *x = snd_edit();
  x->dx_wheel = (uint8_t)(d > 0);
  edit_end();
}
MASK_FN(mo0, mod_on, 0)
MASK_FN(mo1, mod_on, 1)
MASK_FN(mo2, mod_on, 2)
static const param_t P_MDEST[] = {{"LFO -> hauteur", v_lpitch, c_lpitch, 0}, {"LFO -> cutoff", v_lcut, c_lcut, 0},
                                  {"Env -> hauteur", v_epitch, c_epitch, 0}, {"Env -> cutoff", v_ecut, c_ecut, 0},
                                  {"Molette DX7 (KNOB3)", v_wheel, c_wheel, 0}, {"Accords", v_mo0, c_mo0, 0},
                                  {"Arpege", v_mo1, c_mo1, 0},               {"Basse", v_mo2, c_mo2, 0},
                                  {0, 0, 0, 0}};

static const param_t *params_of(int p) {
  static const param_t *const PARAMS[NB_PAGES] = {P_EMPTY, P_CHORD, P_SEQ,  P_ARP,  0, P_HOME, 0, P_EMPTY,
                                                  P_SAVE,  P_MIDI,  0,      P_EMPTY, 0,     P_LFO,
                                                  P_MENV,  P_MDEST, P_EMPTY};
  static const param_t *const X[FX_PAGES] = {P_X_MIX, P_X_ECHO, P_X_REV, P_X_CHO, P_X_DRV};
  if (p == PAGE_SON) return env_sub < 3 ? P_AENV : P_FENV;
  if (p == PAGE_ENV) return son_elem ? P_EDITB2 : P_EDIT2;
  if (p == PAGE_FX || p == PAGE_FXED) return X[fx_sel % FX_PAGES];
  return PARAMS[p];
}
static int param_count(int p) {
  int n = 0;
  while (params_of(p)[n].label) n++;
  return n;
}

/* liste des parametres : fenetre de `lines` lignes autour du parametre choisi */
static void draw_params(int y, int lines) {
  const param_t *ps = params_of(page);
  int n = param_count(page), sel = pidx[page], first = sel - lines / 2;
  first = clampi(first, 0, n > lines ? n - lines : 0);
  rect(0, y, SCREEN_W, lines * 16 + 2, C_FOND);
  for (int k = 0; k < lines && first + k < n; k++) {
    const param_t *p = &ps[first + k];
    int yy = y + k * 16, on = first + k == sel;
    char v[32];
    p->value(v, sizeof v);
    int act = !(page == PAGE_SEQ && !FOCUS_SET(PAGE_SEQ)); /* v0.19 : SEQ sur les pas, la liste est en veille */
    if (on && act) rect(0, yy, SCREEN_W, 16, RGB(30, 36, 60));
    text(4, yy, on && act ? ">" : " ", C_AMBRE, FONT_SMALL);
    text(16, yy, p->label, on && act ? C_AMBRE : C_GRIS, FONT_SMALL);
    int x = SCREEN_W - 6 - text_width(v, FONT_SMALL);
    text(x, yy, v, p->action ? C_GRIS : C_TEXTE, FONT_SMALL);
  }
  if (first > 0) rect(SCREEN_W - 3, y, 2, 6, C_GRIS);                         /* il y a des lignes au-dessus */
  if (first + lines < n) rect(SCREEN_W - 3, y + lines * 16 - 6, 2, 6, C_GRIS); /* ... et en dessous */
}

/* ======================================================================== pages */
static void draw_step(int i, int head) {
  const song_t *s = cur_song();
  uint8_t lv[EU_MAX_STEPS];
  int n = s->euclid.steps, w = 232 / n, x = 4 + i * w;
  eu_levels(&s->euclid, lv);
  rect(x, 26, w, 70, C_FOND);
  rect(x, 28, w - 2, 60, C_VIDE);
  int h = lv[i] * 20;
  if (h) rect(x, 88 - h, w - 2, h, lv[i] == 1 ? C_GRIS : lv[i] == 3 ? C_TEXTE : C_TONIQUE);
  if (s->euclid.edits[i] >= 0) rect(x + (w - 2) / 2 - 1, 90, 3, 3, C_TEXTE);
  if (head) rect(x, 93, w - 2, 3, C_VERT);
  if (i == step_cursor) frame(x, 28, w - 2, 60, FOCUS_SET(PAGE_SEQ) ? C_GRIS : C_AMBRE); /* v0.19 : ambre = partie active */
}

static void draw_motif(void) {
  const char *m = MOTIFS[cur_song()->arp.motif][1];
  int n = cp_strlen(m), w = 224 / n;
  rect(0, 24, SCREEN_W, 40, C_FOND);
  for (int i = 0; i < n; i++) {
    uint16_t c = m[i] == 'x' ? C_SOUSDOM : m[i] == '-' ? dim(C_SOUSDOM) : C_VIDE;
    rect(8 + i * w, 30, w - 2, 24, cur_song()->arp.on ? c : dim(c));
  }
}

/* SON : les trois elements, et les 4 knobs */
/* ACCUEIL : l'accord en grand (celui qui joue, sinon celui du curseur), le suivant, et le morceau en bande */
static void draw_focus(int head) {
  const song_t *s = cur_song();
  int i = head >= 0 ? head : cursor, n = s->nslots;
  const chord_t *c = &s->slots[i].chord;
  char b[40], r[4];
  rect(0, 21, SCREEN_W, SCREEN_H - 41, C_FOND);
  if (c->n) { /* la fondamentale en grand, le reste en petit (la grande police n'a que des capitales) */
    ch_name(c, b, sizeof b);
    int k = (b[1] == '#' || b[1] == 'b') ? 2 : 1;
    r[0] = b[0], r[1] = k > 1 ? b[1] : 0, r[2] = 0;
    int w1 = text_width(r, FONT_BIG), w2 = text_width(b + k, FONT_SMALL), x = (SCREEN_W - w1 - w2 - 2) / 2;
    x = text(x, 36, r, C_TEXTE, FONT_BIG) + 2;
    text(x, 46, b + k, C_TEXTE, FONT_SMALL);
    dg_label(key_tonic(), key_minor(), c, b, sizeof b);
    text_center(SCREEN_W / 2, 74, b, C_AMBRE);
    ch_notes_text(c, b, sizeof b);
    text_center(SCREEN_W / 2, 94, b, C_GRIS);
  } else {
    text_center(SCREEN_W / 2, 52, "case vide", C_GRIS);
  }
  /* la case suivante */
  const chord_t *nx = &s->slots[(i + 1) % n].chord;
  cp_strcpy(b, "puis  ", sizeof b);
  if (nx->n) ch_name(nx, b + 6, sizeof b - 6);
  else cp_strcat(b, "-", sizeof b);
  text_center(SCREEN_W / 2, 120, b, C_GRIS);
  /* la bande : une case par bloc, fenetre autour de la case montree */
  int w = 232 / n;
  w = w < 9 ? 9 : w > 29 ? 29 : w;
  int vis = 232 / w, first = clampi(i - vis / 2, 0, n > vis ? n - vis : 0);
  int x0 = (SCREEN_W - (n < vis ? n : vis) * w) / 2;
  for (int k = first; k < n && k < first + vis; k++) {
    int x = x0 + (k - first) * w;
    const chord_t *ck = &s->slots[k].chord;
    rect(x, 152, w - 2, 22, ck->n ? function_color(ck) : C_VIDE);
    if (k == cursor) frame(x - 1, 151, w, 24, C_AMBRE);
    else if (in_sel(k) && sel_hi() > sel_lo()) frame(x - 1, 151, w, 24, C_TEXTE);
    if (k == head) rect(x, 177, w - 2, 3, C_VERT);
  }
  /* memoire en cours */
  if (mem_cur >= 0) {
    mem_name(mem_cur, b, sizeof b);
    text_center(SCREEN_W / 2, 192, b, C_GRIS);
  }
}

/* SAUVEGARDE : les 8 memoires */
static void draw_mems(void) {
  char b[40], d[8];
  rect(0, 21, SCREEN_W, 160, C_FOND);
  for (int k = 0; k < STORE_SLOTS; k++) {
    int y = 25 + k * 17, ns, tempo;
    if (k == mem_sel) rect(0, y - 1, SCREEN_W, 17, C_VIDE);
    mem_name(k, b, sizeof b);
    text(8, y, b, k == mem_sel ? C_AMBRE : C_TEXTE, FONT_SMALL);
    if (store_peek(k, &ns, &tempo) == 0) {
      cp_itoa(ns, b), cp_strcat(b, " cases  ", sizeof b), cp_itoa(tempo, d), cp_strcat(b, d, sizeof b);
      cp_strcat(b, " bpm", sizeof b);
      text(44, y, b, k == mem_sel ? C_TEXTE : C_GRIS, FONT_SMALL);
    } else {
      text(44, y, "vide", C_FILET, FONT_SMALL);
    }
    if (k == mem_cur) text(SCREEN_W - 16, y, "*", C_VERT, FONT_SMALL);
  }
  cp_strcpy(b, "libre ", sizeof b), cp_itoa(store_free() / 100 / 10, d), cp_strcat(b, d, sizeof b);
  cp_strcat(b, ".", sizeof b), cp_itoa(store_free() / 100 % 10, d), cp_strcat(b, d, sizeof b);
  cp_strcat(b, " Ko", sizeof b);
  text(SCREEN_W - 8 - text_width(b, FONT_SMALL), 162, b, C_GRIS, FONT_SMALL);
}

/* MIDI : etat de l'horloge sous les reglages */
static void hm_midi_state(void);
static void draw_midi_state(void) {
  char b[40], d[8];
  if (page == PAGE_MIDI) { /* v0.23 : la nouvelle charte */
    hm_midi_state();
    return;
  }
  rect(0, 172, SCREEN_W, 46, C_FOND);
  uint32_t bpm = clock_bpm();
  if (!mp[MP_CLOCK]) cp_strcpy(b, mp[MP_SEND] ? "horloge envoyee" : "horloge interne", sizeof b);
  else if (bpm < 100) cp_strcpy(b, "pas d'horloge recue", sizeof b);
  else {
    cp_strcpy(b, "recue : ", sizeof b), cp_itoa((int)(bpm / 100), d), cp_strcat(b, d, sizeof b);
    cp_strcat(b, ".", sizeof b), cp_itoa((int)(bpm / 10 % 10), d), cp_strcat(b, d, sizeof b), cp_strcat(b, " bpm", sizeof b);
  }
  text_center(SCREEN_W / 2, 176, b, mp[MP_CLOCK] && bpm >= 100 ? C_VERT : C_GRIS);
  if (prefs_dirty) text_center(SCREEN_W / 2, 196, "garde en quittant la page", C_FILET);
}

/* REGLAGES : la charge du son (temps de calcul / temps disponible) ; la pointe repart de zero a chaque affichage */
static void hm_load(void);
static void draw_load(void) {
  char b[40], d[8];
  if (page == PAGE_HOME) { /* v0.23 : la nouvelle charte */
    hm_load();
    return;
  }
  uint32_t a = load_avg, m = load_max;
  load_max = 0;
  rect(0, 203, SCREEN_W, 16, C_FOND);
  cp_strcpy(b, "charge son ", sizeof b), cp_itoa((int)(a / 10), d), cp_strcat(b, d, sizeof b);
  cp_strcat(b, " %  pointe ", sizeof b), cp_itoa((int)(m / 10), d), cp_strcat(b, d, sizeof b), cp_strcat(b, " %", sizeof b);
  text(6, 204, b, m > 850 ? C_DOMIN : m > 650 ? C_AMBRE : C_VERT, FONT_SMALL);
  rect(0, 150, SCREEN_W, 16, C_FOND); /* v0.18 : temps de dessin d'une page HARMONIE / CHORDGPT (le dernier, le pire) */
  cp_strcpy(b, "dessin ", sizeof b), cp_itoa((int)(draw_us / 1000), d), cp_strcat(b, d, sizeof b);
  cp_strcat(b, " ms  pire ", sizeof b), cp_itoa((int)(draw_us_max / 1000), d), cp_strcat(b, d, sizeof b), cp_strcat(b, " ms", sizeof b);
  text(6, 150, b, C_GRIS, FONT_SMALL);
}

static void draw_son(void) {
  static const char *const E[3] = {"ACCORDS", "ARPEGE", "BASSE"};
  char pn[12];
  rect(0, 21, SCREEN_W, 82, C_FOND);
  for (int k = 0; k < 3; k++) {
    int x = 4 + k * 78, on = k == son_elem;
    uint16_t c = k == 0 ? C_TONIQUE : k == 1 ? C_SOUSDOM : C_DOMIN;
    rect(x, 28, 74, 50, on ? dim(c) : C_VIDE);
    rect(x, 28, 74, 3, c);
    text_center(x + 37, 36, E[k], on ? C_TEXTE : C_GRIS);
    const sound_t *sx = &cur_song()->sound;
    synth_patch_name(sx->patch[k], pn), pn[9] = 0; /* 9 lettres tiennent dans l'onglet */
    text_center(x + 37, 54, pn, C_GRIS);
    if (on) frame(x, 28, 74, 50, C_AMBRE), frame(x + 1, 29, 72, 48, C_AMBRE);
  }
  char b[40], d[8];
  const sound_t *x = &cur_song()->sound;
  static const char *const K[4] = {"CUT ", " RES ", " MOD ", " SND "};
  const uint8_t V[4] = {x->cutoff, x->reso, x->mod, x->send};
  b[0] = 0;
  for (int k = 0; k < 4; k++) cp_strcat(b, K[k], 40), cp_itoa(V[k], d), cp_strcat(b, d, 40);
  text_center(SCREEN_W / 2, 84, b, C_GRIS);
}

/* LFO / ENV. MODULATION / DESTINATIONS : les trois pages en onglets */
static void draw_mod_head(void) {
  static const char *const E[3] = {"LFO", "ENV MOD", "DEST."};
  rect(0, 21, SCREEN_W, 34, C_FOND);
  for (int k = 0; k < 3; k++) {
    int xx = 4 + k * 78, on = (page - PAGE_LFO) == k;
    rect(xx, 25, 74, 20, on ? C_VIDE : C_FOND);
    text_center(xx + 37, 27, E[k], on ? C_TEXTE : C_GRIS);
    if (on) frame(xx, 25, 74, 20, C_AMBRE);
  }
}

/* ENVELOPPE : les trois elements en onglets, et la forme de l'enveloppe */
/* FX : les trois effets en onglets, avec leur quantite */
static void draw_fx(void) {
  static const char *const E[4] = {"ECHO", "REVERB", "CHORUS", "SATUR"};
  const sound_t *x = &cur_song()->sound;
  int amt[4] = {x->send, x->rev_mix, x->cho_mix, x->drv_amt};
  rect(0, 21, SCREEN_W, 34, C_FOND);
  for (int k = 0; k < 4; k++) {
    int xx = 2 + k * 59, on = k == fx_sel;
    rect(xx, 25, 56, 20, on ? C_VIDE : C_FOND);
    text_center(xx + 28, 27, E[k], on ? C_TEXTE : amt[k] ? C_GRIS : C_FILET);
    rect(xx, 47, 56, 4, C_VIDE);
    if (amt[k]) rect(xx, 47, 56 * amt[k] / 100 < 2 ? 2 : 56 * amt[k] / 100, 4, on ? C_AMBRE : C_GRIS);
    if (on) frame(xx, 25, 56, 20, C_AMBRE);
  }
}

static void draw_env(void) {
  static const char *const E[3] = {"ACCORDS", "ARPEGE", "BASSE"};
  rect(0, 21, SCREEN_W, 82, C_FOND);
  for (int k = 0; k < 3; k++) {
    int x = 4 + k * 78, on = k == son_elem;
    uint16_t c = k == 0 ? C_TONIQUE : k == 1 ? C_SOUSDOM : C_DOMIN;
    rect(x, 25, 74, 20, on ? dim(c) : C_VIDE);
    rect(x, 25, 3, 20, c);
    text_center(x + 38, 27, E[k], on ? C_TEXTE : C_GRIS);
    if (on) frame(x, 25, 74, 20, C_AMBRE);
  }
  const sound_t *x = &cur_song()->sound;
  uint16_t c = son_elem == 0 ? C_TONIQUE : son_elem == 1 ? C_SOUSDOM : C_DOMIN;
  int y0 = 98, top = 54, h = y0 - top;
  int xa = 12 + 6 + x->attack[son_elem] * 44 / 100, xd = xa + 6 + x->decay[son_elem] * 44 / 100;
  int xs = xd + 40, xr = xs + 6 + x->release[son_elem] * 44 / 100;
  int ys = y0 - h * x->sustain[son_elem] / 100;
  line(4, y0 + 1, SCREEN_W - 4, y0 + 1, C_VIDE);
  for (int t = 0; t < 2; t++) {
    line(12, y0 - t, xa, top - t, c), line(xa, top - t, xd, ys - t, c);
    line(xd, ys - t, xs, ys - t, c), line(xs, ys - t, xr, y0 - t, c);
  }
  pixel(xa, top, C_AMBRE), pixel(xd, ys, C_AMBRE), pixel(xs, ys, C_AMBRE);
}

/* ======================================================================== v0.18 : HARMONIE et CHORDGPT a la nouvelle charte
 * (couche graphique de ChoralRoot, src/hm/hm_gfx.h). Haut : la page, le tempo. Milieu : l'accord du curseur en grand.
 * HARMONIE : la grille (4 lignes de 4 mesures, blocs aussi larges que l'accord dure, couleur = fonction, vive si
 * selectionne, cadre ambre = curseur, trait vert = lecture). CHORDGPT : un bandeau de 7 cases autour du curseur et
 * la liste des reglages en roue. Bas : le message, ou les touches. */
static uint16_t hm_mix(uint16_t a, uint16_t b, int pct) { return ux_mix(a, b, pct); } /* a vers b de pct % */
static const char *const INST_NAMES[3] = {"ACCORDS", "ARPEGE", "BASSE"};
static const uint16_t INST_COL[3] = {RGB(100, 160, 255), RGB(90, 215, 150), RGB(245, 140, 70)}; /* v0.20 */

static void hm_header(void) {
  char b[16], t[8];
  const song_t *s = cur_song();
  hm_rect(0, 0, SCREEN_W, 27, C_FOND);
  if (rec_armed)
    hm_disc(11, 13, 5, C_DOMIN);
  else if (playing)
    hm_tri(6, 7, 6, 19, 17, 13, C_VERT);
  else
    hm_rect(7, 8, 10, 10, C_GRIS);
  char ti[24];
  int tpx = 16;
  uint16_t tc = page == PAGE_CHORD ? C_EMPRUNT : C_AMBRE;
  cp_strcpy(ti, PAGE_NAMES[page], sizeof ti);
  if (page == PAGE_FX) { /* v0.21 : FX ECHO, FX REVERBE... */
    static const char *const E[FX_PAGES] = {"MIX", "FX ECHO", "FX REVERBE", "FX CHORUS", "FX SATURATION"};
    cp_strcpy(ti, E[fx_sel % FX_PAGES], sizeof ti);
  }
  if (page == PAGE_SON || page == PAGE_ENV) { /* v0.20 : ENV ACCORDS, ENV FILTRE BASSE, EDIT ARPEGE... */
    cp_strcpy(ti, page == PAGE_ENV ? "EDIT " : env_sub >= 3 ? "ENV FILTRE " : "ENV ", sizeof ti);
    cp_strcat(ti, INST_NAMES[son_elem], sizeof ti);
    tc = INST_COL[son_elem];
  }
  if (page == PAGE_PUNCH) tc = C_PUNCH;
  while (tpx > 11 && hm_width(ti, tpx) > 168) tpx--;
  int x = hm_text(23, 20, ti, tpx, tc, HM_L);
  if (loop_on && playing) hm_text(x + 8, 20, "SEL", 12, C_VERT, HM_L);
  if (kb_oct) { /* l'octave du clavier, quand elle n'est pas a 0 */
    cp_strcpy(b, kb_oct > 0 ? "+" : "-", sizeof b);
    cp_itoa(kb_oct > 0 ? kb_oct : -kb_oct, t), cp_strcat(b, t, sizeof b);
    hm_round(x + (loop_on && playing ? 40 : 8), 7, 24, 14, 4, C_SURF, C_FOND);
    hm_text(x + (loop_on && playing ? 52 : 20), 18, b, 11, C_TEXTE, HM_C);
  }
  if (mp[MP_CLOCK]) {
    uint32_t bpm = clock_bpm();
    if (bpm >= 100) cp_itoa((int)((bpm + 50) / 100), b);
    else cp_strcpy(b, "ext", sizeof b);
  } else {
    cp_itoa(s->tempo, b);
  }
  if (playing) {
    uint32_t beat = (now_tick % (uint32_t)engine_grid_ticks(&en)) / PPQN;
    cp_strcat(b, "  ", 16);
    cp_itoa((int)(beat / s->beats_per_bar) + 1, t), cp_strcat(b, t, 16), cp_strcat(b, ".", 16);
    cp_itoa((int)(beat % s->beats_per_bar) + 1, t), cp_strcat(b, t, 16);
  }
  hm_text(208, 20, b, 16, playing ? C_VERT : C_TEXTE, HM_R);
  { /* v0.24 : la batterie, 3 traits ; vert plein = sur USB (en charge), rouge = presque vide */
    int lv = battery_level();
    uint16_t c = lv == 4 ? C_VERT : lv == 0 ? C_DOMIN : C_TEXTE;
    hm_round(214, 8, 20, 11, 3, c, C_FOND);
    hm_round(216, 10, 16, 7, 2, C_FOND, c);
    hm_rect(234, 11, 2, 5, c);
    for (int i = 0; i < 3; i++)
      if (lv == 4 || i < lv || (lv == 0 && i == 0)) hm_rect(217 + i * 5, 11, 4, 5, c);
  }
  hm_rect(0, 26, SCREEN_W, 1, C_FILET);
  hm_touch(0, 27);
}

/* l'accord du curseur en grand (baseline y, taille px), et une ligne d'info sous lui (baseline yi) */
static void hm_focus(int y0, int y1, int y, int px, int yi) {
  const song_t *s = cur_song();
  const chord_t *c = &s->slots[cursor].chord;
  char b[40], r[40], d[8];
  hm_rect(0, y0, SCREEN_W, y1 - y0, C_FOND);
  if (c->n) {
    ch_name(c, b, sizeof b);
    hm_chord_fit(120, y, b, px, 228, C_TEXTE, HM_C);
  } else {
    hm_text(120, y - px / 4, "case vide", px / 2, C_GRIS, HM_C);
  }
  int beats = song_start_of(s, sel_hi() + 1) - song_start_of(s, sel_lo());
  if (sel_hi() > sel_lo()) {
    cp_itoa(sel_hi() - sel_lo() + 1, r), cp_strcat(r, " cases  -  ", sizeof r);
  } else if (c->n) {
    dg_label(key_tonic(), key_minor(), c, r, sizeof r), cp_strcat(r, "  -  ", sizeof r);
  } else {
    r[0] = 0;
  }
  cp_itoa(beats, d), cp_strcat(r, d, sizeof r), cp_strcat(r, beats > 1 ? " temps" : " temps", sizeof r);
  hm_text(120, yi, r, 12, C_GRIS, HM_C);
  hm_touch(y0, y1);
}

/* un bloc : fond, nom ; cur = cadre ambre ; head = trait vert dessous (dans l'espace entre les lignes) */
static void hm_block(int x, int y, int w, int h, int i, int named, int head) {
  const slot_t *sl = &cur_song()->slots[i];
  const chord_t *c = &sl->chord;
  int sel = in_sel(i), cur = i == cursor;
  uint16_t f = function_color(c), fill = !c->n ? C_VIDE : sel ? f : hm_mix(C_FOND, f, 38);
  uint16_t cc = page == PAGE_CHORD && FOCUS_SET(PAGE_CHORD) ? C_GRIS : C_AMBRE; /* v0.19 : ambre = partie active */
  if (cur) {
    hm_round(x, y, w, h, 6, cc, C_FOND);
    hm_round(x + 2, y + 2, w - 4, h - 4, 4, fill, cc);
  } else {
    hm_round(x, y, w, h, 5, fill, C_FOND);
  }
  if (c->n && !named && w > 8) {
    char name[16];
    ch_name(c, name, sizeof name);
    hm_chord_fit(x + w / 2, y + h / 2 + 5, name, 13, w - 6, sel ? C_FOND : C_TEXTE, HM_C);
    int dd = sl->var < 0 ? (sl->dens + 1) / 2 : 0; /* densite : des points en bas a droite ; Variation : un carre */
    for (int k = 0; k < dd && k < 6; k++) hm_rect(x + w - 6 - k * 4, y + h - 5, 2, 2, sl->dens % 2 ? C_TEXTE : C_AMBRE);
    if (sl->var > 0) hm_rect(x + w - 7, y + 3, 3, 3, C_EMPRUNT);
  }
  if (head) hm_rect(x + 2, y + h + 2, w - 4, 3, C_VERT);
}

#define HG_X 4
#define HG_W 232
#define HG_Y 99
#define HG_ROW 25
#define HG_H 19
static void hm_slot(int i, int head) {
  const song_t *s = cur_song();
  if (i < 0 || i >= s->nslots) return;
  int row_beats = 4 * s->beats_per_bar, first = grid_page(s) * 4;
  int a = song_start_of(s, i), b = a + s->slots[i].beats, named = 0;
  while (a < b) {
    int row = a / row_beats, end = (row + 1) * row_beats < b ? (row + 1) * row_beats : b, r = row - first;
    if (r >= 0 && r < 4) {
      int x0 = HG_X + (a % row_beats) * HG_W / row_beats, x1 = HG_X + ((end - 1) % row_beats + 1) * HG_W / row_beats;
      int y = HG_Y + r * HG_ROW;
      hm_rect(x0, y, x1 - x0, HG_ROW, C_FOND);
      hm_block(x0, y, x1 - x0 - 2, HG_H, i, named, head);
      named = 1;
      hm_touch(y, y + HG_ROW);
    }
    a = end;
  }
}
static void hm_grid(void) {
  const song_t *s = cur_song();
  hm_rect(0, HG_Y - 2, SCREEN_W, 4 * HG_ROW + 2, C_FOND);
  int head = playing ? engine_slot_at(&en, now_tick) : -1;
  for (int i = 0; i < s->nslots; i++) hm_slot(i, i == head);
  hm_touch(HG_Y - 2, HG_Y + 4 * HG_ROW);
}

/* CHORDGPT : 7 cases autour du curseur */
#define HS_Y 86
static void hm_strip(int head) {
  const song_t *s = cur_song();
  hm_rect(0, HS_Y - 2, SCREEN_W, 32, C_FOND);
  for (int k = 0; k < 7; k++) {
    int i = cursor - 3 + k;
    if (i < 0 || i >= s->nslots) continue;
    hm_block(8 + k * 32, HS_Y, 30, 24, i, 0, i == head);
  }
  hm_touch(HS_Y - 2, HS_Y + 30);
}

/* la liste des reglages en roue : le choisi en grand au milieu, deux voisins de chaque cote */
static void hm_wheel(int y0) {
  const param_t *ps = params_of(page);
  int n = param_count(page), sel = pidx[page];
  char v[32];
  hm_rect(0, y0, SCREEN_W, 106, C_FOND);
  static const int DY[5] = {2, 20, 0, 66, 84};
  for (int k = -2; k <= 2; k++) {
    int i = sel + k;
    if (i < 0 || i >= n) continue;
    const param_t *p = &ps[i];
    p->value(v, sizeof v);
    if (k == 0) { /* v0.19 : la roue active (CHORDGPT sur ses reglages) : fond, ambre ; sinon en veille, gris */
      int y = y0 + 38, act = page == PAGE_CHORD || page == PAGE_SEQ ? FOCUS_SET(page) : 1;
      hm_round(4, y, 232, 26, 7, act ? C_SURF : C_VIDE, C_FOND);
      int xl = hm_text(12, y + 18, p->label, 15, act ? C_TEXTE : C_GRIS, HM_L), px = 15;
      while (px > 9 && 228 - hm_width(v, px) < xl + 8) px--;
      hm_text(228, y + 18, v, px, p->action || !act ? C_GRIS : C_AMBRE, HM_R);
    } else {
      int y = y0 + DY[k + 2];
      uint16_t c = k == -1 || k == 1 ? C_GRIS : hm_mix(C_FOND, C_GRIS, 55);
      hm_small(14, y, p->label, c, C_FOND, HM_L);
      hm_small(226, y, v, c, C_FOND, HM_R);
    }
  }
  hm_touch(y0, y0 + 106);
}

/* le bas : le message en cours, sinon les touches (1 ou 2 lignes) */
static void hm_footer(int y0, const char *l1, const char *l2) {
  int m = msg[0] && (int32_t)(millis() - msg_until) < 0;
  hm_rect(0, y0, SCREEN_W, SCREEN_H - y0, C_FOND);
  hm_rect(0, y0, SCREEN_W, 1, C_FILET);
  if (m)
    hm_text(120, y0 + (SCREEN_H - y0) / 2 + 6, msg, 14, C_AMBRE, HM_C);
  else if (l2)
    hm_small(120, y0 + 4, l1, C_GRIS, C_FOND, HM_C), hm_small(120, y0 + 21, l2, C_GRIS, C_FOND, HM_C);
  else
    hm_small(120, y0 + (SCREEN_H - y0) / 2 - 7, l1, C_GRIS, C_FOND, HM_C);
  hm_touch(y0, SCREEN_H);
}
static void hm_draw_footer(void) {
  if (page == PAGE_HARMO) {
    if (rec_armed)
      hm_footer(201, "REC : jouez les accords au clavier", 0);
    else
      hm_footer(201, "SEL+PRESETS deplacer   SEL+ALGO duree", "SEL+OCT- / + couper, coller   ALGO clavier");
  } else if (page == PAGE_SON) {
    hm_footer(222, "SELECT choisir  ALGO regler  ENV : suivant", 0);
  } else if (page == PAGE_ENV) {
    hm_footer(222, "SELECT choisir  ALGO regler  EDIT : suivant", 0);
  } else if (page == PAGE_FX) {
    hm_footer(222, "SELECT choisir  ALGO regler  FX : suivant", 0);
  } else if (page == PAGE_PUNCH) { /* v0.26 : la charge du son (moyenne, pointe), rafraichie chaque seconde */
    char b[48], d[8];
    uint32_t a = load_avg / 10, m = load_max / 10;
    load_max = 0;
    (void)m;
    cp_strcpy(b, "SELECT effet  ALGO valeur  charge ", sizeof b), cp_itoa((int)a, d), cp_strcat(b, d, sizeof b);
    cp_strcat(b, " %", sizeof b);
    hm_footer(222, b, 0);
  } else if (page == PAGE_HOME) {
    hm_footer(222, "SEL+SAVE : tout remettre a zero", 0);
  } else if (page == PAGE_SAVE) {
    hm_footer(222, "SELECT memoire  ALGO option  SEL : ok  SAVE", 0);
  } else if (page == PAGE_MIDI) {
    hm_footer(222, "SELECT choisir  ALGO regler  HOME : suite", 0);
  } else if (page == PAGE_SEQ) {
    hm_footer(222, FOCUS_SET(PAGE_SEQ) ? "SELECT choisir  ALGO regler  SEQ : pas" : "SELECT pas  ALGO intensite  SEQ : reglages", 0);
  } else if (page == PAGE_ARP) {
    hm_footer(222, "SELECT choisir  ALGO regler  PRESETS : son", 0);
  } else if (page == PAGE_LFO || page == PAGE_MENV || page == PAGE_MDEST) {
    hm_footer(222, "SELECT choisir  ALGO regler  LFO : suivant", 0);
  } else {
    hm_footer(222, rec_armed ? "REC : jouez les accords au clavier"
                   : FOCUS_SET(PAGE_CHORD) ? "SELECT choisir  ALGO regler  GLO : accords"
                                           : "GLO : reglages    SEL+REC : proposer", 0);
  }
}

/* ---- v0.20 : ENV et EDIT. En haut le son de l'instrument ; ENV : l'enveloppe dessinee ; EDIT : les 4 potards ;
 * puis la liste en roue (SELECT choisit, ALGORITHM modifie) */
static void hm_preset_line(int y0) {
  char b[24];
  int keep = son_elem;
  v_patch(b, sizeof b);
  son_elem = keep;
  hm_rect(0, y0, SCREEN_W, 24, C_FOND);
  hm_text(120, y0 + 17, b, 14, C_TEXTE, HM_C);
  hm_touch(y0, y0 + 24);
}
/* largeur d'un segment d'enveloppe DX7 (vitesse 0-99 : 99 = instantane) */
static int hm_rate_w(int r) { return (100 - r) * (100 - r) / 60 + 4; }
static void hm_envbox(int y0, int h) {
  int e = son_elem, bx = 18, bw = 204, top = y0 + 10, bot = y0 + h - 10, n = 0;
  int px[6], py[6];
  uint16_t col = INST_COL[e];
  hm_rect(0, y0, SCREEN_W, h, C_FOND);
  hm_round(8, y0 + 2, 224, h - 4, 6, C_VIDE, C_FOND);
  if (env_sub < 3) { /* l'enveloppe du porteur le plus fort du son DX7, retouches comprises */
    uint8_t pb[155];
    synth_patch_build(e, &SND, pb);
    const uint8_t *o = pb + env_main_op(pb) * 21; /* v0.28 : le meme porteur que les reglages */
    int w[5] = {hm_rate_w(o[0]), hm_rate_w(o[1]), hm_rate_w(o[2]), 36, hm_rate_w(o[3])}, tot = 0;
    int lv[6] = {o[7], o[4], o[5], o[6], o[6], o[7]};
    for (int i = 0; i < 5; i++) tot += w[i];
    int x = bx;
    for (int i = 0; i < 6; i++) {
      if (i) x += tot > bw ? w[i - 1] * bw / tot : w[i - 1];
      px[n] = x, py[n] = bot - (bot - top) * (lv[i] > 99 ? 99 : lv[i]) / 99, n++;
    }
  } else { /* enveloppe de filtre : monte (ou descend si la quantite est negative) puis revient */
    int a = SND.f_env[e], ta = (int)cr_isqrt((uint32_t)synth_time_ms(SND.f_att[e])) * 3 / 2,
        td = (int)cr_isqrt((uint32_t)synth_time_ms(SND.f_dec[e])) * 3 / 2;
    int base = a >= 0 ? bot : top, peak = a >= 0 ? base - (bot - top) * a / 100 : base + (bot - top) * -a / 100;
    if (ta + td > bw - 10) ta = ta * (bw - 10) / (ta + td), td = bw - 10 - ta;
    px[0] = bx, py[0] = base, px[1] = bx + ta, py[1] = peak, px[2] = bx + ta + td, py[2] = base, px[3] = bx + bw, py[3] = base;
    n = 4;
    if (!a) hm_text(120, y0 + h / 2 + 4, "quantite 0", 11, C_GRIS, HM_C);
  }
  int16_t q[12];
  for (int i = 0; i < n; i++) q[2 * i] = (int16_t)(px[i] * 16), q[2 * i + 1] = (int16_t)(py[i] * 16);
  cr_poly(q, (uint32_t)n, 3 * 16, 0, 0, col);
  for (int i = 0; i < n; i++) hm_disc(px[i], py[i], 3, C_TEXTE);
  hm_touch(y0, y0 + h);
}
/* EDIT : les 4 potards de l'instrument, en arcs (bipolaires depuis midi, sinon depuis 7 h 30) */
static void hm_knob(int cx, int cy, int v, int lo, int hi, const char *label, uint16_t col) {
  char b[8];
  cr_arc(cx * 16, cy * 16, 17 * 16, 4 * 16, 24576u, 49152u, 1, 0, 0, C_SURF);
  if (lo < 0) {
    uint32_t sw = (uint32_t)((v < 0 ? -v : v) * 24576 / hi);
    if (sw) cr_arc(cx * 16, cy * 16, 17 * 16, 4 * 16, v >= 0 ? 49152u : 49152u - sw, sw, 1, 0, 0, col);
  } else if (v > lo) {
    cr_arc(cx * 16, cy * 16, 17 * 16, 4 * 16, 24576u, (uint32_t)((v - lo) * 49152 / (hi - lo)), 1, 0, 0, col);
  }
  cp_itoa(v, b);
  hm_text(cx, cy + 5, b, 13, C_TEXTE, HM_C);
  hm_small(cx, cy + 20, label, C_GRIS, C_FOND, HM_C);
}
static void hm_knobrow(void) {
  static const char *const K3L[4] = {"Env. filtre", "LFO", "LFO > cut", "LFO > haut"};
  const sound_t *x = &SND;
  int e = son_elem, t = x->k3_dest & 3, y0 = 50;
  uint16_t col = INST_COL[e];
  hm_rect(0, y0, SCREEN_W, 66, C_FOND);
  hm_knob(30, y0 + 24, x->f_cut[e], -50, 50, "Cutoff", col);
  hm_knob(90, y0 + 24, x->f_res[e], -50, 50, "Resonance", col);
  if (t == 0) hm_knob(150, y0 + 24, x->f_env[e], -100, 100, K3L[t], col);
  if (t == 1) hm_knob(150, y0 + 24, x->mod, 0, 100, K3L[t], col);
  if (t == 2) hm_knob(150, y0 + 24, x->lfo_cut, -100, 100, K3L[t], col);
  if (t == 3) hm_knob(150, y0 + 24, x->lfo_pitch, 0, 100, K3L[t], col);
  hm_knob(210, y0 + 24, (x->s_echo[e] + x->s_rev[e]) / 2, 0, 100, "Departs", col);
  hm_touch(y0, y0 + 66);
}

/* ---- v0.21 : FX et LFO. Des onglets (le bouton du menu passe au suivant), un dessin, puis la liste en roue */
static void hm_tabs(int y0, const char *const *names, int n, int cur, uint16_t col) {
  int w = 232 / n;
  hm_rect(0, y0, SCREEN_W, 22, C_FOND);
  for (int k = 0; k < n; k++) {
    int x = 4 + k * w;
    if (k == cur) hm_round(x, y0 + 2, w - 4, 18, 5, C_SURF, C_FOND);
    hm_text(x + (w - 4) / 2, y0 + 15, names[k], 11, k == cur ? col : C_GRIS, HM_C);
  }
  hm_touch(y0, y0 + 22);
}
/* une barre horizontale : nom, valeur 0-100 (ou oui / non) */
static void hm_bar(int y, const char *label, int v, int onoff, uint16_t col) {
  char b[8];
  hm_small(12, y, label, C_TEXTE, C_FOND, HM_L);
  hm_round(74, y + 3, 120, 9, 4, C_VIDE, C_FOND);
  if (onoff ? v : v > 0) hm_round(74, y + 3, onoff ? 120 : (v * 120 / 100 < 9 ? 9 : v * 120 / 100), 9, 4, col, C_FOND);
  if (onoff) cp_strcpy(b, v ? "oui" : "non", sizeof b);
  else cp_itoa(v, b);
  hm_small(228, y, b, onoff && !v ? C_GRIS : C_TEXTE, C_FOND, HM_R);
}
/* v0.34 : MIX = 3 tranches et le general : fader de volume, octave, departs echo (E) et reverbe (R) */
static void hm_mix_head(void) {
  static const char *const N[4] = {"Accords", "Arpege", "Basse", "General"};
  const song_t *s = cur_song();
  const sound_t *x = &SND;
  int sel = pidx[PAGE_FX] / MIX_ROWS; /* la tranche du reglage choisi (3 = general) */
  hm_rect(0, 50, SCREEN_W, 66, C_FOND);
  for (int k = 0; k < 4; k++) {
    int x0 = 4 + k * 58, v = *mix_vol((song_t *)s, k);
    uint16_t col = k < 3 ? INST_COL[k] : C_TEXTE;
    char b[8];
    if (k == sel) hm_round(x0, 51, 54, 64, 6, C_SURF, C_FOND);
    hm_small(x0 + 27, 52, N[k], k == sel ? col : C_GRIS, k == sel ? C_SURF : C_FOND, HM_C);
    hm_round(x0 + 8, 68, 8, 42, 3, C_VIDE, k == sel ? C_SURF : C_FOND); /* le fader */
    int h = v * 42 / 100;
    if (h > 3) hm_round(x0 + 8, 68 + 42 - h, 8, h, 3, col, C_VIDE);
    cp_itoa(v, b);
    hm_small(x0 + 38, 63, b, C_TEXTE, k == sel ? C_SURF : C_FOND, HM_C);
    if (k < 3) {
      int o = *mix_oct((song_t *)s, k);
      char d[6];
      cp_strcpy(b, "oct ", sizeof b), cp_strcat(b, o > 0 ? "+" : "", sizeof b), cp_itoa(o, d), cp_strcat(b, d, sizeof b);
      hm_small(x0 + 38, 75, b, C_GRIS, k == sel ? C_SURF : C_FOND, HM_C);
      /* departs : deux petites barres E et R */
      hm_small(x0 + 24, 88, "E", C_GRIS, k == sel ? C_SURF : C_FOND, HM_L);
      hm_rect(x0 + 33, 94, 17, 3, C_VIDE), hm_rect(x0 + 33, 94, x->s_echo[k] * 17 / 100, 3, col);
      hm_small(x0 + 24, 100, "R", C_GRIS, k == sel ? C_SURF : C_FOND, HM_L);
      hm_rect(x0 + 33, 106, 17, 3, C_VIDE), hm_rect(x0 + 33, 106, x->s_rev[k] * 17 / 100, 3, col);
    }
  }
  hm_touch(50, 116);
}
static void hm_fx_head(void) {
  static const char *const E[FX_PAGES] = {"MIX", "ECHO", "REV.", "CHOR.", "SAT."};
  const sound_t *x = &SND;
  int f = fx_sel % FX_PAGES;
  hm_tabs(28, E, FX_PAGES, f, C_AMBRE);
  if (f == 0) {
    hm_mix_head();
    return;
  }
  f--;
  hm_rect(0, 50, SCREEN_W, 66, C_FOND);
  for (int k = 0; k < 3; k++) { /* les departs (ou oui / non) de chaque instrument vers cet effet */
    int v = f == 0 ? x->s_echo[k] : f == 1 ? x->s_rev[k] : f == 2 ? x->cho_on >> k & 1 : x->drv_on >> k & 1;
    static const char *const N[3] = {"Accords", "Arpege", "Basse"};
    hm_bar(56 + k * 19, N[k], v, f >= 2, INST_COL[k]);
  }
  hm_touch(50, 116);
}
/* le LFO : sa forme ; ENV MOD : l'enveloppe ; DEST. : quels instruments recoivent la modulation */
static void hm_lfo_head(void) {
  static const char *const E[3] = {"LFO", "ENV MOD", "DEST."};
  const sound_t *x = &SND;
  int y0 = 52, h = 62, bx = 18, bw = 204, top = y0 + 10, bot = y0 + h - 10, mid = (top + bot) / 2, n = 0;
  int16_t q[2 * 40];
  hm_tabs(28, E, 3, page - PAGE_LFO, C_AMBRE);
  hm_rect(0, 50, SCREEN_W, 66, C_FOND);
  if (page == PAGE_MDEST) {
    static const char *const N[3] = {"Accords", "Arpege", "Basse"};
    for (int k = 0; k < 3; k++) hm_bar(56 + k * 19, N[k], x->mod_on >> k & 1, 1, INST_COL[k]);
    hm_touch(50, 116);
    return;
  }
  hm_round(8, y0, 224, h, 6, C_VIDE, C_FOND);
  if (page == PAGE_LFO) { /* deux periodes de la forme */
    static const int8_t SIN[16] = {0, 38, 71, 92, 100, 92, 71, 38, 0, -38, -71, -92, -100, -92, -71, -38};
    static const int8_t RND[8] = {40, -70, 90, -20, 60, -90, 10, -50};
    int amp = (bot - top) / 2;
    for (int i = 0; i <= 32; i++) {
      int ph = i % 16, v;
      switch (x->lfo_wave % NB_LFO_WAVES) {
        case 0: v = SIN[ph]; break;
        case 1: v = ph < 8 ? -100 + ph * 25 : 100 - (ph - 8) * 25; break;
        case 2: v = ph < 8 ? 100 : -100; break;
        case 3: v = 100 - ph * 200 / 16; break;
        default: v = RND[i / 4 % 8]; break;
      }
      q[2 * n] = (int16_t)((bx + i * bw / 32) * 16), q[2 * n + 1] = (int16_t)((mid - v * amp / 100) * 16), n++;
    }
  } else { /* enveloppe de modulation : attaque, declin, maintien, relache */
    int ta = (int)cr_isqrt((uint32_t)synth_time_ms(x->me_att)), td = (int)cr_isqrt((uint32_t)synth_time_ms(x->me_dec)),
        tr = (int)cr_isqrt((uint32_t)synth_time_ms(x->me_rel)), hold = 36, tot = ta + td + tr + hold;
    if (tot > bw) ta = ta * bw / tot, td = td * bw / tot, tr = tr * bw / tot, hold = hold * bw / tot;
    int sy = bot - (bot - top) * x->me_sus / 100, xs[5] = {bx, bx + ta, bx + ta + td, bx + ta + td + hold, bx + ta + td + hold + tr},
        ys[5] = {bot, top, sy, sy, bot};
    for (int i = 0; i < 5; i++) q[2 * i] = (int16_t)(xs[i] * 16), q[2 * i + 1] = (int16_t)(ys[i] * 16), n++;
    cr_poly(q, (uint32_t)n, 3 * 16, 0, 0, C_AMBRE);
    for (int i = 0; i < 5; i++) hm_disc(xs[i], ys[i], 3, C_TEXTE);
    hm_touch(50, 116);
    return;
  }
  cr_poly(q, (uint32_t)n, 3 * 16, 0, 0, C_AMBRE);
  hm_touch(50, 116);
}

/* ---- v0.22 : SEQ (les pas en barres : hauteur = intensite ; 2 parties, SEQ bascule) et ARP (le motif) */
#define HQ_Y 32
#define HQ_H 70
static void hm_step(int i, int head) {
  const song_t *s = cur_song();
  uint8_t lv[EU_MAX_STEPS];
  int n = s->euclid.steps, w = 232 / n, x = 4 + i * w, bw = w - 2 > 2 ? w - 2 : 2;
  if (i < 0 || i >= n) return;
  eu_levels(&s->euclid, lv);
  hm_rect(x, HQ_Y - 2, w, HQ_H + 12, C_FOND);
  int cur = i == step_cursor, act = !FOCUS_SET(PAGE_SEQ);
  if (cur) hm_round(x - 1, HQ_Y - 2, bw + 2, HQ_H + 4, 4, act ? C_AMBRE : C_GRIS, C_FOND);
  hm_round(x, HQ_Y, bw, HQ_H, 3, C_VIDE, cur ? (act ? C_AMBRE : C_GRIS) : C_FOND);
  int h = lv[i] * (HQ_H - 4) / 3;
  if (h) hm_round(x, HQ_Y + HQ_H - h, bw, h, 3, lv[i] == 1 ? C_GRIS : lv[i] == 3 ? C_TEXTE : INST_COL[0], C_VIDE);
  if (s->euclid.edits[i] >= 0) hm_disc(x + bw / 2, HQ_Y + HQ_H + 5, 2, C_TEXTE); /* pas retouche a la main */
  if (head) hm_rect(x, HQ_Y + HQ_H + 8, bw, 2, C_VERT);
  hm_touch(HQ_Y - 2, HQ_Y + HQ_H + 10);
}
static void hm_seq_head(void) {
  const song_t *s = cur_song();
  int head = playing ? engine_current_step(&en, now_tick) : -1;
  hm_rect(0, 27, SCREEN_W, 89, C_FOND);
  for (int i = 0; i < s->euclid.steps; i++) hm_step(i, i == head);
  hm_touch(27, 116);
}
/* v0.34 : l'arpege et, dessous, la basse (couleur de la basse), avec le pas en cours pendant la lecture */
static void hm_arp_rows(int st) {
  const song_t *s = cur_song();
  const char *m = MOTIFS[s->arp.motif % NB_MOTIFS][1];
  char bp[17];
  int n = cp_strlen(m), w = n ? 224 / n : 224, nb = engine_bass_pattern(s->arp.bass, bp), wb = nb ? 224 / nb : 224;
  uint16_t on = s->arp.on ? INST_COL[1] : hm_mix(C_FOND, INST_COL[1], 40), bc = INST_COL[2];
  hm_rect(0, 56, SCREEN_W, 48, C_FOND);
  for (int i = 0; i < n; i++) { /* x : une note, - : tenue, . : silence */
    int x = 8 + i * w;
    uint16_t c = m[i] == 'x' ? on : m[i] == '-' ? hm_mix(C_FOND, on, 45) : C_VIDE;
    if (st >= 0 && i == st % n) c = hm_mix(c, C_TEXTE, 55);
    hm_round(x, 58, w - 3, 26, 5, c, C_FOND);
  }
  if (nb) {
    for (int i = 0; i < nb; i++) {
      int x = 8 + i * wb;
      uint16_t c = bp[i] == 'x' ? bc : bp[i] == '-' ? hm_mix(C_FOND, bc, 45) : C_VIDE;
      if (st >= 0 && i == st % nb) c = hm_mix(c, C_TEXTE, 55);
      hm_round(x, 88, wb - 3, 14, 4, c, C_FOND);
    }
  } else {
    hm_small(120, 92, "basse coupee", C_GRIS, C_FOND, HM_C);
  }
  hm_touch(56, 104);
}
static void hm_arp_head(void) {
  const song_t *s = cur_song();
  hm_rect(0, 27, SCREEN_W, 89, C_FOND);
  hm_text(120, 48, MOTIFS[s->arp.motif % NB_MOTIFS][0], 16, s->arp.on ? C_TEXTE : C_GRIS, HM_C);
  hm_arp_rows(playing ? engine_arp_step(&en, now_tick) : -1);
  hm_small(120, 104, s->arp.on ? "" : "arpege coupe", C_GRIS, C_FOND, HM_C);
  hm_touch(27, 116);
}

/* ---- v0.23 : REGLAGES, SAUVEGARDE, MIDI a la nouvelle charte */
static void hm_load(void) { /* REGLAGES : la charge du son et le temps de dessin (rafraichi chaque seconde) */
  char b[32], d[8];
  uint32_t a = load_avg / 10, m = load_max / 10;
  load_max = 0;
  hm_rect(0, 28, SCREEN_W, 88, C_FOND);
  hm_bar(36, "Charge son", (int)(a > 100 ? 100 : a), 0, a > 85 ? C_DOMIN : a > 65 ? C_AMBRE : C_VERT);
  hm_bar(55, "Charge max", (int)(m > 100 ? 100 : m), 0, m > 85 ? C_DOMIN : m > 65 ? C_AMBRE : C_VERT);
  cp_strcpy(b, "dessin ", sizeof b), cp_itoa((int)(draw_us / 1000), d), cp_strcat(b, d, sizeof b);
  cp_strcat(b, " ms  (pire ", sizeof b), cp_itoa((int)(draw_us_max / 1000), d), cp_strcat(b, d, sizeof b), cp_strcat(b, " ms)", sizeof b);
  hm_small(12, 76, b, C_GRIS, C_FOND, HM_L);
  hm_small(12, 94, "Harmodin FM1 - v" HM_VERSION, C_FILET, C_FOND, HM_L);
  hm_touch(28, 116);
}
static void hm_mems(void) { /* SAUVEGARDE : les 8 memoires en 2 lignes */
  char b[16], d[8];
  hm_rect(0, 28, SCREEN_W, 88, C_FOND);
  for (int k = 0; k < STORE_SLOTS; k++) {
    int x = 4 + (k % 4) * 58, y = 31 + (k / 4) * 36, ns, tempo, sel = k == mem_sel, full = store_peek(k, &ns, &tempo) == 0;
    if (sel) hm_round(x - 1, y - 1, 56, 34, 6, C_AMBRE, C_FOND);
    hm_round(x + (sel ? 1 : 0), y + (sel ? 1 : 0), sel ? 52 : 54, sel ? 30 : 32, 5, full ? C_SURF : C_VIDE, sel ? C_AMBRE : C_FOND);
    mem_name(k, b, sizeof b);
    hm_text(x + 8, y + 14, b, 12, full ? C_TEXTE : C_GRIS, HM_L);
    if (full) {
      cp_itoa(ns, b), cp_strcat(b, " c. ", sizeof b), cp_itoa(tempo, d), cp_strcat(b, d, sizeof b);
      hm_small(x + 8, y + 16, b, C_GRIS, C_SURF, HM_L);
    } else {
      hm_small(x + 8, y + 16, "vide", C_FILET, C_VIDE, HM_L);
    }
    if (k == mem_cur) hm_disc(x + 46, y + 9, 3, C_VERT); /* le morceau en cours vient de cette memoire */
  }
  cp_strcpy(b, "libre ", sizeof b), cp_itoa(store_free() / 100 / 10, d), cp_strcat(b, d, sizeof b);
  cp_strcat(b, ".", sizeof b), cp_itoa(store_free() / 100 % 10, d), cp_strcat(b, d, sizeof b), cp_strcat(b, " Ko", sizeof b);
  hm_small(232, 102, b, C_GRIS, C_FOND, HM_R);
  hm_touch(28, 116);
}
static void hm_midi_state(void) { /* MIDI : l'horloge (rafraichi deux fois par seconde) */
  char b[40], d[8];
  uint32_t bpm = clock_bpm();
  hm_rect(0, 28, SCREEN_W, 88, C_FOND);
  if (!mp[MP_CLOCK]) cp_strcpy(b, mp[MP_SEND] ? "horloge envoyee" : "horloge interne", sizeof b);
  else if (bpm < 100) cp_strcpy(b, "pas d'horloge recue", sizeof b);
  else {
    cp_strcpy(b, "recue ", sizeof b), cp_itoa((int)(bpm / 100), d), cp_strcat(b, d, sizeof b);
    cp_strcat(b, ".", sizeof b), cp_itoa((int)(bpm / 10 % 10), d), cp_strcat(b, d, sizeof b), cp_strcat(b, " bpm", sizeof b);
  }
  hm_round(8, 34, 224, 44, 8, C_VIDE, C_FOND);
  hm_text(120, 62, b, 15, mp[MP_CLOCK] && bpm >= 100 ? C_VERT : C_TEXTE, HM_C);
  bt_text(b, sizeof b); /* v0.27 */
  hm_small(120, 84, b, mp[MP_BTOFF] ? C_GRIS : C_TONIQUE, C_FOND, HM_C);
  if (prefs_dirty) hm_small(120, 100, "garde en quittant la page", C_GRIS, C_FOND, HM_C);
  hm_touch(28, 116);
}

/* ---- PUNCH IN (SEL + FX), v0.34 : un effet reglable par touche (src/hm/hm_perf.h). 24 touches (toutes sauf F#3,
 * G#3, A#3 = couper accords / arpege / basse), en 2 pages de 12 (F3..G4, G#4..G5) ; la touche jouee devient la
 * touche choisie : SELECT change son effet, ALGORITHM sa valeur (gardes dans le morceau). Appui court (< 250 ms) :
 * l'effet reste (verrou, comme Dark-1) ; appui tenu : tant qu'on tient. KNOB1 FILTER, KNOB2 CRUSH, KNOB3 THROW,
 * KNOB4 DEPTH ; n'importe quel bouton de menu en sort (et coupe tout). PITCH et TAPE + long (> 4 s) : la hauteur des
 * synthes (audio()) */
static const int8_t PS_KEY[PS_N] = {0, 2, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26};
enum { PN_N = 3 };
static const int8_t PN_KEY[PN_N] = {1, 3, 5};
static const char *const PN_NAME[PN_N] = {"ACC.", "ARP.", "BASSE"};
static const char *const PT_NAME[PT_N] = {"-",     "REPEAT", "REVERSE", "PITCH", "TAPE -", "TAPE +", "GRAINS",
                                          "LPF",   "HPF",    "ROLL",    "FLEX",  "5TE +",  "5TE -",  "OCT +",
                                          "OCT -", "GATE",   "PUMP",    "SWEEP", "RISER",  "WAH",    "PHASER",
                                          "FLANGER", "RING", "WOW",     "VINYL"};
/* l'ordre de SELECT : par famille */
static const uint8_t PT_ORDER[PT_N] = {PT_NONE, PT_RPT,  PT_REV,   PT_ROLL,  PT_FLEX,  PT_GRAIN, PT_TDN, PT_TUP, PT_PITCH,
                                       PT_G5U,  PT_G5D,  PT_GOU,   PT_GOD,   PT_GATE,  PT_PUMP,  PT_LPF, PT_HPF, PT_SWEEP,
                                       PT_RISER, PT_WAH, PT_PHAS,  PT_FLAN,  PT_RING,  PT_WOW,   PT_VINYL};
static uint8_t pn_shown = 0xFF, pk_cur = 0, pk_page = 0;
static uint32_t pk_shown = 0xFFFFFFFFu, pk_latch;
static uint16_t pk_col(int t) { /* une couleur par famille (comme Dark-1) */
  if (t == PT_NONE) return C_FILET;
  if (t == PT_RPT || t == PT_REV || t == PT_ROLL || t == PT_FLEX || t == PT_GRAIN) return RGB(70, 200, 230);
  if (t == PT_GATE || t == PT_PUMP) return RGB(235, 210, 70);
  if (t == PT_LPF || t == PT_HPF || t == PT_SWEEP || t == PT_RISER || t == PT_WAH) return RGB(90, 215, 120);
  if (t >= PT_PHAS) return RGB(240, 120, 200);
  return RGB(245, 150, 60); /* hauteur, bande */
}
static void key_note_name(int k, char *o, int n) { /* touche 0 = F3 */
  static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  char d[4];
  cp_strcpy(o, N[(5 + k) % 12], n), cp_itoa(3 + (5 + k) / 12, d), cp_strcat(o, d, n);
}
static void fmt_tape(int ms, char *o, int n) {
  char d[8];
  if (ms < 1000) cp_itoa(ms, o), cp_strcat(o, " ms", n);
  else {
    cp_itoa(ms / 1000, o);
    if (ms % 1000) cp_strcat(o, ".", n), cp_itoa(ms % 1000 / 100, d), cp_strcat(o, d, n);
    cp_strcat(o, " s", n);
  }
}
static int pk_vmax(int t) {
  switch (t) {
    case PT_RPT: case PT_REV: return PV_DIV_N - 1;
    case PT_ROLL: return 2;
    case PT_FLEX: return PV_FLEX_N - 1;
    case PT_GRAIN: return PV_GRAIN_N - 1;
    case PT_TDN: return PV_TDN_N - 1;
    case PT_TUP: return PV_TUP_N - 1;
    case PT_G5U: case PT_G5D: case PT_GOU: case PT_GOD: return PV_GL_N - 1;
    case PT_GATE: return PV_GATE_N - 1;
    case PT_LPF: case PT_HPF: return 4;
    case PT_RING: return PV_RING_N - 1;
    case PT_PUMP: case PT_WOW: case PT_VINYL: return PV_LVL_N - 1;
    case PT_SWEEP: case PT_RISER: case PT_WAH: case PT_PHAS: case PT_FLAN: return PV_BARS_N - 1;
    default: return 0;
  }
}
static int pk_vdef(int t) { /* la valeur quand on choisit l'effet */
  switch (t) {
    case PT_PITCH: return 12;
    case PT_RPT: case PT_REV: case PT_GATE: return 2;
    case PT_ROLL: case PT_SWEEP: case PT_RISER: case PT_WAH: case PT_PHAS: case PT_FLAN: case PT_WOW: case PT_VINYL: return 1;
    case PT_TDN: case PT_TUP: return 5;
    case PT_G5U: case PT_G5D: case PT_GOU: case PT_GOD: return 7;
    case PT_GRAIN: return 4;
    case PT_RING: case PT_PUMP: return 2;
    default: return 0;
  }
}
static void pk_value(int s, char *o, int n) {
  const song_t *x = cur_song();
  int t = x->pk_type[s], v = x->pk_val[s];
  char d[8];
  o[0] = 0;
  if (t == PT_PITCH) {
    cp_strcpy(o, v > 0 ? "+" : "", n), cp_itoa(v, d), cp_strcat(o, d, n);
    return;
  }
  if (t == PT_LPF || t == PT_HPF) { /* v0.34 : la resonance */
    cp_strcpy(o, "res. ", n), cp_itoa(clampi(v, 0, 4), d), cp_strcat(o, d, n);
    return;
  }
  v = clampi(v, 0, pk_vmax(t));
  switch (t) {
    case PT_RPT: case PT_REV: case PT_ROLL: cp_strcpy(o, PV_DIV[v], n); break;
    case PT_FLEX: cp_strcpy(o, PV_FLEX[v], n); break;
    case PT_GRAIN: cp_itoa(PV_GRAIN_MS[v], o), cp_strcat(o, " ms", n); break;
    case PT_TDN: case PT_TUP: fmt_tape(PV_TAPE_MS[v], o, n); break;
    case PT_G5U: case PT_G5D: case PT_GOU: case PT_GOD: fmt_tape(PV_GL_MS[v], o, n); break;
    case PT_GATE: cp_strcpy(o, PV_GATE[v], n); break;
    case PT_RING: cp_itoa(PV_RING_HZ[v], o), cp_strcat(o, " Hz", n); break;
    case PT_PUMP: cp_itoa((v + 1) * 25, o), cp_strcat(o, " %", n); break;
    case PT_WOW: case PT_VINYL: cp_itoa(v + 1, o); break;
    case PT_RISER: cp_strcpy(o, PV_RISE[v], n); break;
    case PT_WAH: cp_strcpy(o, PV_WAH[v], n); break;
    case PT_SWEEP: case PT_PHAS: case PT_FLAN: cp_strcpy(o, PV_BARS[v], n); break;
    default: break;
  }
}
static void punch_sync(void) { /* le morceau -> le moteur */
  const song_t *x = cur_song();
  for (unsigned s = 0; s < PS_N; s++) perf_type[s] = x->pk_type[s], perf_val[s] = x->pk_val[s];
}
static void hm_punch_cell(int x, int y, int w, int h, const char *name, const char *val, int on, int ok, int cur, uint16_t col) {
  hm_round(x - 2, y - 2, w + 4, h + 4, 7, cur ? C_AMBRE : C_FOND, C_FOND); /* v0.38 : (plus d'effacement global : moins de scintillement) */
  hm_round(x, y, w, h, 6, on ? col : C_SURF, cur ? C_AMBRE : C_FOND);
  int px = 11;
  while (px > 8 && hm_width(name, px) > w - 4) px--;
  hm_text(x + w / 2, y + 13, name, px, on ? C_FOND : ok ? col : C_FILET, HM_C);
  hm_small(x + w / 2, y + 15, val, on ? C_FOND : C_GRIS, on ? col : C_SURF, HM_C);
}
static void hm_punch_map(void) { /* 12 effets de la page, puis les 3 coupures ; la touche choisie en dessous */
  uint32_t act = perf_act | perf_held, av = perf_avail();
  uint8_t ph = pn_held;
  const song_t *x = cur_song();
  char b[48], v[12];
  for (int i = 0; i < 12; i++) {
    int s = pk_page * 12 + i, t = x->pk_type[s];
    pk_value(s, v, sizeof v);
    hm_punch_cell(6 + (i % 5) * 46, 31 + (i / 5) * 34, 42, 30, PT_NAME[t], v, act >> s & 1, av >> s & 1, s == pk_cur, pk_col(t));
  }
  for (int e = 0; e < PN_N; e++)
    hm_punch_cell(6 + (2 + e) * 46, 99, 42, 30, PN_NAME[e], "", ph >> e & 1, 1, 0, INST_COL[e]);
  { /* la touche choisie */
    int s = pk_cur, t = x->pk_type[s];
    key_note_name(PS_KEY[s], b, sizeof b), cp_strcat(b, "  ", sizeof b), cp_strcat(b, PT_NAME[t], sizeof b);
    pk_value(s, v, sizeof v), cp_strcat(b, " ", sizeof b), cp_strcat(b, v, sizeof b);
    if (t == PT_TUP && PV_TAPE_MS[clampi(x->pk_val[s], 0, PV_TUP_N - 1)] > TUP_BUF_MS) cp_strcat(b, " synthes", sizeof b);
    if (pk_latch >> s & 1) cp_strcat(b, " *", sizeof b);
    if (!(av >> s & 1) && t != PT_NONE) cp_strcat(b, " (trop long)", sizeof b);
    hm_rect(0, 132, SCREEN_W, 18, C_FOND);
    hm_text(10, 146, b, 12, pk_col(t), HM_L);
    hm_small(232, 135, pk_page ? "page 2/2" : "page 1/2", C_GRIS, C_FOND, HM_R);
  }
  pk_shown = act, pn_shown = ph;
  hm_touch(28, 150);
}
static void hm_punch_knobs(void) {
  hm_rect(0, 152, SCREEN_W, 68, C_FOND);
  hm_knob(30, 176, perf_k[0], -100, 100, "Filtre", C_PUNCH);
  hm_knob(90, 176, perf_k[1], 0, 100, "Crush", C_PUNCH);
  hm_knob(150, 176, perf_k[2], 0, 100, "Throw", C_PUNCH);
  hm_knob(210, 176, perf_k[3], 0, 100, "Depth", C_PUNCH);
  hm_touch(152, 220);
}
static void punch_off(void) { /* on quitte la page : tout s'arrete */
  perf_held = 0, pn_held = 0, pk_latch = 0;
  for (int i = 0; i < 4; i++) perf_k[i] = 0;
}
/* SELECT : l'effet de la touche choisie, ALGORITHM : sa valeur */
static void punch_encoders(void) {
  int32_t k;
  if ((k = encoder(ENC_SELECT))) {
    song_t *x = edit_begin(NOHIST);
    int o = 0, t;
    while (o < PT_N && PT_ORDER[o] != x->pk_type[pk_cur]) o++;
    t = PT_ORDER[(o + (int)sgn(k) + PT_N) % PT_N];
    x->pk_type[pk_cur] = (uint8_t)t;
    x->pk_val[pk_cur] = (int8_t)pk_vdef(t);
    edit_end(), punch_sync(), hm_punch_map();
  }
  if ((k = enc_accel(ENC_ALGORITHM))) {
    song_t *x = edit_begin(NOHIST);
    int t = x->pk_type[pk_cur], v = x->pk_val[pk_cur];
    if (t == PT_PITCH) { /* -12..-1, +1..+12 */
      v = clampi(v + (int)k, -12, 12);
      if (!v) v = k > 0 ? 1 : -1;
    } else {
      v = clampi(v + (int)k, 0, pk_vmax(t));
    }
    x->pk_val[pk_cur] = (int8_t)v;
    edit_end(), punch_sync(), hm_punch_map();
  }
}

static void hm_draw_page(void) {
  uint32_t t0 = micros();
  hm_header();
  if (page == PAGE_HARMO) {
    hm_focus(27, 97, 72, 44, 91);
    hm_grid();
  } else if (page == PAGE_SON) {
    hm_preset_line(27);
    hm_envbox(51, 66);
    hm_wheel(116);
  } else if (page == PAGE_ENV) {
    hm_preset_line(27);
    hm_knobrow();
    hm_wheel(116);
  } else if (page == PAGE_FX) {
    hm_fx_head();
    hm_wheel(116);
  } else if (page == PAGE_SEQ) {
    hm_seq_head();
    hm_wheel(116);
  } else if (page == PAGE_HOME) {
    hm_load();
    hm_wheel(116);
  } else if (page == PAGE_PUNCH) {
    hm_rect(0, 27, SCREEN_W, 195, C_FOND);
    hm_punch_map();
    hm_punch_knobs();
  } else if (page == PAGE_SAVE) {
    hm_mems();
    hm_wheel(116);
  } else if (page == PAGE_MIDI) {
    hm_midi_state();
    hm_wheel(116);
  } else if (page == PAGE_ARP) {
    hm_arp_head();
    hm_wheel(116);
  } else if (page == PAGE_LFO || page == PAGE_MENV || page == PAGE_MDEST) {
    hm_lfo_head();
    hm_wheel(116);
  } else {
    hm_focus(27, 84, 64, 38, 0);
    hm_rect(0, 66, SCREEN_W, 18, C_FOND); /* (CHORDGPT : pas de ligne d'info, la place est au bandeau) */
    hm_strip(playing ? engine_slot_at(&en, now_tick) : -1);
    hm_wheel(116);
  }
  hm_draw_footer();
  draw_us = micros() - t0;
  if (draw_us > draw_us_max) draw_us_max = draw_us;
}

static void draw_all(void) {
  if (hm_page()) { /* v0.18 : la nouvelle charte */
    hm_draw_page();
    return;
  }
  clear(C_FOND);
  draw_header();
  switch (page) {
    case PAGE_SEQ: {
      int head = playing ? engine_current_step(&en, now_tick) : -1;
      for (int i = 0; i < cur_song()->euclid.steps; i++) draw_step(i, i == head);
      draw_params(104, 7);
      draw_footer(FOCUS_SET(PAGE_SEQ) ? "reglages: SELECT/ALGO  SEQ:pas" : "pas: SELECT/ALGO  SEQ:reglages");
      break;
    }
    case PAGE_SON:
      draw_son(), draw_params(104, 7);
      draw_footer("EDIT reglages");
      break;
    case PAGE_FILT:
      draw_son(), draw_params(104, 7);
      draw_footer("EDIT reglages  ENV instrument");
      break;
    case PAGE_LFO:
    case PAGE_MENV:
    case PAGE_MDEST:
      draw_mod_head(), draw_params(56, 9);
      draw_footer("SELECT / LFO : onglets");
      break;
    case PAGE_FXED:
      draw_fx(), draw_params(56, 9);
      draw_footer("EDIT departs  SELECT effet");
      break;
    case PAGE_ENV:
      draw_son(), draw_params(104, 7);
      draw_footer("EDIT filtre  ENV instrument");
      break;
    case PAGE_FX:
      draw_fx(), draw_params(56, 9);
      draw_footer("EDIT reglages  SELECT effet");
      break;
    case PAGE_ACCUEIL:
      draw_focus(playing ? engine_slot_at(&en, now_tick) : -1);
      draw_footer(rec_armed ? "REC : jouez au clavier" : "HOME reglages");
      break;
    case PAGE_SAVE:
      draw_mems(), draw_params(182, 2);
      draw_footer("SELECT mem. ALGO choix SEL ok");
      break;
    case PAGE_MIDI:
      draw_params(26, 9), draw_midi_state();
      draw_footer("SELECT choisir  ALGO regler");
      break;
    case PAGE_ARP:
      draw_motif(), draw_params(70, 9);
      draw_footer("SELECT choisir  ALGO regler");
      break;
    default:
      draw_params(28, 7);
      text(6, 168, "SEL+OCT-/+ couper/coller", C_GRIS, FONT_SMALL);
      text(6, 186, "SEL+SAVE: tout remettre a 0", C_GRIS, FONT_SMALL);
      draw_load();
      draw_footer("Harmodin FM1 - v" HM_VERSION);
  }
}

static int page_has_grid(void) { return page == PAGE_HARMO || page == PAGE_CHORD; }

static void draw_playhead(void) {
  int slot = playing ? engine_slot_at(&en, now_tick) : -1;
  int step = playing ? engine_current_step(&en, now_tick) : -1;
  int beat = playing ? (int)(now_tick / PPQN) : -1;
  if (beat != shown_beat) draw_header(), shown_beat = beat;
  if (page == PAGE_ACCUEIL && slot != shown_slot) draw_focus(slot);
  if (page == PAGE_HARMO && slot != shown_slot) {
    if (shown_slot >= 0 && shown_slot < cur_song()->nslots) hm_slot(shown_slot, 0);
    if (slot >= 0) hm_slot(slot, 1);
  }
  if (page == PAGE_CHORD && slot != shown_slot) hm_strip(slot);
  if (page == PAGE_SEQ && step != shown_step) {
    if (shown_step >= 0 && shown_step < cur_song()->euclid.steps) hm_step(shown_step, 0);
    if (step >= 0) hm_step(step, 1);
  }
  if (page == PAGE_ARP) { /* v0.34 : le pas de l'arpege et de la basse */
    int a = playing ? engine_arp_step(&en, now_tick) : -1;
    if (a != shown_arp) hm_arp_rows(a), shown_arp = a;
  }
  shown_slot = slot, shown_step = step;
}

/* ======================================================================== commandes */
static void handle_grid_cursor(void) {
  int32_t k = encoder(ENC_SELECT);
  if (button_pressed(BTN_SEL)) sel_turned = 0;
  if (k) {
    cursor = clampi(cursor + (int)k, 0, cur_song()->nslots - 1);
    if (button_held(BTN_SEL))
      sel_turned = 1; /* SEL tenu : la selection s'etend */
    else
      anchor = cursor;
    var_kind = -1;
    dirty = 1;
  }
  if (button_released(BTN_SEL) && !sel_turned) anchor = cursor, var_kind = -1, dirty = 1; /* SEL seul : une case */
}

static void handle_page(void) {
  int32_t k;
  if (page == PAGE_PUNCH) { /* v0.34 : SELECT l'effet de la touche choisie, ALGORITHM sa valeur */
    punch_encoders();
    return;
  }
  int n = param_count(page);
  int two = page == PAGE_CHORD || page == PAGE_SEQ; /* v0.19 : page en 2 parties */
  int on_set = two && FOCUS_SET(page);                /* .. sur ses reglages */
  if (page == PAGE_HARMO || page == PAGE_ACCUEIL || (page == PAGE_CHORD && (!on_set || button_held(BTN_SEL))))
    handle_grid_cursor(); /* CHORDGPT sur les reglages : SEL tenu + SELECT etend toujours la selection */
  else if (page == PAGE_CHORD && button_released(BTN_SEL) && !sel_turned)
    anchor = cursor, var_kind = -1, dirty = 1;
  if (on_set && !(page == PAGE_CHORD && button_held(BTN_SEL)) && (k = encoder(ENC_SELECT)) && n > 0)
    pidx[page] = clampi(pidx[page] + (int)k, 0, n - 1), dirty = 1;
  if (page == PAGE_SAVE && (k = encoder(ENC_SELECT))) mem_sel = clampi(mem_sel + (int)k, 0, STORE_SLOTS - 1), confirm_act = -1, dirty = 1;
  /* v0.21 : la matrice. Ces pages ont une seule liste : SELECT choisit, ALGORITHM modifie */
  int mtx = page == PAGE_SON || page == PAGE_ENV || page == PAGE_FX || page == PAGE_LFO || page == PAGE_MENV ||
            page == PAGE_MDEST || page == PAGE_HOME || page == PAGE_MIDI || page == PAGE_ARP;
  if (mtx && (k = encoder(ENC_SELECT)) && n > 0) pidx[page] = clampi(pidx[page] + (int)k, 0, n - 1), dirty = 1;
  /* v0.21 : PRESETS est reserve au son (ENV, EDIT : l'instrument choisi ; ARP : l'arpege ; ailleurs : les accords) ;
   * HARMONIE avec SEL tenu : deplacer (plus bas) */
  if (!(page == PAGE_HARMO && button_held(BTN_SEL)) && (k = encoder(ENC_PRESETS)))
    elem_patch(page == PAGE_SON || page == PAGE_ENV ? son_elem : page == PAGE_ARP ? 1 : 0, (int)k), dirty = 1;
  if (page == PAGE_SAVE) { /* v0.21 : ALGORITHM = l'option ; SEL = la choisir, SEL encore = valider */
    static int armed = -1, armed_mem, skip;
    if ((k = encoder(ENC_SELECT)) || (k = encoder(ENC_ALGORITHM))) armed = -1; /* (SELECT : la memoire, plus haut) */
    if ((k = encoder(ENC_ALGORITHM))) pidx[page] = clampi(pidx[page] + (int)k, 0, n - 1), dirty = 1;
    if (button_pressed(BTN_SEL)) skip = reset_pending_now();
    if (button_held(BTN_SEL) && button_pressed(BTN_SAVE)) skip = 1; /* SEL + SAVE : tout remettre a zero */
    if (button_released(BTN_SEL) && !skip) {
      const param_t *p = &P_SAVE[pidx[page]];
      if (armed == pidx[page] && armed_mem == mem_sel) {
        armed = -1, force_ok = 1;
        p->change(1);
        force_ok = 0;
      } else {
        char b[40];
        armed = pidx[page], armed_mem = mem_sel;
        mem_name(mem_sel, b, sizeof b), cp_strcat(b, " : ", sizeof b), cp_strcat(b, p->label, sizeof b);
        cp_strcat(b, " ? SEL", sizeof b);
        say(b);
        msg_until = millis() + 600000u; /* jusqu'a la reponse */
      }
      dirty = 1;
    }
    if (button_released(BTN_SEL)) skip = 0;
  }
  if (page == PAGE_SEQ && !on_set && (k = encoder(ENC_ALGORITHM))) { /* v0.19 : ALGORITHM sur les pas = l'intensite */
    euclid_t *e = seq_edit();
    uint8_t lv[EU_MAX_STEPS];
    eu_levels(e, lv);
    eu_set_level(e, step_cursor, (uint8_t)clampi(lv[step_cursor] + (k > 0 ? 1 : -1), 0, 3));
    seq_done(), dirty = 1;
  }
  if (page == PAGE_SEQ) {
    if (!on_set && (k = encoder(ENC_SELECT))) step_cursor = clampi(step_cursor + (int)k, 0, cur_song()->euclid.steps - 1), dirty = 1;
    if (button_pressed(BTN_SEL)) {
      euclid_t *e = seq_edit();
      uint8_t lv[EU_MAX_STEPS];
      eu_levels(e, lv);
      eu_set_level(e, step_cursor, (lv[step_cursor] + 1) % 4);
      seq_done(), dirty = 1;
    }
  }
  if (page == PAGE_HARMO) { /* pas de liste. v0.19 : SEL tenu + PRESETS deplace la selection, SEL tenu + ALGORITHM
                            * regle sa duree ; ALGORITHM seul : rien (un rappel) */
    int sel = button_held(BTN_SEL) != 0;
    if ((k = encoder(ENC_PRESETS)) && sel) {
      for (int j = 0; j < (k > 0 ? k : -k); j++) c_move(k > 0 ? 1 : -1);
      sel_turned = 1, dirty = 1;
    }
    if ((k = encoder(ENC_ALGORITHM))) {
      if (sel) {
        for (int j = 0; j < (k > 0 ? k : -k); j++) c_length(k > 0 ? 1 : -1);
        sel_turned = 1, dirty = 1;
      } else { /* v0.27 : ALGORITHM seul = le mode du clavier */
        char b[32];
        mp[MP_KBD] = (uint8_t)((mp[MP_KBD] + (k > 0 ? 1 : 2)) % 3), prefs_dirty = 1, kb_reset_state();
        cp_strcpy(b, "Clavier : ", sizeof b), v_kbd(b + 10, (int)sizeof b - 10);
        say(b);
      }
    }
  }
  n = param_count(page); /* v0.17 : la liste a pu changer (instrument, effet) */
  if (n > 0) pidx[page] = clampi(pidx[page], 0, n - 1);
  if ((!two || on_set) && page != PAGE_SAVE && (k = encoder(ENC_ALGORITHM)) && n > 0) { /* v0.17 : page sans reglage (ACCUEIL) = ne rien faire, plus de plantage */
    const param_t *p = &params_of(page)[pidx[page]];
    if (!p->change) {
    } else if (!p->action) {
      char v[32];
      p->value(v, sizeof v);
      p->change((int)(numeric_value(v) ? enc_accel_d(ENC_ALGORITHM, k) : k)); /* v0.23 : acceleration */
    }
    else if (k > 0)
      p->change(1);
    dirty = 1;
  }
  if (page_has_grid() || page == PAGE_ACCUEIL) { /* v0.18 : REC = transport (ecrire / enregistrer) ;
                                                  * SEL + REC bref = ChordGPT propose, long (1/2 s) = remplit les vides */
    static int rec_sel;
    if (button_pressed(BTN_REC)) {
      rec_down = millis();
      rec_sel = button_held(BTN_SEL) && page_has_grid();
      if (rec_sel)
        sel_turned = 1;
      else
        harmo_rec(), dirty = 1;
    }
    if (button_released(BTN_REC) && rec_sel) rec_sel = 0, ((int32_t)(millis() - rec_down) < 500 ? c_propose : c_fill)(0), dirty = 1;
  }
}

/* ======================================================================== v0.23 : les claviers
 * REGLAGES > Clavier : normal (une touche, une note) ; ChoralRoot (F3-B3 : 6, DIM, m7, MIN, M7, MAJ, 9 ; MIN + MAJ = SUS ;
 * C4-G5 : les fondamentales, seules = une note) ; fondamentale a gauche (F3-E4 : choisir la fondamentale ; F4-G5 : un
 * accord par touche). Lock : ChoralRoot = les touches d'accord restent choisies (les memes encore : on enleve) ;
 * fondamentale a gauche = le type d'accord reste choisi et les touches de gauche jouent l'accord.
 * Le clavier calcule a chaque passe les notes qu'il doit faire sonner (kb_on) : un changement d'accord coupe et lance
 * juste les notes qui changent. L'enregistrement (REC) lit ces notes. */
enum { KB_NORMAL, KB_CR, KB_RL, NB_KB };
static uint32_t kb_on[4];  /* notes que le clavier fait sonner (bit par note) */
static int kb_new;         /* une note a commence a cette passe */
static uint8_t kb_latch;   /* ChoralRoot + Lock : touches d'accord verrouillees ; fondamentale a gauche + Lock : type + 1 */
static uint8_t kb_gather;  /* ChoralRoot + Lock : touches d'accord appuyees pendant ce geste */
static int kb_root = 60;   /* fondamentale a gauche : la fondamentale choisie */
static int kb_type = -1;   /* fondamentale a gauche : la touche d'accord tenue (la derniere appuyee) */
/* ChoralRoot : bits des touches F3..B3 (k0..k6) */
enum { CR_6 = 1, CR_DIM = 2, CR_M7 = 4, CR_MIN = 8, CR_MAJ7 = 16, CR_MAJ = 32, CR_9 = 64 };
static int cr_intervals(int m, int *iv) {
  int n = 0;
  if (!m) return 0;
  iv[n++] = 0;
  if ((m & CR_MIN) && (m & CR_MAJ)) iv[n++] = 5, iv[n++] = 7; /* SUS */
  else if (m & CR_MIN) iv[n++] = 3, iv[n++] = 7;
  else if (m & CR_DIM) iv[n++] = 3, iv[n++] = 6;
  else iv[n++] = 4, iv[n++] = 7; /* MAJ, ou des extensions seules */
  if (m & CR_6) iv[n++] = 9;
  if (m & CR_M7) iv[n++] = 10;
  if (m & CR_MAJ7) iv[n++] = 11;
  if (m & CR_9) iv[n++] = 14;
  return n;
}
/* fondamentale a gauche : 15 accords sur F4..G5 ; les principaux sur les touches blanches */
static const int8_t RL_CH[15][6] = {
    {0, 4, 7, -1},      {0, 2, 7, -1},  {0, 3, 7, -1},     {0, 4, 8, -1},  {0, 4, 7, 10, -1}, {0, 3, 7, 9, -1},
    {0, 4, 7, 11, -1},  {0, 4, 7, 14, -1}, {0, 3, 7, 10, -1}, {0, 5, 7, -1}, {0, 3, 7, 10, 14, -1}, {0, 3, 6, -1},
    {0, 4, 7, 9, -1},   {0, 3, 6, 10, -1}, {0, 4, 7, 10, 14, -1}};
/* F4 maj, F#4 sus2, G4 min, G#4 aug, A4 7, A#4 m6, B4 maj7, C5 add9, C#5 m7, D5 sus4, D#5 m9, E5 dim, F5 6, F#5 m7b5, G5 9 */
static void kb_add(uint32_t *t, int n) {
  if (n >= 0 && n < 128) t[n >> 5] |= 1u << (n & 31);
}
static void kb_reset_state(void) { kb_latch = kb_gather = 0, kb_type = -1; }
static void kb_update(void) {
  uint32_t t[4] = {0, 0, 0, 0};
  int mode = mp[MP_KBD] % NB_KB, lock = mp[MP_LOCK] != 0;
  kb_new = 0;
  if (page == PAGE_PUNCH) { /* v0.25 : le clavier est aux effets ; il ne joue pas de note */
    uint8_t h = 0;
    punch_sync();
    for (unsigned s = 0; s < PS_N; s++) { /* v0.34 : tant qu'on tient ; SEL tenu + touche : l'effet reste (ou s'arrete) */
      if (key_pressed(PS_KEY[s])) {
        pk_cur = (uint8_t)s, pk_page = (uint8_t)(s / 12), pk_shown = 0xFFFFFFFFu;
        if (button_held(BTN_SEL)) {
          sel_turned = 1;
          if (pk_latch >> s & 1) pk_latch &= ~(1u << s), perf_press(s, 0);
          else pk_latch |= 1u << s, perf_press(s, 1);
        } else if (!(pk_latch >> s & 1)) {
          perf_press(s, 1);
        }
      }
      if (key_released(PS_KEY[s]) && !(pk_latch >> s & 1)) perf_press(s, 0);
    }
    for (int e = 0; e < PN_N; e++) /* coupures */
      if (key_held(PN_KEY[e])) h |= (uint8_t)(1 << e);
    pn_held = h;
  } else if (mode == KB_NORMAL) {
    for (int k = 0; k < KEY_COUNT; k++)
      if (key_held(k)) kb_add(t, key_note[k]);
  } else if (mode == KB_CR) {
    int held = 0, iv[8], n;
    for (int k = 0; k < 7; k++) {
      if (key_held(k)) held |= 1 << k;
      if (key_pressed(k)) kb_gather |= (uint8_t)(1 << k);
    }
    if (lock && !held && kb_gather) kb_latch = kb_latch == kb_gather ? 0 : kb_gather, kb_gather = 0;
    if (!lock) kb_gather = 0, kb_latch = 0;
    n = cr_intervals(lock && !held ? kb_latch : held, iv);
    for (int k = 7; k < KEY_COUNT; k++) {
      if (!key_held(k)) continue;
      if (!n) kb_add(t, key_note[k]);
      for (int i = 0; i < n; i++) kb_add(t, key_note[k] + iv[i]);
    }
  } else {
    for (int k = 0; k < 12; k++)
      if (key_pressed(k)) kb_root = key_note[k];
    for (int k = 12; k < KEY_COUNT; k++) {
      if (key_pressed(k)) {
        kb_type = k - 12;
        if (lock) kb_latch = kb_latch == k - 11 ? 0 : (uint8_t)(k - 11);
      }
      if (key_released(k) && kb_type == k - 12) {
        kb_type = -1;
        for (int j = 12; j < KEY_COUNT; j++)
          if (key_held(j)) kb_type = j - 12;
      }
    }
    if (lock) { /* le type reste ; les touches de gauche jouent l'accord (sans type : la note) */
      for (int k = 0; k < 12; k++) {
        if (!key_held(k)) continue;
        if (!kb_latch) kb_add(t, key_note[k]);
        else
          for (const int8_t *iv = RL_CH[kb_latch - 1]; *iv >= 0; iv++) kb_add(t, key_note[k] + *iv);
      }
    } else if (kb_type >= 0) { /* la touche d'accord tenue joue l'accord sur la fondamentale choisie */
      for (const int8_t *iv = RL_CH[kb_type]; *iv >= 0; iv++) kb_add(t, kb_root + *iv);
    }
  }
  /* les notes qui changent */
  int ch = mp[MP_OUT_KEYS];
  for (int note = 0; note < 128; note++) {
    uint32_t b = 1u << (note & 31), was = kb_on[note >> 5] & b, now = t[note >> 5] & b;
    if (now && !was) {
      if (mp[MP_LOCAL]) request(RQ_NOTE, ST_CHORD, note, 100, 60000);
      if (ch) midi_send((uint8_t)(0x90 | (ch - 1)), (uint8_t)note, 100);
      kb_new = 1;
    } else if (was && !now) {
      request(RQ_RELEASE, ST_CHORD, note, 0, 0);
      if (ch) midi_send((uint8_t)(0x80 | (ch - 1)), (uint8_t)note, 0);
    }
  }
  for (int i = 0; i < 4; i++) kb_on[i] = t[i];
  if (kb_new && mode != KB_NORMAL) { /* le nom de l'accord joue, en bas de l'ecran */
    chord_t c;
    char b[16];
    c.n = 0;
    for (int note = 0; note < 128 && c.n < CH_MAX; note++)
      if (t[note >> 5] >> (note & 31) & 1u) c.notes[c.n++] = (uint8_t)note;
    if (c.n > 1) ch_name(&c, b, sizeof b), say(b);
  }
  /* les LED : les touches d'accord choisies (Lock), la fondamentale choisie */
  for (int k = 0; k < KEY_COUNT; k++) {
    int on = 0;
    if (page == PAGE_PUNCH) { /* v0.25 : les touches des effets en marche */
      for (unsigned e = 0; e < PS_N; e++)
        if (PS_KEY[e] == k) on = (perf_act | perf_held) >> e & 1;
      for (int e = 0; e < PN_N; e++)
        if (PN_KEY[e] == k) on = pn_held >> e & 1;
      led_key(k, on);
      continue;
    }
    if (mode == KB_CR && k < 7) on = lock ? (kb_latch >> k & 1) : key_held(k);
    if (mode == KB_RL) on = k < 12 ? key_note[k] % 12 == kb_root % 12 && !lock : lock ? kb_latch == k - 11 : key_held(k);
    led_key(k, on);
  }
}

/* ---- ecrire au clavier "piano" */
static int held_chord(chord_t *c) { /* les touches enfoncees (clavier et entree MIDI), du grave a l'aigu */
  c->n = 0;
  for (int note = 0; note < 128 && c->n < CH_MAX; note++) {
    int kh = kb_on[note >> 5] >> (note & 31) & 1u; /* v0.23 : les notes que le clavier fait sonner (accords compris) */
    if ((midi_held[note >> 5] >> (note & 31) & 1u) || kh)
      c->notes[c->n++] = (uint8_t)note;
  }
  return c->n;
}

/* REC dans HARMONIE : a l'arret, ecrit l'accord tenu dans la selection (sans touche : ecouter) ;
 * pendant la lecture, arme / desarme l'enregistrement a la volee */
static void harmo_rec(void) {
  chord_t c;
  char b[24];
  if (playing) {
    rec_armed = !rec_armed, take_slot = -1;
    say(rec_armed ? "REC : jouez les accords" : "REC arrete");
    return;
  }
  if (!held_chord(&c)) {
    listen();
    return;
  }
  song_t *s = edit_begin(-1);
  int n = edit_write_chord(s, sel_lo(), sel_hi(), &c);
  freeze_key();
  edit_end();
  ch_name(&c, b, sizeof b);
  cp_strcat(b, n > 1 ? " ecrit x" : " ecrit", sizeof b);
  if (n > 1) {
    char d[6];
    cp_itoa(n, d);
    cp_strcat(b, d, sizeof b);
  }
  say(b);
}

/* enregistrement a la volee : l'accord joue va dans la case qui sonne ; joue dans le dernier quart
 * de temps d'une case, il va dans la suivante (on joue souvent un peu en avance) */
static void live_record(void) {
  int pressed = midi_new || kb_new; /* v0.23 : une note du clavier vient de commencer */
  chord_t c;
  if (!held_chord(&c)) {
    take_slot = -1; /* toutes les touches relachees : l'accord suivant sera une nouvelle prise */
    return;
  }
  if (!pressed) return;
  const song_t *cs = cur_song();
  int first = take_slot < 0;
  if (first) {
    int grid = engine_grid_ticks(&en), t = (int)(now_tick % (uint32_t)grid);
    int i = engine_slot_at(&en, now_tick);
    if (i < 0) return;
    int end = song_start_of(cs, i + 1) * PPQN;
    if (end - t <= PPQN / 4) i = (i + 1) % cs->nslots;
    take_slot = i;
  }
  song_t *s = edit_begin(first ? -1 : NOHIST);
  edit_write_chord(s, take_slot, take_slot, &c);
  freeze_key();
  edit_end();
  dirty = 1;
}

/* KNOB1-4 : le son, sur toutes les pages : Cutoff, Resonance, Modulation, Send */
static void hm_knobrow(void);
/* v0.22 : acceleration des potards : les 10 premiers crans d'un mouvement comptent normalement, puis x2, puis x4
 * au-dela de 25 ; un changement de sens ou une pause de plus d'1/4 s repart de zero */
static int32_t enc_accel_d(int e, int32_t d) {
  static uint32_t last[ENC_COUNT];
  static int16_t run[ENC_COUNT];
  static int8_t dir[ENC_COUNT];
  if (!d) return 0;
  uint32_t now = millis();
  int sg = d > 0 ? 1 : -1;
  if (sg != dir[e] || (int32_t)(now - last[e]) > 250) run[e] = 0;
  dir[e] = (int8_t)sg, last[e] = now;
  run[e] = (int16_t)clampi(run[e] + (int)(d > 0 ? d : -d), 0, 1000);
  return d * (run[e] > 25 ? 4 : run[e] > 10 ? 2 : 1);
}
static int32_t enc_accel(int e) { return enc_accel_d(e, encoder(e)); }
/* v0.23 : un reglage numerique (sa valeur commence par un chiffre, ou + / - et un chiffre) : ALGORITHM accelere aussi */
static int numeric_value(const char *v) {
  if (*v == '+' || *v == '-') v++;
  return *v >= '0' && *v <= '9';
}
static void handle_knobs(void) {
  static const char *const NAMES[4] = {"Cutoff ", "Resonance ", "Modulation ", "Send "};
  for (int k = 0; k < 4; k++) {
    int32_t d = enc_accel(ENC_KNOB1 + k); /* v0.22 : avec acceleration */
    if (!d) continue;
    if (page == PAGE_PUNCH) { /* v0.25 : PUNCH IN, KNOB1 filtre, KNOB2 crush, KNOB3 throw (v0.26), KNOB4 depth */
      int lo = k == 0 ? -100 : 0;
      perf_k[k] = (int8_t)clampi(perf_k[k] + 4 * (int)d, lo, 100);
      hm_punch_knobs();
      continue;
    }
    if (page == PAGE_ENV) { /* v0.20 : EDIT, les potards de l'instrument choisi */
      sound_t *x = snd_edit();
      int e = son_elem;
      if (k == 0) x->f_cut[e] = (int8_t)clampi(x->f_cut[e] + 2 * (int)d, -50, 50);
      if (k == 1) x->f_res[e] = (int8_t)clampi(x->f_res[e] + 2 * (int)d, -50, 50);
      if (k == 2) {
        int t = x->k3_dest & 3;
        if (t == 0) x->f_env[e] = (int8_t)clampi(x->f_env[e] + 4 * (int)d, -100, 100);
        if (t == 1) x->mod = (uint8_t)clampi(x->mod + 2 * (int)d, 0, 100);
        if (t == 2) x->lfo_cut = (int8_t)clampi(x->lfo_cut + 4 * (int)d, -100, 100);
        if (t == 3) x->lfo_pitch = (uint8_t)clampi(x->lfo_pitch + (int)d, 0, 100);
      }
      if (k == 3) {
        x->s_echo[e] = (uint8_t)clampi(x->s_echo[e] + 5 * (int)d, 0, 100);
        x->s_rev[e] = (uint8_t)clampi(x->s_rev[e] + 5 * (int)d, 0, 100);
      }
      edit_end();
      hm_knobrow();
      continue;
    }
    sound_t *x = snd_edit();
    uint8_t *v = k == 0 ? &x->cutoff : k == 1 ? &x->reso : k == 2 ? &x->mod : &x->send;
    *v = (uint8_t)clampi(*v + 2 * (int)d, 0, 100);
    int val = *v;
    edit_end();
    say_kv(NAMES[k], val);
  }
}

/* actions communes : annuler, retablir, copier, coller, vider */
static slot_t clip[MAX_SLOTS] POOL;
static int clip_n;

static void undo_redo(int redo) {
  song_t *s = edit_begin(NOHIST);
  int ok = redo ? hist_redo(s) : hist_undo(s);
  edit_end(), clamp_sel(), var_kind = -1;
  say(ok ? (redo ? "retabli" : "annule") : (redo ? "rien a retablir" : "rien a annuler"));
}

/* couper (comme sur l'OP-1 field) : la selection va dans le presse-papiers et quitte la grille ; pour dupliquer,
 * coller deux fois */
static void cut_sel(void) {
  clip_n = edit_copy(cur_song(), sel_lo(), sel_hi(), clip);
  song_t *s = edit_begin(-1);
  edit_clear(s, sel_lo(), sel_hi()); /* les cases restent, vides (Supprimer : pour resserrer) */
  edit_end();
  var_kind = -1;
  say_n(clip_n, " case(s) coupee(s)");
}
static void paste_sel(void) {
  if (!clip_n) {
    say("presse-papiers vide");
    return;
  }
  int first;
  song_t *s = edit_begin(-1);
  int n = edit_paste(s, cursor, clip, clip_n, &first);
  edit_end();
  anchor = first, cursor = first + (n > 0 ? n - 1 : 0), clamp_sel(), var_kind = -1;
  say_n(n, " case(s) collee(s)");
}

/* ---- SAVE : sauvegarde rapide ; SEL tenu + SAVE : tout remettre a zero (SAVE confirme, SEL annule) */
static void reset_all(void) {
  song_t *s = edit_begin(NOHIST);
  song_init(s);
  song_fit(s); /* 4 mesures vides */
  gpt_default(&gpt);
  key_index = 0, key_frozen = 0;
  edit_end();
  hist_clear();
  cursor = anchor = 0, mem_cur = -1, song_dirty = 0, son_elem = 0, var_kind = -1;
  for (int i = 0; i < NB_PAGES; i++) pidx[i] = 0;
}
static void handle_save_button(void) {
  if (reset_pending) {
    if (button_pressed(BTN_SAVE)) {
      reset_pending = 0;
      if (playing) request(RQ_STOP, 0, 0, 0, 0);
      reset_all();
      say("tout remis a zero");
    } else if (button_pressed(BTN_SEL)) {
      reset_pending = 0;
      say("annule");
    }
    dirty = 1;
    return;
  }
  if (!button_pressed(BTN_SAVE)) return;
  if (button_held(BTN_SEL)) {
    reset_pending = 1;
    say("SAVE: tout a 0  SEL: annuler");
    msg_until = millis() + 600000u; /* reste affiche jusqu'a la reponse */
  } else if (page == PAGE_SAVE) { /* v0.21 : sur SAUVEGARDE, SAVE sauve dans la memoire choisie, sans validation */
    save_to(mem_sel);
  } else if (mem_cur < 0) {
    page = PAGE_SAVE;
    say("choisir une memoire, SAVE");
  } else {
    save_to(mem_cur);
  }
  dirty = 1;
}

/* v0.18 : OCT- / OCT+ seuls = octave du clavier (pages SON : octave de l'instrument) ;
 * SEL + OCT- / OCT+ : court = couper / coller (HARMONIE, CHORDGPT), long (1/2 s) = annuler / retablir */
static void handle_common(void) {
  static uint32_t down[2];
  static uint8_t fired[2], with_sel[2];
  static const int B[2] = {BTN_OCT_DOWN, BTN_OCT_UP};
  for (int k = 0; k < 2; k++) {
    if (button_pressed(B[k])) {
      down[k] = millis(), fired[k] = 0, with_sel[k] = (uint8_t)(button_held(BTN_SEL) != 0);
      if (with_sel[k]) {
        sel_turned = 1; /* SEL relache ensuite ne resserre pas la selection */
      } else if (page == PAGE_SON || page == PAGE_ENV || page == PAGE_FILT) {
        c_octave(k ? 1 : -1), dirty = 1;
      } else {
        char b[24], d[4];
        kb_oct = clampi(kb_oct + (k ? 1 : -1), -3, 3);
        cp_strcpy(b, "clavier : octave ", sizeof b);
        if (kb_oct > 0) cp_strcat(b, "+", sizeof b);
        cp_itoa(kb_oct, d), cp_strcat(b, d, sizeof b);
        say(b);
        if (hm_page()) hm_header();
        else dirty = 1;
      }
    }
    if (!with_sel[k]) continue;
    if (button_held(B[k]) && !fired[k] && (int32_t)(millis() - down[k]) >= 500) fired[k] = 1, undo_redo(k), dirty = 1;
    if (button_released(B[k]) && !fired[k]) {
      if (page_has_grid())
        k ? paste_sel() : cut_sel(), dirty = 1;
      else
        say("couper / coller : HARMONIE, CHORDGPT");
    }
  }
  handle_save_button();
}

/* ======================================================================== demarrage et boucle */
static void demo_song(song_t *s) {
  /* C Am F G7 / Cmaj7 Am7 Dm7 G7 / Em Am F F6 / C G Am G */
  static const int8_t DEG[16][2] = {{0, 0}, {9, 0}, {5, 0}, {7, 1}, {0, 1}, {9, 1}, {2, 1}, {7, 1},
                                    {4, 0}, {9, 0}, {5, 0}, {5, 5}, {0, 0}, {7, 0}, {9, 0}, {7, 0}};
  song_init(s);
  s->tempo = 100, s->bars = 16, s->nslots = 16;
  for (int i = 0; i < 16; i++) {
    slot_set(&s->slots[i], 0, 4);
    dg_build(0, 0, DEG[i][0], DEG[i][1], &s->slots[i].chord);
  }
  s->euclid.hits = 5, s->euclid.accents = 2, s->euclid.ghosts = 2;
  s->arp.on = 1, s->arp.motif = 13, s->arp.bass = 4, s->arp.octaves = 2;
  s->metronome = 0;
  song_fit(s);
}

static uint32_t splash_until; /* v0.24 : l'ecran de demarrage reste jusque-la (ou au premier bouton) */
static void splash(void) {
  static const uint16_t C[4] = {RGB(100, 160, 255), RGB(90, 215, 150), RGB(245, 140, 70), RGB(255, 176, 32)};
  hm_rect(0, 0, SCREEN_W, SCREEN_H, C_FOND);
  for (int i = 0; i < 4; i++) /* quatre arcs, les couleurs des instruments : un accord qui s'ouvre */
    cr_arc(120 * 16, 80 * 16, (38 + i * 12) * 16, 6 * 16, (uint32_t)(40000 + i * 9000), 36000u, 1, 0, 0, C[i]);
  hm_chord(120, 92, "Cm7", 30, C_TEXTE, HM_C);
  hm_text(120, 196, "HARMODIN", 26, C_TEXTE, HM_C);
  hm_small(120, 208, "FM1  -  v0.34", C_GRIS, C_FOND, HM_C);
  hm_touch(0, SCREEN_H);
}
void setup(void) {
  hm_init(); /* v0.18 : la couche graphique de ChoralRoot dessine dans l'ecran de foma */
  synth_init();
  gpt_default(&gpt);
  demo_song(&songs[0]);
  play = 0;
  engine_init(&en, &songs[0]);
  rerender();
  if (store_init() == 0) { /* les reglages MIDI, puis le dernier morceau sauve */
    const uint8_t *p = store_prefs();
    if (p[MP_MAGIC] == 'M')
      for (int i = 0; i < MP_N; i++) mp[i] = p[i];
    if (store_last() >= 0) load_mem(store_last()), mem_sel = store_last();
  }
  hm_lang = mp[MP_LANG] ? 1 : 0;
  apply_midi();
#if FOMA_USB_AUDIO
  usb_audio_mode(usba_mode(), millis()); /* v0.37 : le commutateur garde */
#endif
  song_dirty = 0;
  led_backlight(1);
  dirty = 1;
  splash(), splash_until = millis() + 1800u; /* v0.24 */
}

/* ---- v0.37 : l'export / l'import des sauvegardes (page web harmodin-sauvegardes.html, en SysEx par l'USB) :
 *   0x40 INFO                     -> "HMD1", version, puis par memoire : octets, cases, tempo (2 octets chacun)
 *   0x41 LIRE  [sorte, n, off2]   -> [sorte, n, off2, total2, <= 256 octets]  (sorte 0 : memoire 0-7, 1 : son U1-U16)
 *   0x42 ECRIRE [sorte, n, off2, total2, donnees] -> [sorte, n, off2, etat]  (etat 0 ok, 1 pas la place, 2 refuse)
 *   0x43 GARDER                   -> [etat]  (ecrit la flash : 0 ok, 2 lecture en cours, 3 erreur)
 * L'import change l'image en RAM ; rien n'est en flash avant GARDER (lecture arretee : ~150 ms de son coupe). */
#define HM_V_MAJOR 0
#define HM_V_MINOR 38
static void put16b(uint8_t *p, int v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8); }
void app_frame(uint32_t cmd, const uint8_t *b, uint32_t n) {
  static uint8_t ubuf[155];
  uint8_t o[6 + 256];
  if (cmd == 0x40) {
    o[0] = 'H', o[1] = 'M', o[2] = 'D', o[3] = '1', o[4] = HM_V_MAJOR, o[5] = HM_V_MINOR;
    uint8_t r[6 + 6 * STORE_SLOTS];
    for (int i = 0; i < 6; i++) r[i] = o[i];
    for (int k = 0; k < STORE_SLOTS; k++) {
      int ns = 0, tp = 0;
      if (store_peek(k, &ns, &tp) != 0) ns = tp = 0;
      put16b(r + 6 + 6 * k, store_used(k)), put16b(r + 8 + 6 * k, ns), put16b(r + 10 + 6 * k, tp);
    }
    app_reply(0x40, r, sizeof r);
  } else if (cmd == 0x41 && n >= 4) {
    int kind = b[0], k = b[1], off = b[2] | b[3] << 8, tot = 0, c;
    const uint8_t *src = 0;
    if (kind == 0 && k < STORE_SLOTS) src = store_raw(k, &tot);
    else if (kind == 1 && k < STORE_USER && (src = store_user(k)) != 0) tot = 155;
    c = tot - off;
    c = c < 0 ? 0 : c > 256 ? 256 : c;
    o[0] = (uint8_t)kind, o[1] = (uint8_t)k, put16b(o + 2, off), put16b(o + 4, tot);
    for (int i = 0; i < c; i++) o[6 + i] = src[off + i];
    app_reply(0x41, o, 6u + (uint32_t)c);
  } else if (cmd == 0x42 && n >= 6) {
    int kind = b[0], k = b[1], off = b[2] | b[3] << 8, tot = b[4] | b[5] << 8, c = (int)n - 6, st = 2;
    if (kind == 0 && k < STORE_SLOTS) {
      st = off == 0 && store_raw_begin(k, tot) != 0 ? 1 : 0;
      if (!st) st = store_raw_write(k, off, b + 6, c) == 0 ? 0 : 2;
      if (!st && off + c >= tot) {
        st = store_raw_check(k) == 0 ? 0 : 2;
        if (k == mem_cur) mem_cur = -1; /* (le morceau en cours n'est plus celui de la memoire) */
      }
    } else if (kind == 1 && k < STORE_USER && (tot == 0 || tot == 155) && off + c <= 155) {
      for (int i = 0; i < c; i++) ubuf[off + i] = b[6 + i];
      if (off + c >= tot) store_user_put(k, tot ? ubuf : 0);
      st = 0;
    }
    o[0] = (uint8_t)kind, o[1] = (uint8_t)k, put16b(o + 2, off), o[4] = (uint8_t)st;
    app_reply(0x42, o, 5);
  } else if (cmd == 0x43) {
    o[0] = playing ? 2 : store_commit() == 0 ? 0 : 3;
    if (!o[0]) say("sauvegardes recues");
    app_reply(0x43, o, 1);
  }
}

/* entree MIDI : les notes jouent le son des accords et comptent comme des touches tenues (REC) */
static int shown_midi;
static void midi_input(void) {
  uint8_t st, d1, d2;
  midi_new = 0;
  for (int i = 0; i < 32 && midi_read(&st, &d1, &d2); i++) {
    int type = st & 0xF0, ch = (st & 15) + 1, note = d1 & 127;
    if (!mp[MP_IN] || (mp[MP_IN] != MIDI_IN_ALL && ch != mp[MP_IN])) continue;
    if (type == 0x90 && d2) {
      midi_held[note >> 5] |= 1u << (note & 31), midi_new = 1;
      if (mp[MP_LOCAL]) request(RQ_NOTE, ST_CHORD, note, d2, 60000);
    } else if (type == 0x80 || type == 0x90) {
      midi_held[note >> 5] &= ~(1u << (note & 31));
      request(RQ_RELEASE, ST_CHORD, note, 0, 0);
    } else if (type == 0xB0 && (d1 == 123 || d1 == 120)) { /* toutes les notes coupees */
      for (int k = 0; k < 4; k++) midi_held[k] = 0;
    }
  }
}

void loop(void) {
  int old = page;
  if (splash_until) { /* v0.24 */
    int any = 0;
    for (int b = 0; b < BTN_COUNT; b++) any |= button_pressed(b);
    if (!any && (int32_t)(millis() - splash_until) < 0) return;
    splash_until = 0, dirty = 1;
    hm_rect(0, 0, SCREEN_W, SCREEN_H, C_FOND), hm_touch(0, SCREEN_H);
  }
  bt_service(); /* v0.27 */
  if (usba_pend >= 0) { /* v0.37 : le commutateur audio USB */
    if (usba_pend == usba_mode()) {
      usba_pend = -1, dirty = 1;
    } else if (usba_pend == 3) { /* entree + sortie : SEL sur la ligne valide ; quitter la page annule */
      if (page != PAGE_MIDI) usba_pend = -1;
      else if (pidx[PAGE_MIDI] == USBA_ROW && button_pressed(BTN_SEL)) usba_apply(3), usba_pend = -1, dirty = 1;
    } else if (millis() - usba_t > 1200u || page != PAGE_MIDI) {
      usba_apply(usba_pend), usba_pend = -1, dirty = 1;
    }
  }
  { /* v0.24 : la batterie a change : l'en-tete */
    static int shown_batt = -2;
    int lv = battery_level();
    if (lv != shown_batt) {
      shown_batt = lv;
      if (hm_page()) hm_header();
    }
  }
  for (int k = 0; k < KEY_COUNT; k++) /* v0.18 : la note de chaque touche est prise a l'appui, avec l'octave du clavier */
    if (key_pressed(k)) key_note[k] = (uint8_t)(KEY_FIRST_NOTE + k + 12 * kb_oct);
  /* v0.19 : GLO = CHORDGPT, SEQ = SEQ ; sur sa page, un nouvel appui bascule entre ses 2 parties */
  if (button_pressed(BTN_GLO)) {
    if (page == PAGE_CHORD) focus_set ^= (uint8_t)(1 << PAGE_CHORD), dirty = 1;
    page = PAGE_CHORD;
  }
  if (button_pressed(BTN_SEQ)) {
    if (page == PAGE_SEQ) focus_set ^= (uint8_t)(1 << PAGE_SEQ), dirty = 1;
    page = PAGE_SEQ;
  }
  if (button_pressed(BTN_ARP)) page = PAGE_ARP;
  if (button_pressed(BTN_HOME)) /* v0.19 : HARMONIE (a la place de l'ACCUEIL), REGLAGES, SAUVEGARDE, MIDI en appuis successifs */
    page = page == PAGE_HARMO ? PAGE_HOME : page == PAGE_HOME ? PAGE_SAVE : page == PAGE_SAVE ? PAGE_MIDI : PAGE_HARMO;
  if (button_pressed(BTN_ENV)) { /* v0.20 : enveloppe accords, arpege, basse, puis enveloppe de filtre accords, arpege, basse */
    if (page == PAGE_SON)
      env_sub = (env_sub + 1) % 6;
    else
      env_sub = (env_sub >= 3 ? 3 : 0) + son_elem; /* on arrive sur l'instrument en cours */
    son_elem = env_sub % 3, page = PAGE_SON, dirty = 1;
  }
  if (button_pressed(BTN_EDIT)) { /* v0.21 : les reglages de l'instrument (les effets ont tout sur la page FX) */
    if (page == PAGE_ENV) son_elem = (son_elem + 1) % 3, dirty = 1; /* v0.20 : accords, arpege, basse */
    else page = PAGE_ENV;
  }
  if (button_pressed(BTN_LFO)) /* LFO, ENV. MODULATION, DESTINATIONS en appuis successifs */
    page = page == PAGE_LFO ? PAGE_MENV : page == PAGE_MENV ? PAGE_MDEST : PAGE_LFO;
  if (button_pressed(BTN_FX)) {
    if (button_held(BTN_SEL)) { /* v0.25 : SEL + FX = PUNCH IN */
      page = PAGE_PUNCH, sel_turned = 1, dirty = 1;
    } else { /* 1er appui : FX ; puis l'effet suivant */
      if (page == PAGE_FX) fx_sel = (fx_sel + 1) % FX_PAGES, pidx[PAGE_FX] = 0;
      page = PAGE_FX, dirty = 1;
    }
  }
  if (page != old) {
    var_kind = -1, confirm_act = -1, dirty = 1;
    if (old == PAGE_PUNCH) punch_off(); /* v0.25 : on quitte PUNCH IN : les effets s'arretent */
    if (prefs_dirty && !playing) { /* gardes en quittant la page (v0.27 : n'importe laquelle, le clavier se change sur HARMONIE) */
      for (int i = 0; i < MP_N; i++) store_prefs()[i] = mp[i];
      if (store_commit() == 0) prefs_dirty = 0;
    }
  }
  if (ext_clock && !mp[MP_CLOCK]) clock_tempo((uint32_t)cur_song()->tempo * 100u);
  if (button_pressed(BTN_PLAY)) {
    if (!playing) { /* SEL tenu : la selection seulement, en boucle */
      const song_t *cs = cur_song();
      loop_on = (uint8_t)(button_held(BTN_SEL) != 0);
      if (loop_on) sel_turned = 1; /* v0.18 : SEL relache ensuite ne resserre pas la selection */
      loop_a = (uint32_t)song_start_of(cs, sel_lo()) * PPQN, loop_b = (uint32_t)song_start_of(cs, sel_hi() + 1) * PPQN;
      if (loop_b <= loop_a) loop_on = 0;
    }
    if (ext_clock)
      playing ? clock_stop() : clock_start();
    else
      request(playing ? RQ_STOP : RQ_START, 0, 0, 0, 0);
    if (playing) rec_armed = 0, take_slot = -1;
    say(playing ? "arret" : mp[MP_CLOCK] && clock_bpm() < 100 ? "attente horloge" : loop_on ? "lecture de la selection" : "lecture");
  }
  midi_input();
  led_button(BTN_PLAY, playing);
  led_button(BTN_OCT_DOWN, kb_oct < 0); /* v0.18 : l'octave du clavier */
  led_button(BTN_OCT_UP, kb_oct > 0);
  led_button(BTN_REC, rec_armed && (millis() / 250) % 2);
  if (rec_armed && playing) live_record();

  handle_page();
  handle_knobs();
  handle_common();

  kb_update(); /* v0.23 : le clavier joue le son des accords (et sort en MIDI), selon le mode */
  if (page == PAGE_PUNCH && ((perf_act | perf_held) != pk_shown || pn_held != pn_shown) && !dirty) hm_punch_map(); /* v0.25 */
  if (page == PAGE_PUNCH && (int)(millis() / 1000 % 2) != shown_midi && !dirty && !(msg[0] && (int32_t)(millis() - msg_until) < 0))
    shown_midi = (int)(millis() / 1000 % 2), hm_draw_footer(); /* v0.26 : la charge du son, chaque seconde */
  if (page == PAGE_MIDI && (int)(millis() / 500 % 2) != shown_midi) shown_midi = (int)(millis() / 500 % 2), draw_midi_state();
  if (page == PAGE_HOME && (int)(millis() / 1000 % 2) != shown_midi) shown_midi = (int)(millis() / 1000 % 2), draw_load();

  if (key_frozen && (int32_t)(millis() - key_frozen_until) >= 0) key_frozen = 0, rerender(), dirty = 1;
  if (msg[0] && (int32_t)(millis() - msg_until) >= 0) msg[0] = 0, msg_dirty = 1;
  if (msg_dirty && !dirty) { /* v0.18 : un message seul ne redessine que le bas (HARMONIE, CHORDGPT) */
    if (hm_page())
      hm_draw_footer();
    else
      dirty = 1;
  }
  msg_dirty = 0;
  if (dirty) {
    draw_all();
    dirty = 0;
    shown_slot = shown_step = shown_beat = -2;
  }
  draw_playhead();
}
