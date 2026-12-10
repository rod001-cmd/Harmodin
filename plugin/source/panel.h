/* SPDX-License-Identifier: GPL-3.0-only */
/* Harmodin VST3 : la facade du FM-1 dessinee en C (panel.c), pour la fenetre du plugin. Tout est en
 * coordonnees logiques (PANEL_W x PANEL_H) ; l'image est faite PANEL_S fois plus fine (ecrans Retina). */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define PANEL_W 1000
#define PANEL_H 700
#define PANEL_S 2 /* pixels par point logique */

/* l'image (PANEL_W*PANEL_S x PANEL_H*PANEL_S, 0xAARRGGBB) ; renvoie 1 si elle a change depuis l'appel precedent */
int panel_draw(uint32_t *argb, int primary);
void panel_init(void); /* apres web_boot : le volume MASTER de la facade */

/* la souris (coordonnees logiques) : what 0 appui, 1 glisse, 2 relache, 3 molette (dy en crans) ;
 * hold = appui avec le bouton droit / Ctrl / Cmd (un bouton ou une touche reste enfonce), shift = SEL tenu */
void panel_mouse(int what, double x, double y, double dy, int hold, int shift);

/* le clavier MIDI de l'hote : les notes deviennent les touches du FM-1 (repliees sur F3..G5) */
void panel_note(int note, int on);
void panel_all_notes_off(void);

/* le coeur (platform/web.c) */
void web_boot(void);
void web_render(uint32_t n);
float *web_out_l(void);
float *web_out_r(void);
uint16_t *web_fb(void);
uint32_t web_fb_gen(void);
void web_keys(uint32_t m);
void web_buttons(uint32_t m);
void web_encoder(int e, int32_t n);
void web_master(uint32_t v);
uint32_t web_led_keys(void);
uint32_t web_led_buttons(void);
void web_midi_in(uint32_t st, uint32_t d1, uint32_t d2);
uint8_t *web_store(void);
int32_t web_store_len(void);
void web_store_set_len(int32_t n);
uint32_t web_store_gen(void);
void setup(void);

#ifdef __cplusplus
}
#endif
