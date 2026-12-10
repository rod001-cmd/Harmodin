/* SPDX-License-Identifier: GPL-3.0-only */
/* Harmodin VST3 : la facade du FM-1 (meme disposition que l'emulateur web, ecran agrandi), dessinee
 * pixel par pixel et lissee, et la souris. Independant de VST3 : panel.h. */
#include "panel.h"

#include <math.h>
#include <string.h>

typedef struct { /* comme gfx.c / web.c */
  uint8_t h;
  uint8_t pad;
  uint8_t first, last;
  const uint8_t *adv;
  const uint8_t *bw;
  const uint16_t *off;
  const uint8_t *data;
} felucca_font_t;
#include "felucca_font.h"

enum { B_OCTD, B_OCTU, B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_N };
enum { E_SELECT, E_ALGO, E_K1, E_K2, E_K3, E_K4, E_PRESETS, E_N };
#define KEYS 27
#define W (PANEL_W * PANEL_S)
#define H (PANEL_H * PANEL_S)

/* ---- la disposition (points logiques) */
typedef struct { float x, y, w, h; } rect_t;
static const char *const BNAME[B_N] = {"OCT-", "OCT+", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"};
static rect_t brect[B_N];
static const char *const ENAME[E_N] = {"SELECT", "ALGORITHM", "KNOB1", "KNOB2", "KNOB3", "KNOB4", "PRESETS"};
static float ex[E_N], ey[E_N], er[E_N];
static const float MX = 70, MY = 92, MR = 28; /* MASTER */
static rect_t screen_r = {250, 18, 480, 480};
static rect_t krect[KEYS];
static int kblack[KEYS];
static int laid;

static void layout(void) {
  static const int WHITE[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
  static const int BLACK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
  static const int AFTER[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};
  static const int GRID[12] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC};
  float pitch = (PANEL_W - 40) / 16.0f;
  int i;
  ex[E_SELECT] = 180, ey[E_SELECT] = 92, er[E_SELECT] = 28;
  ex[E_PRESETS] = 70, ey[E_PRESETS] = 212, er[E_PRESETS] = 28;
  ex[E_ALGO] = 180, ey[E_ALGO] = 212, er[E_ALGO] = 28;
  for (i = 0; i < 4; i++) ex[E_K1 + i] = 800 + (i % 2) * 110, ey[E_K1 + i] = 80 + (i / 2) * 106, er[E_K1 + i] = 25;
  brect[B_OCTD] = (rect_t){28, 296, 86, 40};
  brect[B_OCTU] = (rect_t){130, 296, 86, 40};
  for (i = 0; i < 12; i++) brect[GRID[i]] = (rect_t){762 + (float)(i % 3) * 78, 262 + (float)(i / 3) * 58, 68, 46};
  for (i = 0; i < 16; i++) krect[WHITE[i]] = (rect_t){20 + i * pitch + 2, 530, pitch - 4, 156}, kblack[WHITE[i]] = 0;
  for (i = 0; i < 11; i++) krect[BLACK[i]] = (rect_t){20 + (AFTER[i] + 1) * pitch - pitch * 0.32f, 530, pitch * 0.64f, 92}, kblack[BLACK[i]] = 1;
  laid = 1;
}

/* ---- l'etat de la facade */
static volatile uint32_t mouse_k, latch_k, midi_k, mouse_b, latch_b;
static uint8_t midi_cnt[KEYS];
static int grab = -1;             /* ce que la souris tient : 0..B_N-1 bouton, 100+ touche, 200+ encodeur, 300 MASTER */
static double grab_y, grab_acc;
static int grab_shift;
static float eang[E_N];           /* l'angle affiche des encodeurs (tours sans fin) */
static int master = 820;          /* 0..1023 */
static uint32_t drawn_gen = 0xFFFFFFFFu, drawn_k, drawn_b, drawn_lk, drawn_lb, dirty = 1;

static void push_keys(void) { web_keys(mouse_k | latch_k | midi_k); }
static void push_buttons(void) { web_buttons(mouse_b | latch_b); }

/* ---- dessin */
static uint32_t *px;
static inline uint32_t mix(uint32_t bg, uint32_t fg, float a) {
  if (a <= 0) return bg;
  if (a >= 1) return fg | 0xFF000000u;
  uint32_t r = (uint32_t)(((bg >> 16) & 255) * (1 - a) + ((fg >> 16) & 255) * a);
  uint32_t g = (uint32_t)(((bg >> 8) & 255) * (1 - a) + ((fg >> 8) & 255) * a);
  uint32_t b = (uint32_t)((bg & 255) * (1 - a) + (fg & 255) * a);
  return 0xFF000000u | r << 16 | g << 8 | b;
}
static void fill(float x, float y, float w, float h, uint32_t c) {
  int x0 = (int)(x * PANEL_S), y0 = (int)(y * PANEL_S), x1 = (int)((x + w) * PANEL_S), y1 = (int)((y + h) * PANEL_S), i, j;
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > W) x1 = W;
  if (y1 > H) y1 = H;
  for (j = y0; j < y1; j++)
    for (i = x0; i < x1; i++) px[j * W + i] = c | 0xFF000000u;
}
/* un rectangle arrondi lisse (rayon rad), avec un contour d'epaisseur bw (0 : plein) */
static void rrect(rect_t r, float rad, uint32_t c, float bw, uint32_t bc) {
  float S = PANEL_S, X0 = r.x * S, Y0 = r.y * S, X1 = (r.x + r.w) * S, Y1 = (r.y + r.h) * S, R = rad * S, B = bw * S;
  int i, j;
  for (j = (int)Y0 - 1; j <= (int)Y1 + 1; j++) {
    if (j < 0 || j >= H) continue;
    for (i = (int)X0 - 1; i <= (int)X1 + 1; i++) {
      if (i < 0 || i >= W) continue;
      float fx = i + 0.5f, fy = j + 0.5f;
      float qx = fabsf(fx - (X0 + X1) / 2) - ((X1 - X0) / 2 - R), qy = fabsf(fy - (Y0 + Y1) / 2) - ((Y1 - Y0) / 2 - R);
      float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
      float d = sqrtf(ox * ox + oy * oy) + (qx > qy ? (qx < 0 ? qx : 0) : (qy < 0 ? qy : 0)) - R; /* < 0 dedans */
      float a = 0.5f - d;
      if (a <= 0) continue;
      if (a > 1) a = 1;
      uint32_t col = c;
      if (B > 0) {
        float ib = 0.5f - (d + B); /* dedans du contour */
        col = mix(bc, c, ib < 0 ? 0 : ib > 1 ? 1 : ib);
      }
      px[j * W + i] = mix(px[j * W + i], col, a);
    }
  }
}
static void disc(float cx, float cy, float r, uint32_t c) { rrect((rect_t){cx - r, cy - r, 2 * r, 2 * r}, r, c, 0, 0); }
static void line(float x0, float y0, float x1, float y1, float w, uint32_t c) {
  float S = PANEL_S, ax = x0 * S, ay = y0 * S, bx = x1 * S, by = y1 * S, hw = w * S / 2;
  float minx = fminf(ax, bx) - hw - 1, maxx = fmaxf(ax, bx) + hw + 1, miny = fminf(ay, by) - hw - 1, maxy = fmaxf(ay, by) + hw + 1;
  float dx = bx - ax, dy = by - ay, L2 = dx * dx + dy * dy;
  int i, j;
  for (j = (int)miny; j <= (int)maxy; j++)
    for (i = (int)minx; i <= (int)maxx; i++) {
      if (i < 0 || j < 0 || i >= W || j >= H) continue;
      float t = L2 > 0 ? ((i + 0.5f - ax) * dx + (j + 0.5f - ay) * dy) / L2 : 0;
      t = t < 0 ? 0 : t > 1 ? 1 : t;
      float qx = ax + t * dx - (i + 0.5f), qy = ay + t * dy - (j + 0.5f), d = sqrtf(qx * qx + qy * qy) - hw;
      float a = 0.5f - d;
      if (a > 0) px[j * W + i] = mix(px[j * W + i], c, a > 1 ? 1 : a);
    }
}
/* le texte : la police du FM-1 (Terminus 16), agrandie ; al : 0 gauche, 1 centre */
static float text_w(const char *s, float sz) {
  float w = 0;
  for (; *s; s++) {
    unsigned ch = (uint8_t)*s;
    if (ch < FONT_S.first || ch > FONT_S.last) ch = '?';
    w += FONT_S.adv[ch - FONT_S.first];
  }
  return w * sz / 16.0f;
}
static void text(float x, float y, const char *s, float sz, uint32_t c, int al) {
  float k = sz / 16.0f * PANEL_S; /* pixels par pixel de police */
  if (al) x -= text_w(s, sz) / 2;
  float X = x * PANEL_S;
  for (; *s; s++) {
    unsigned ch = (uint8_t)*s;
    if (ch < FONT_S.first || ch > FONT_S.last) ch = '?';
    unsigned gi = ch - FONT_S.first, w = FONT_S.bw[gi], bpr = (w + 1) / 2, gx, gy;
    const uint8_t *gd = FONT_S.data + FONT_S.off[gi];
    for (gy = 0; gy < FONT_S.h; gy++)
      for (gx = 0; gx < w; gx++) {
        unsigned v = gd[gy * bpr + gx / 2];
        v = (gx & 1) ? (v & 15) : (v >> 4);
        if (!v) continue;
        int i0 = (int)(X + (gx - FONT_S.pad) * k), j0 = (int)(y * PANEL_S + gy * k), i1 = (int)(X + (gx - FONT_S.pad + 1) * k), j1 = (int)(y * PANEL_S + (gy + 1) * k), i, j;
        for (j = j0; j < j1; j++)
          for (i = i0; i < i1; i++)
            if (i >= 0 && j >= 0 && i < W && j < H) px[j * W + i] = mix(px[j * W + i], c, v / 15.0f);
      }
    X += FONT_S.adv[gi] * k;
  }
}

