/* Compodin FM1 - edition de la grille, variations, annuler / retablir.
 * Traduction de editing.py, variations.py et history.py. Entiers seulement.
 * lo..hi = cases selectionnees (bloc contigu). */
#ifndef CP_EDIT_H
#define CP_EDIT_H
#include "cp_song.h"

/* ---- edition (editing.py) */
int edit_clear(song_t *s, int lo, int hi);                      /* vide les cases ; 0 si deja vides */
void edit_clear_all(song_t *s);
int edit_write_chord(song_t *s, int lo, int hi, const chord_t *c);
/* duree des cases selectionnees sans changer la longueur de la grille ; 0 = fin de grille, rien fait */
int edit_set_length(song_t *s, int lo, int hi, int delta);
int edit_copy(const song_t *s, int lo, int hi, slot_t *clip);   /* renvoie le nombre de cases copiees */
/* colle a partir du debut de la case `at` (comme un DAW) ; *first = 1re case collee ; renvoie le nombre */
int edit_paste(song_t *s, int at, const slot_t *clip, int n, int *first);
void edit_replace_range(song_t *s, int lo, int count, const slot_t *repl, int n);
/* supprime les cases (les suivantes avancent ; la fin de grille est completee par du vide) */
int edit_delete(song_t *s, int lo, int hi);
/* deplace la selection de d temps (+-1) : la case voisine raccourcit, la place laissee devient vide.
 * *lo / *hi suivent la selection ; 0 si impossible (bord de grille) */
int edit_move(song_t *s, int *lo, int *hi, int d);

/* ---- variations (variations.py), toujours calculees depuis l'ORIGINAL ; renvoient le nombre de cases */
#define VAR_SPAN 32
int var_nudge(const slot_t *in, int n, int k, slot_t *out);     /* decale de k temps en bouclant */
int var_mix(const slot_t *in, int n, int v, slot_t *out);       /* rotations puis melanges */
int var_revoice(const slot_t *in, int n, int v, const chord_t *prev, slot_t *out);
/* encodeur NUDGE : < 0 decalage, > 0 melange ; encodeur REVOICE : variante |value| */
int var_apply(int revoice, const slot_t *in, int n, int value, const chord_t *prev, slot_t *out);

/* ---- annuler / retablir (history.py) : photos de la grille (cases, longueur, mesure, SEQ) */
void hist_push(const song_t *s, int key, uint32_t now_ms); /* AVANT de modifier ; key + temps regroupent les crans */
int hist_undo(song_t *s);
int hist_redo(song_t *s);
int hist_count(void);
void hist_clear(void);                                     /* nouveau morceau : plus rien a annuler */

#endif
