/* Compodin FM1 - le morceau : grille harmonique, sequenceur euclidien, arpege et basse.
 * Traduction de song.py, euclid.py et des reglages de arp.py. Entiers seulement. */
#ifndef CP_SONG_H
#define CP_SONG_H
#include "cp_chords.h"

#define PPQN 96          /* tics par noire */
#define MAX_BARS 32
#define MAX_SLOTS 128    /* cases au plus dans la grille */
#define EU_MAX_STEPS 32

/* ---- sequenceur euclidien (euclid.py) */
enum { RES_1_32, RES_1_16, RES_1_8T, RES_1_8, RES_1_4T, RES_1_4, RES_1_2, RES_1_1, NB_RES };
extern const char *const RES_NAMES[NB_RES];
extern const uint16_t RES_TICKS[NB_RES];
enum { RESET_GRID, RESET_BAR, RESET_CHORD, RESET_FREE };
#define GHOST_VELOCITY 50
#define NB_HUMAN 5

typedef struct {
  uint8_t steps, hits, rotation, accents;
  uint8_t resolution;   /* RES_... */
  uint8_t reset;        /* RESET_... */
  uint16_t gate_cs;     /* duree de la note en centiemes de seconde (10 a 500) */
  uint8_t legato;       /* 1 : la note dure jusqu'au prochain declenchement */
  uint8_t ghosts;       /* coups fantomes */
  uint8_t humanize;     /* 0 coupee ... 4 tres forte */
  int8_t edits[EU_MAX_STEPS]; /* retouches pas par pas : -1 aucune, sinon 0 vide 1 fantome 2 coup 3 accent */
} euclid_t;

void eu_default(euclid_t *e);
void eu_clamp(euclid_t *e);
void eu_pattern(int steps, int hits, int rotation, uint8_t *out);
void eu_base_levels(const euclid_t *e, uint8_t *out);
void eu_levels(const euclid_t *e, uint8_t *out);     /* intensites jouees : 0 vide 1 fantome 2 coup 3 accent */
void eu_set_level(euclid_t *e, int i, int v);
int eu_step_ticks(const euclid_t *e);

/* ---- arpege et basse (reglages de arp.py) */
enum { ARES_1_32, ARES_1_16T, ARES_1_16, ARES_1_8T, ARES_1_8, ARES_1_4T, ARES_1_4, NB_ARES };
extern const char *const ARES_NAMES[NB_ARES];
extern const uint8_t ARES_TICKS[NB_ARES];
enum { DIR_UP, DIR_DOWN, DIR_UPDOWN, DIR_DOWNUP, DIR_RANDOM, DIR_PLAYED, DIR_GROUPS3, DIR_SKIP, DIR_THUMB,
       DIR_CONVERGE, DIR_DIVERGE, NB_DIRS };
extern const char *const DIR_NAMES[NB_DIRS];
enum { SRC_CHORD, SRC_SCALE, SRC_FREE };
enum { ITV_MIX, ITV_3, ITV_4, ITV_5 };
#define NB_MOTIFS 24
#define NB_BASS_MOTIFS 16
#define BASS_COUNT_MAX 8
#define BASS_MAX (BASS_COUNT_MAX + NB_BASS_MOTIFS)
extern const char *const MOTIFS[NB_MOTIFS][2];      /* nom, motif */
extern const char *const BASS_MOTIFS[NB_BASS_MOTIFS][2];

typedef struct {
  uint8_t on, motif, source, direction, resolution;
  uint8_t octaves;        /* 1 a 4 */
  int8_t interval_prob;   /* -100..+100 */
  uint8_t interval_type;  /* ITV_... */
  uint8_t bass;           /* 0 coupee, 1-8 temps forts, puis motifs */
  uint8_t gate_pct;       /* duree d'une note en % du pas (10 a 100) */
  uint8_t swing_pct;      /* 0 a 50 */
  uint8_t volume;         /* 0 a 100 */
  uint8_t retrig, hold;
} arp_t;

void arp_default(arp_t *a);
void arp_clamp(arp_t *a);

