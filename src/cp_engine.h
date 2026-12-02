/* Compodin FM1 - le moteur : a chaque tic d'horloge, dit quels sons declencher.
 * Traduction de engine.py et des calculs de arp.py (arpege et basse). Entiers seulement.
 * Aucun lien avec l'ecran, les boutons ou le son : c'est le "cerveau". */
#ifndef CP_ENGINE_H
#define CP_ENGINE_H
#include "cp_song.h"

enum { EV_CLICK, EV_CHORD, EV_ARP, EV_BASS };

typedef struct {
  uint8_t type;   /* EV_... */
  uint8_t vel;    /* velocite ; pour EV_CLICK : 1 = temps fort */
  uint8_t delay;  /* retard en tics (humanisation) */
  uint16_t dur;   /* duree en tics */
  chord_t notes;
} event_t;

#define MAX_EVENTS 4

typedef struct {
  const song_t *song;
  /* tonalite (pour l'arpege en mode tonalite et les intervalles) */
  uint8_t tonic, minor;
  /* touches tenues (arpege en mode libre), dans l'ordre joue */
  chord_t free_notes;
  /* etat de l'arpege */
  uint16_t arp_pos;
  uint8_t has_last;
  chord_t last_chord;
  uint32_t arp_rng;
  /* caches recalcules quand le morceau change */
  const song_t *cached;
  int16_t beat_slot[MAX_BARS * 12];     /* case qui sonne a chaque temps (-1 : aucune) */
  uint16_t beat_start[MAX_BARS * 12];   /* temps de debut de cette case */
  uint8_t beat_empty[MAX_BARS * 12];
  uint8_t levels[EU_MAX_STEPS];
} engine_t;

void engine_init(engine_t *en, const song_t *song);
void engine_set_song(engine_t *en, const song_t *song); /* a appeler quand le morceau a change */
void engine_reset(engine_t *en);                         /* au lancement de la lecture */
int engine_grid_ticks(engine_t *en);
int engine_events_at(engine_t *en, uint32_t t_abs, event_t *out); /* renvoie le nombre d'evenements */
int engine_current_step(engine_t *en, uint32_t t_abs);            /* pas du motif en cours, -1 sinon */
int engine_slot_at(engine_t *en, uint32_t t_abs);                 /* case en cours (vide comprise), -1 sinon */
/* v0.30 : pas de l'arpege (index dans le motif) au tic t_abs, et motif de la basse (renvoie sa longueur, 0 = coupee) */
int engine_arp_step(engine_t *en, uint32_t t_abs);
int engine_bass_pattern(int value, char *pat); /* pat : 17 octets */

#endif
