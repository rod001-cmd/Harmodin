/* cp_store : les morceaux gardes a l'extinction (memoire flash du FM-1, ~12 Ko).
 *
 * Une seule image en RAM, ecrite en entier par store_commit() (la flash se reecrit par secteurs :
 * ~150 ms de son coupe, donc seulement a l'arret). Contenu : 8 memoires de morceau de taille variable,
 * la derniere memoire utilisee (rechargee au demarrage) et 32 octets de reglages (MIDI).
 *
 * Un morceau est range par blocs (etiquette, longueur, donnees) : un bloc plus court que la structure
 * actuelle (sauvegarde d'une version plus ancienne) garde les valeurs par defaut pour la fin. */
#ifndef CP_STORE_H
#define CP_STORE_H
#include "cp_song.h"
#include "cp_gpt.h"

#define STORE_SLOTS 8
#define STORE_PREFS 32
#define STORE_USER 16 /* sons DX7 retouches gardes (U1-U16) */

int store_init(void);                          /* lit la flash ; 0 : trouve, -1 : vide (image neuve) */
int store_used(int k);                         /* octets pris par la memoire k (0 : vide) */
int store_free(void);                          /* octets libres */
int store_peek(int k, int *nslots, int *tempo); /* 0 : la memoire k contient un morceau */
int store_load(int k, song_t *s, gpt_t *g, int *key_index); /* 0 : charge */
int store_put(int k, const song_t *s, const gpt_t *g, int key_index); /* en RAM ; 0 ok, -1 plus de place */
void store_erase(int k);                       /* en RAM */
int store_last(void);                          /* derniere memoire utilisee, -1 aucune */
void store_set_last(int k);
uint8_t *store_prefs(void);                    /* les 32 octets de reglages (lecture / ecriture en RAM) */
int store_commit(void);
const uint8_t *store_user(int k);                /* son retouche k (155 octets VCED), 0 si vide */
void store_user_put(int k, const uint8_t *vced); /* en RAM (0 : efface) ; puis store_commit */                        /* ecrit l'image en flash ; 0 ok */

/* v0.37 : export / import (page web des sauvegardes) */
const uint8_t *store_raw(int k, int *n);       /* la memoire k telle quelle (n octets), 0 si vide */
int store_raw_begin(int k, int total);         /* fait la place (0 : efface) ; 0 ok, -1 pas la place */
int store_raw_write(int k, int off, const uint8_t *d, int n);
int store_raw_check(int k);                    /* apres l'import : -1 (et videe) si ce n'est pas un morceau */

#endif
