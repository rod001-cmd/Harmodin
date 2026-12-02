/* SPDX-License-Identifier: GPL-3.0-only */
/* Harmodin : la couche graphique de ChoralRoot FM-1 (gfx.c + cr_gfx.c, Felucca / Hugelton Instruments et les
 * contributeurs de ChoralRoot, GPL-3.0-only ; police Inter Tight, SIL OFL 1.1) branchee sur l'ecran de foma.
 * Inclus par main.c seulement (une seule unite de compilation : tout est static).
 *
 * Ce qu'on en utilise :
 *   hm_init()                      une fois, dans setup() : la toile = l'ecran de foma
 *   hm_rect / hm_round / hm_tri    rectangles pleins, rectangles arrondis, triangles (lisses)
 *   hm_text(x, y, s, px, c, al)    texte gras Inter Tight de n'importe quelle taille, y = ligne de base,
 *                                  al = HM_L / HM_C / HM_R (aligne a gauche, au centre, a droite de x)
 *   hm_chord(...)                  pareil pour un nom d'accord (la grande police CRX si elle a tous les signes)
 *   hm_small(x, y, s, c, bg, al)   petit texte (12 px, normal), y = haut de la ligne
 *   hm_touch(y0, y1)               lignes a renvoyer a l'ecran apres un dessin */
#pragma once
#include "fm1.h"

/* gfx.c attend ces trois fonctions de l'ecran : chez foma, l'ecran part tout seul apres loop() */
static void lcd_sync(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p) {
  (void)x, (void)y, (void)w, (void)h, (void)p;
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c) {
  (void)x, (void)y, (void)w, (void)h, (void)c;
}
#define FELUCCA_KEYCAPS 0
#include "gfx_core.h"
#include "cr_gfx_core.h"

enum { HM_L, HM_C, HM_R };

static void hm_init(void) {
  cv_px = screen_buffer();
  cv_w = SCREEN_W, cv_h = SCREEN_H, cv_oy = 0;
  cv_cy0 = 0, cv_cy1 = SCREEN_H;
  cr_clip_all();
}
static void hm_touch(int y0, int y1) { screen_touch(y0, y1); }

static void hm_rect(int x, int y, int w, int h, uint16_t c) { cr_fill(x, y, w, h, c); }
/* rectangle arrondi plein, rayon r, pose sur le fond `under` (les coins se fondent dedans) */
static void hm_round(int x, int y, int w, int h, int r, uint16_t c, uint16_t under) { cv_rrect(x, y, w, h, r, c, under); }
/* triangle plein, sommets en pixels */
static void hm_tri(int ax, int ay, int bx, int by, int cx, int cy, uint16_t c) {
  cr_tri(ax * 16, ay * 16, bx * 16, by * 16, cx * 16, cy * 16, c);
}
static void hm_disc(int cx, int cy, int r, uint16_t c) { cr_disc(cx * 16, cy * 16, r * 16, c); }

/* texte gras a la taille px (hauteur des capitales ~ 0,72 px) */
static int32_t hm_sc(const aafont_t *f, int px) { return (int32_t)(((uint32_t)px << 12) / cr_face_px(f)); }
static int hm_width_f(const aafont_t *f, const char *s, int px) { return (int)(cr_adv8(f, tr(s), hm_sc(f, px)) >> 8); }
static int hm_text_f(const aafont_t *f, int x, int y, const char *s, int px, uint16_t c, int al) {
  int w;
  s = tr(s), w = hm_width_f(f, s, px);
  if (al == HM_C) x -= w / 2;
  if (al == HM_R) x -= w;
  cr_text_sc(x << 8, y << 8, f, s, hm_sc(f, px), hm_sc(f, px), c, 0);
  return x + w;
}
static int hm_width(const char *s, int px) { return hm_width_f(&AF_CRB, s, px); }
static int hm_text(int x, int y, const char *s, int px, uint16_t c, int al) { return hm_text_f(&AF_CRB, x, y, s, px, c, al); }
/* un nom d'accord : la police CRX (dessinee pour les accords) quand elle a tous ses signes */
static const aafont_t *hm_chord_face(const char *s, int px) { return px > 30 && cr_covers(&AF_CRX, s) ? &AF_CRX : &AF_CRB; }
static int hm_chord(int x, int y, const char *s, int px, uint16_t c, int al) { return hm_text_f(hm_chord_face(s, px), x, y, s, px, c, al); }
/* un nom d'accord qui tient dans w pixels : la taille baisse jusqu'a ce qu'il y entre */
static int hm_chord_fit(int x, int y, const char *s, int px, int w, uint16_t c, int al) {
  while (px > 8 && hm_width_f(hm_chord_face(s, px), s, px) > w) px--;
  return hm_chord(x, y, s, px, c, al);
}

/* petit texte 12 px (police S de Felucca), y = haut de la ligne, sur le fond bg */
static int hm_small_width(const char *s) { return (int)text_w(&AF_S, tr(s)); }
static int hm_small(int x, int y, const char *s, uint16_t c, uint16_t bg, int al) {
  int w;
  s = tr(s), w = hm_small_width(s);
  if (al == HM_C) x -= w / 2;
  if (al == HM_R) x -= w;
  cv_text_on(x, y, &AF_S, s, c, bg);
  return x + w;
}
