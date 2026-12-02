/* Compodin FM1 - ChordGPT v2 : moteur de style "hybride".
 *   MOUVEMENT : quel accord vient apres, appris sur le corpus (matrices de ChordGPT mini), contraste par style ;
 *   IDIOME    : comment habiller l'accord (tables ecrites a la main par style) ;
 *   CARACTERE : 21 crans, -10 (idiome au maximum) ... 0 (sans style) ... +10 (le plus improbable).
 * Traduction de style_engine.py et generate.py. Entiers seulement (logarithmes en virgule fixe).
 * Calcul fait dans loop() (pas pendant le son). */
#ifndef CP_GPT_H
#define CP_GPT_H
#include "cp_song.h"

#define GPT_STYLES 9
#define GPT_LEVELS 10

typedef struct {
  uint8_t style;     /* 0 pop (par defaut) ... 8 musique de film */
  int8_t level;      /* Caractere : -10 ... +10 */
  uint8_t tonic, minor, use_scale;
} gpt_t;

extern const char *const GPT_STYLE_NAMES[GPT_STYLES];

void gpt_default(gpt_t *g);
void gpt_level_label(int level, char *out, int size);   /* "sans style", "idiome 3", "improb. 5" */

/* hasard de ChordGPT : xorshift ; graine quelconque */
typedef uint32_t gpt_rng_t;

/* GENERER : nouvel accord qui suit prev (ou la tonique si prev = 0 ou vide) */
void gpt_next_chord(const chord_t *prev, const gpt_t *g, gpt_rng_t *rng, chord_t *out);

/* TRANSFORMER : variante n de la suite de cases (0 = original), chaque accord enchaine avec le precedent.
 * prev / nxt : accords avant et apres la selection (ou 0). Renvoie le nombre de cases (= n). */
int gpt_transform(const slot_t *in, int n, const gpt_t *g, int variant, const chord_t *prev, const chord_t *nxt, slot_t *out);

/* dans la grille : nouvelles propositions dans les cases lo..hi (les accords presents sont remplaces) */
int gpt_propose(song_t *s, int lo, int hi, const gpt_t *g, gpt_rng_t *rng);
/* remplit les cases vides (une suite ChordGPT), sans toucher aux cases pleines */
int gpt_fill_empties(song_t *s, const gpt_t *g, gpt_rng_t *rng);

/* ---- exposes pour les tests croises */
enum { V_OPEN, V_SHELL, V_DROP2, V_ROOTLESS, V_CLUSTER, V_QUARTAL, V_STAB, V_WIDE, V_CLOSE, V_GENTLE, NB_VTYPES };
int gpt_shape(int quality, int vtype, int *rel);   /* disposition, renvoie le nombre de notes */
void gpt_place(int root_pc, const int *rel, int n, int tnum, int tden, const chord_t *prev, chord_t *out);
void gpt_gentle(const chord_t *notes, const chord_t *prev, gpt_rng_t *rng, chord_t *out);
void gpt_movement(int prev_q, const gpt_t *g, int level, uint32_t *out); /* 180 probabilites x 2^24 */
int gpt_diatonic_family(int root, const gpt_t *g);  /* 0 maj 1 min 5 dim 6 aug, -1 hors gamme */

#endif