/* ---- le son (cp_synth.c) : reglages du morceau */
enum { WAVE_SINE, WAVE_TRI, WAVE_SQUARE, WAVE_SAW, NB_WAVES };
#define NB_FM_RATIOS 7
typedef struct {
  uint8_t cutoff, reso;      /* filtre passe-bas : 0-100 (cutoff 100 = ouvert) */
  uint8_t mod;               /* profondeur de la modulation (LFO, vibrato pour l'instant) 0-100 */
  uint8_t send;              /* envoi vers l'effet (echo pour l'instant) 0-100 */
  uint8_t fm_ratio;          /* accords : rapport modulateur / porteuse (indice dans FM_RATIOS) */
  uint8_t fm_index;          /* accords : brillance 0-100 */
  uint8_t fm_decay;          /* accords : declin de la brillance 0-100 */
  uint8_t wave[3];           /* forme d'onde arpege et basse ([1], [2]) */
  /* enveloppe d'amplitude par element (0 accords, 1 arpege, 2 basse) ; temps 0-100 = 10 ms ... ~6 s */
  uint8_t attack[3], decay[3], sustain[3], release[3]; /* sustain : maintien en % */
  /* effets (page FX) ; *_on = elements envoyes : 1 accords, 2 arpege, 4 basse (7 tout) */
  uint8_t echo_time, echo_fb, echo_tone, echo_on; /* temps (ECHO_TIMES), retour %, tonalite 0-100 */
  uint8_t cho_mix, cho_rate, cho_depth, cho_on;   /* chorus : quantite, vitesse, profondeur 0-100 */
  uint8_t drv_amt, drv_level, drv_on;             /* saturation : quantite 0-100, niveau (50 = egal) */
  /* moteur par element : ENG_OWN (FM 2 operateurs pour les accords, oscillateur pour arpege et basse) ou ENG_DX7
   * (un son de la banque DX7, patch[] = son) ; dx_env : bit par element, 1 = nos Attaque/Declin/Maintien/Relache
   * s'ajoutent a l'enveloppe du son DX7 */
  uint8_t engine[3], patch[3], dx_env;
  uint8_t dx_voices; /* voix DX7 des accords, 2-8 (0 : 8) */
  /* retouches du son DX7 par element (page RETOUCHE) : decalages, 0 = le son tel quel ;
   * e_fb / e_alg : 255 = ceux du son */
  int8_t e_bright[3], e_atk[3], e_dec[3], e_rel[3];
  uint8_t e_fb[3], e_alg[3];
  /* v0.14 : filtre de chaque instrument (KNOB1 / KNOB2 = cutoff / resonance communs, ici les decalages) */
  uint8_t f_type[3];            /* 0 coupe, 1 passe-bas, 2 passe-haut, 3 passe-bande */
  int8_t f_cut[3], f_res[3];    /* decalages -50..+50 */
  int8_t f_env[3];              /* enveloppe de filtre : quantite -100..+100 (repart a chaque note) */
  uint8_t f_att[3], f_dec[3];   /* ses temps 0-100 */
  uint8_t f_kt[3];              /* suivi du clavier 0-100 % */
  uint8_t mod_on;               /* instruments qui recoivent la Modulation (KNOB3) : bit par instrument */
  /* departs (table de mixage) : quantite par instrument, x KNOB4 (Send) */
  uint8_t s_echo[3], s_rev[3];
  uint8_t echo_pre, rev_pre;    /* 1 : le depart est pris avant le filtre */
  uint8_t rev_mix, rev_size, rev_tone, echo_rev; /* reverbe : retour, taille, tonalite ; echo -> reverbe */
  /* v0.15 : jeu mono et glide par instrument (le glide du DX7 ne marche qu'en mono) */
  uint8_t mono, glide_leg;      /* bit par instrument : mono ; glide seulement en legato */
  uint8_t glide[3];             /* 0 = coupe, 1-100 = temps (x 10 ms) */
  /* modulation : un LFO commun et une enveloppe de modulation par instrument (relancee a chaque note) ;
   * elles agissent sur la hauteur et le cutoff des instruments de mod_on ; KNOB3 (mod) = profondeur du LFO */
  uint8_t lfo_wave, lfo_rate, lfo_sync; /* forme, vitesse 0-100 (0,1-20 Hz), synchro tempo (0 = libre) */
  uint8_t me_att, me_dec, me_sus, me_rel;
  uint8_t lfo_pitch;            /* 0-100 (100 = +-1 octave) */
  int8_t lfo_cut, env_pitch, env_cut; /* -100..+100 */
  uint8_t dx_wheel;             /* 1 : KNOB3 sert aussi de molette de modulation des sons DX7 */
  uint8_t k3_dest;              /* Harmodin v0.20 : KNOB3 sur la page EDIT : 0 quantite d'env. de filtre de l'instrument,
                                 * 1 profondeur du LFO, 2 LFO -> cutoff, 3 LFO -> hauteur (a la fin : sauvegardes compatibles) */
  int8_t e_sus[3];              /* Harmodin v0.28 : retouche du maintien (niveau L3 des porteurs), a la fin aussi */
} sound_t;
enum { ENG_OWN, ENG_DX7 };
#define NB_ECHO_TIMES 6

