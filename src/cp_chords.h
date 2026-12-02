/* Compodin FM1 - accords : qualites, noms, reconnaissance, construction.
 * Traduction de chords.py (et de degrees.py pour l'ecriture par degre).
 * Aucune dependance : entiers seulement. */
#ifndef CP_CHORDS_H
#define CP_CHORDS_H
#include <stdint.h>

#define CH_MAX 12     /* notes au plus dans un accord (densite 12 : jusqu a 10) */
#define MIN_MIDI 24
#define MAX_MIDI 100

typedef struct {
  uint8_t n;              /* nombre de notes (0 = case vide) */
  uint8_t notes[CH_MAX];  /* notes MIDI, rangees du grave a l'aigu */
} chord_t;

typedef struct {
  const char *suffix;     /* "", "m", "7", "maj7"... */
  uint8_t n;
  uint8_t ivs[6];         /* intervalles en demi-tons depuis la fondamentale */
} quality_t;

extern const quality_t QUALITIES[];
extern const int NB_QUALITIES;
extern const char *const NOTE_NAMES[12];

int cp_mod12(int x);                               /* modulo 12 toujours positif */
void ch_sort(chord_t *c);                          /* range les notes */
int ch_equal(const chord_t *a, const chord_t *b);
int ch_min(const chord_t *c);
int ch_is_minor(int quality);

/* reconnaissance : renvoie 1 et remplit fondamentale (0-11) et qualite (indice), 0 si accord vide */
int ch_recognize(const chord_t *c, int *root, int *quality);
int ch_recognize_exact(const chord_t *c, int *root, int *quality);

void ch_name(const chord_t *c, char *out, int size);       /* "Am7", "C/E" */
void ch_notes_text(const chord_t *c, char *out, int size); /* "A3 C4 E4 G4" */

/* construction et retouches (les fonctions renvoient l'accord inchange si on sort de la tessiture) */
int ch_build(int root_pc, int quality, int base, chord_t *out);
void ch_transpose(chord_t *c, int semitones);
void ch_invert_up(chord_t *c);
void ch_invert_down(chord_t *c);
void ch_with_quality(chord_t *c, int quality);
void ch_next_quality(chord_t *c, int direction);

/* ---- ecriture par degre dans la Gamme (degrees.py) */
#define NB_COLORS 7
extern const char *const COLOR_NAMES[NB_COLORS];
void dg_build(int tonic, int minor, int root, int color, chord_t *out);
void dg_analyse(int tonic, int minor, const chord_t *c, int *root, int *color);
int dg_step(int tonic, int minor, int root, int d, int chromatic);
void dg_label(int tonic, int minor, const chord_t *c, char *out, int size);

/* petites aides de texte (pas de libc sur la puce) */
int cp_strlen(const char *s);
int cp_streq(const char *a, const char *b);
void cp_strcpy(char *dst, const char *src, int size);
void cp_strcat(char *dst, const char *src, int size);
void cp_itoa(int v, char *out);

#endif