#define C_BODY 0x1d2230u
#define C_LABEL 0x9aa3b8u
#define C_KNOB 0x2f3648u
#define C_BTN 0x2a3142u
#define C_LED 0xf5a623u

static void knob(float x, float y, float r, const char *label, float ang, int abs_val) {
  float a = ang * 3.14159265f / 180.0f;
  text(x, y - r - 24, label, 13, C_LABEL, 1);
  disc(x, y + 2, r + 2, 0x0c0e15u);
  disc(x, y, r, C_KNOB);
  disc(x, y, r - 5, 0x394157u);
  if (abs_val) { /* MASTER : la course */
    float s, a0 = -135, a1 = -135 + 270 * master / 1023.0f;
    for (s = a0; s < a1; s += 4) {
      float t = s * 3.14159265f / 180.0f;
      disc(x + sinf(t) * (r + 8), y - cosf(t) * (r + 8), 1.8f, C_LED);
    }
  }
  line(x + sinf(a) * r * 0.25f, y - cosf(a) * r * 0.25f, x + sinf(a) * (r - 7), y - cosf(a) * (r - 7), 3.5f, 0xe9ecf5u);
}

int panel_draw(uint32_t *argb, int primary) {
  uint32_t gen = web_fb_gen(), lk = web_led_keys(), lb = web_led_buttons(), k = mouse_k | latch_k | midi_k, b = mouse_b | latch_b;
  int i;
  if (!laid) layout();
  if (!dirty && gen == drawn_gen && lk == drawn_lk && lb == drawn_lb && k == drawn_k && b == drawn_b) return 0;
  dirty = 0, drawn_gen = gen, drawn_lk = lk, drawn_lb = lb, drawn_k = k, drawn_b = b;
  px = argb;
  fill(0, 0, PANEL_W, PANEL_H, C_BODY);
  rrect((rect_t){14, 12, 222, 334}, 14, 0x171b27u, 0, 0);
  rrect((rect_t){746, 12, 242, 488}, 14, 0x171b27u, 0, 0);
  rrect((rect_t){12, 512, PANEL_W - 24, 180}, 14, 0x171b27u, 0, 0);
  /* l'ecran, 2x */
  rrect((rect_t){screen_r.x - 8, screen_r.y - 8, screen_r.w + 16, screen_r.h + 16}, 12, 0x07080cu, 0, 0);
  {
    const uint16_t *fb = web_fb();
    int S = PANEL_S, sx = (int)screen_r.x * S, sy = (int)screen_r.y * S, z = (int)(screen_r.w / 240 * S), x, y, u, v;
    for (y = 0; y < 240; y++)
      for (x = 0; x < 240; x++) {
        uint16_t c = fb[y * 240 + x];
        c = (uint16_t)((c >> 8) | (c << 8));
        uint32_t r = (c >> 11) & 31, g = (c >> 5) & 63, bl = c & 31;
        uint32_t col = 0xFF000000u | (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (bl << 3 | bl >> 2);
        for (v = 0; v < z; v++)
          for (u = 0; u < z; u++) argb[(sy + y * z + v) * W + sx + x * z + u] = col;
      }
  }
  text(screen_r.x + screen_r.w / 2, 504, "right-click or Ctrl-click: hold   Shift-click: with SEL   wheel / drag: knobs", 12, 0x6b7489u, 1);
  /* MASTER et les encodeurs */
  knob(MX, MY, MR, "MASTER", -135 + 270 * master / 1023.0f, 1);
  for (i = 0; i < E_N; i++) knob(ex[i], ey[i], er[i], ENAME[i], eang[i], 0);
  /* les boutons (LED = l'application) */
  for (i = 0; i < B_N; i++) {
    int held = b >> i & 1, led = lb >> i & 1, lat = latch_b >> i & 1;
    rect_t r = brect[i];
    rrect((rect_t){r.x, r.y + 2, r.w, r.h}, 9, 0x0c0e15u, 0, 0);
    rrect(held ? (rect_t){r.x, r.y + 2, r.w, r.h} : r, 9, led ? 0x5a4520u : C_BTN, 1.5f, lat ? C_LED : held ? 0x8a93adu : 0x3a4258u);
    text(r.x + r.w / 2, r.y + r.h / 2 - 8 + (held ? 2 : 0), BNAME[i], 14, led ? C_LED : 0xe9ecf5u, 1);
  }
  /* le clavier : les blanches, puis les noires */
  for (int pass = 0; pass < 2; pass++)
    for (i = 0; i < KEYS; i++) {
      if (kblack[i] != pass) continue;
      int held = k >> i & 1, led = lk >> i & 1, lat = latch_k >> i & 1;
      rect_t r = krect[i];
      uint32_t c = kblack[i] ? (held ? 0x3a4258u : 0x0f1118u) : (held ? 0xc9cfdcu : 0xeef0f5u);
      rrect(r, 6, c, lat ? 2.5f : 0, C_LED);
      if (led) disc(r.x + r.w / 2, r.y + r.h - 14, 5, C_LED);
    }
  if (!primary) { /* une seule instance par projet (le code de l'instrument n'existe qu'une fois en memoire) */
    for (i = 0; i < W * H; i++) argb[i] = mix(argb[i], 0x000000u, 0.75f);
    text(PANEL_W / 2, PANEL_H / 2 - 30, "Only one Harmodin per project", 30, 0xf5a623u, 1);
    text(PANEL_W / 2, PANEL_H / 2 + 14, "Une seule instance de l'Harmodin par projet", 18, 0xe9ecf5u, 1);
  }
  return 1;
}

void panel_init(void) { web_master((uint32_t)master); }

/* ---- la souris */
static int inside(rect_t r, double x, double y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static int hit(double x, double y) {
  int i;
  if (!laid) layout();
  for (i = 0; i < B_N; i++)
    if (inside(brect[i], x, y)) return i;
  for (i = 0; i < KEYS; i++) /* les noires d'abord (dessus) */
    if (kblack[i] && inside(krect[i], x, y)) return 100 + i;
  for (i = 0; i < KEYS; i++)
    if (!kblack[i] && inside(krect[i], x, y)) return 100 + i;
  for (i = 0; i < E_N; i++)
    if ((x - ex[i]) * (x - ex[i]) + (y - ey[i]) * (y - ey[i]) <= (er[i] + 8) * (er[i] + 8)) return 200 + i;
  if ((x - MX) * (x - MX) + (y - MY) * (y - MY) <= (MR + 8) * (MR + 8)) return 300;
  return -1;
}
static void turn(int e, int n) {
  if (!n) return;
  web_encoder(e, n);
  eang[e] += n * 15.0f;
  dirty = 1;
}
void panel_mouse(int what, double x, double y, double dy, int hold, int shift) {
  int h;
  if (what == 3) { /* molette */
    h = hit(x, y);
    if (h >= 200 && h < 300) turn(h - 200, dy > 0 ? 1 : dy < 0 ? -1 : 0);
    if (h == 300) master += dy > 0 ? 24 : -24, master = master < 0 ? 0 : master > 1023 ? 1023 : master, web_master((uint32_t)master), dirty = 1;
    return;
  }
  if (what == 0) {
    h = hit(x, y);
    grab = h, grab_y = y, grab_acc = 0, grab_shift = shift;
    if (h < 0) return;
    if (shift) mouse_b |= 1u << B_SEL;
    if (h < B_N) {
      if (hold) latch_b ^= 1u << h;
      else mouse_b |= 1u << h;
      push_buttons();
    } else if (h < 200) {
      if (hold) latch_k ^= 1u << (h - 100);
      else mouse_k |= 1u << (h - 100);
      push_keys();
    }
    if (shift) push_buttons();
    dirty = 1;
  } else if (what == 1) { /* glisser : les encodeurs, MASTER */
    if (grab >= 200 && grab < 300) {
      grab_acc += (grab_y - y) / 9.0, grab_y = y;
      int n = (int)grab_acc;
      if (n) grab_acc -= n, turn(grab - 200, n);
    } else if (grab == 300) {
      master += (int)((grab_y - y) * 5), grab_y = y;
      master = master < 0 ? 0 : master > 1023 ? 1023 : master;
      web_master((uint32_t)master), dirty = 1;
    }
  } else if (what == 2) {
    if (grab >= 0 && grab < B_N) mouse_b &= ~(1u << grab);
    if (grab >= 100 && grab < 200) mouse_k &= ~(1u << (grab - 100)), push_keys();
    if (grab_shift) mouse_b &= ~(1u << B_SEL);
    push_buttons();
    grab = -1, dirty = 1;
  }
}

/* ---- les notes de l'hote -> les touches (F3 = 53 ; repliees d'octave en octave sur les 27 touches) */
void panel_note(int note, int on) {
  int k = note - 53;
  while (k < 0) k += 12;
  while (k >= KEYS) k -= 12;
  if (on) {
    if (midi_cnt[k] < 255) midi_cnt[k]++;
  } else if (midi_cnt[k]) {
    midi_cnt[k]--;
  }
  if (midi_cnt[k]) midi_k |= 1u << k;
  else midi_k &= ~(1u << k);
  push_keys();
}
void panel_all_notes_off(void) {
  memset(midi_cnt, 0, sizeof midi_cnt);
  midi_k = 0;
  push_keys();
}
