/* Compodin FM1 - le rendu en direct (COULEUR) : la facon de JOUER les accords de la grille,
 * sans modifier la grille. Densite (doublures ou couleurs) et Variation, case par case.
 * Traduction de render.py, des voicings de ChordGPT mini (cgm/chords.py) et de voices.py.
 * Le calcul est lourd : il se fait dans loop(), apres chaque modification (render_song),
 * jamais pendant le son. Entiers seulement. */
#ifndef CP_RENDER_H
#define CP_RENDER_H
#include "cp_song.h"

/* calcule s->rendered[] (et s->render_active) ; ne recalcule que les cases dont les entrees ont change */
void render_song(song_t *s);

/* notes a jouer pour la case idx au declenchement `hit` (Variation comprise) */
const chord_t *render_voicing(const song_t *s, int idx, uint32_t hit);

/* reglages de la selection (cases pleines seulement) ; renvoient le nombre de cases touchees */
int render_set_density(song_t *s, int lo, int hi, int step);   /* 0 .. 24 */
int render_set_variation(song_t *s, int lo, int hi, int v);    /* -10 .. +10 */
void render_step_label(int step, char *out, int size);          /* "ecrite", "3 doubl.", "3 coul." */
void render_variation_label(int v, char *out, int size);

/* voix max (voices.py) : garde fondamentale, tierce, 7e, couleurs... ; n <= 0 = toutes */
void voices_limit(chord_t *c, int n);

/* accord de ChordGPT mini le plus proche : fondamentale et qualite (0 maj 1 min 2 7 3 maj7 4 min7 5 6 6 min6
 * 7 9 8 sus4 9 sus2 10 7sus4 11 m7b5 12 dim 13 dim7 14 aug) */
void cgm_identify(const chord_t *c, int *root, int *q);

/* un voicing a une densite donnee (expose pour les tests) */
void render_voice_one(const chord_t *notes, int density, int couleurs, const chord_t *prev, unsigned scale, chord_t *out);

#endif
