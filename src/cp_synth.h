/* Compodin FM1 - le son interne.
 *   accords : FM a 2 operateurs (un modulateur, une porteuse) : piano electrique, cloches, orgue doux ;
 *   arpege et basse : oscillateurs simples (sinus, triangle, carre, dent de scie) ;
 *   un filtre passe-bas resonant par element (Cutoff, Resonance) ;
 *   une modulation (LFO : vibrato pour l'instant) ; un envoi vers un echo cale sur le tempo (Send).
 * Appele seulement depuis audio(). Entiers seulement. */
#ifndef CP_SYNTH_H
#define CP_SYNTH_H
#include <stdint.h>
#include "cp_song.h"

enum { ST_CHORD, ST_ARP, ST_BASS, NB_STREAMS };

extern const char *const WAVE_NAMES[NB_WAVES];
extern const char *const FM_RATIO_NAMES[NB_FM_RATIOS];

#define SYNTH_DX7_VOICES_CHORD 8 /* voix DX7 par element (12 en tout, comme le firmware d'origine) */
#define SYNTH_DX7_VOICES_OTHER 2
#define NB_LFO_WAVES 5
#define NB_LFO_SYNC 8
extern const char *const LFO_WAVE_NAMES[NB_LFO_WAVES];
extern const char *const LFO_SYNC_NAMES[NB_LFO_SYNC];
int synth_lfo_hz100(int rate);                                 /* vitesse 0-100 -> Hz x 100 */
void synth_lfo_reset(void);                                    /* lecture : le LFO synchro repart au debut */
void synth_init(void);
void synth_sound(const sound_t *snd);                          /* audio() : les reglages en cours (moteur, son DX7) */
const char *synth_patch_name(int i, char *o);                  /* nom du son DX7 i (o : 11 octets) */
int synth_patch_count(void);                                   /* banque + sons retouches (U1-U16) */
int synth_patch_valid(int i);                                  /* 0 : son retouche vide */
void synth_patch_build(int k, const sound_t *snd, uint8_t *out); /* le son de l'element k, retouches comprises (155) */
void synth_bank_changed(void);                                 /* un son retouche a ete sauve : recharger */
int synth_carriers(int alg);                                   /* operateurs porteurs de l'algorithme (bit 0 = OP6) */                                         /* a appeler une fois (setup) */
void synth_note(int stream, int note, int vel, int dur_ticks, int gain); /* gain 0-100 */
void synth_release(int stream, int note);                      /* relacher une note tenue (clavier) */
void synth_click(int accent);
void synth_tick(void);                                         /* a chaque tic d'horloge : fins de notes */
void synth_all_off(void);
/* ajoute `frames` echantillons stereo a out, avec les reglages du morceau */
void synth_render(int32_t *out, uint32_t frames, const sound_t *snd, int tempo);
/* Harmodin v0.26 (PUNCH IN), depuis audio() avant synth_render : instruments coupes (bit 0 accords, 1 arpege,
 * 2 basse ; rampe de 2,9 ms), THROW 0..100 (le son sec envoye dans l'echo et la reverbe), hauteur en cents (tous) */
void synth_punch(int mute_mask, int throw_pct, int bend_cents);
extern const char *const ECHO_TIME_NAMES[NB_ECHO_TIMES];
int synth_time_ms(int p);                                      /* reglage de temps 0-100 -> ms */
int synth_active(void);
int synth_dx7_ok(void);                                        /* 1 : le moteur DX7 a demarre */                                        /* nombre de voix qui sonnent */

#endif