/* ---- le morceau */
typedef struct {
  chord_t chord;          /* chord.n == 0 : case vide */
  uint8_t beats;          /* duree en temps */
  uint8_t dens;           /* COULEUR : densite 0 (ecrite) .. 24 (cran ; impair = doublures, pair = couleurs) */
  int8_t var;             /* Variation -10 (densite 100 %) .. 0 (ecrite) .. +10 (densites au hasard 100 %) */
} slot_t;

#define VAR_MAX 10
#define DENS_STEPS 24
#define ALT_COUNT 3       /* voicings de secours pour la Variation "au hasard" */

/* ce que le rendu (densite) a calcule pour une case : rempli par render_song (cp_render.c) */
typedef struct {
  chord_t voiced;               /* notes jouees normalement */
  chord_t alt[ALT_COUNT];       /* voicings a d'autres densites (Variation > 0) */
  uint8_t alt_n;
  uint32_t sig;                 /* empreinte des entrees : evite de tout recalculer */
} rendered_t;

#define PK_N 24 /* touches d'effet du PUNCH IN */
void punch_default(uint8_t *type, int8_t *val);
typedef struct {
  uint16_t tempo;         /* BPM */
  uint8_t beats_per_bar;  /* mesure x/4 */
  uint8_t bars;           /* longueur de la grille en mesures */
  uint16_t nslots;
  slot_t slots[MAX_SLOTS];
  euclid_t euclid;
  arp_t arp;
  uint8_t chord_volume, bass_volume, volume; /* 0 a 100 */
  int8_t oct_chord, oct_arp, oct_bass;       /* -2 a +2 octaves */
  sound_t sound;
  uint8_t metronome;
  uint8_t voices[3];        /* voix max : accords, arpege, basse (0 = illimite) */
  /* rendu (densite) : calcule apres chaque modification, avant que l'horloge voie le morceau */
  uint8_t key_tonic, key_minor;  /* Gamme utilisee pour le rendu */
  uint8_t render_active;         /* au moins une case a une couleur */
  /* Harmodin v0.31 : PUNCH IN, l'effet de chaque touche (PT_* de hm_perf.h, 0 = aucun) et sa valeur */
  uint8_t pk_type[PK_N];
  int8_t pk_val[PK_N];
  rendered_t rendered[MAX_SLOTS];
} song_t;

typedef struct {
  uint16_t index, start, length; /* case, debut et longueur en temps */
} layout_t;



void song_init(song_t *s);
void slot_set(slot_t *x, const chord_t *c, int beats); /* case sans couleur */
int slot_plain(const slot_t *x);
int song_grid_beats(const song_t *s);
int song_layout(const song_t *s, layout_t *out); /* renvoie le nombre de cases qui tiennent */
int song_fit(song_t *s);                          /* la longueur commande : 1 si quelque chose a change */
void song_set_beats_per_bar(song_t *s, int n);
void song_set_bars(song_t *s, int bars);
int song_start_of(const song_t *s, int i);
void song_detect_key(const song_t *s, int *tonic, int *minor);

#endif
