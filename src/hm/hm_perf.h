/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hugelton Instruments (perform.c de Felucca, via CoralFlower 0.7.1)
 * Motifs FLEX : Dark-1 (github.com/sparky480v/Dark-1, v1.0.7, GPL-3.0), d'apres la MPC.
 * Harmodin : les effets PUNCH IN, adaptes a foma. Inclus par main.c seul.
 *
 * v0.32 : un effet reglable par touche (24 touches, PS_N) : type perf_type[s], valeur perf_val[s] (ecrits par main.c).
 *   Tampon (le dernier appuye joue) : REPEAT / REVERSE 1/4..1/64, ROLL (repeat qui accelere), FLEX (27 motifs d'une
 *   mesure faits avec les doubles-croches enregistrees), GRAINS (texture de grains pris dans ce qui vient de jouer),
 *   TAPE - (jusqu'a l'arret, 100 ms - 2 s), TAPE + (redemarre d'une octave plus bas, 100 ms - 4 s ; au-dela : main.c).
 *   Modulations (s'additionnent) : GATE, PUMP, RING, WOW (bande usee), FLANGER, PHASER, WAH, VINYL ; filtres LPF, HPF,
 *   SWEEP, RISER (passe-haut qui monte et THROW). PITCH et les glissandos (quinte, octave) : main.c (hauteur des synthes).
 * Tampon mono pb_buf (48 Ko de POOL : 24576 trames a 22,05 kHz, 1,11 s) ; ligne courte pd_buf (2 Ko) pour FLANGER / WOW.
 * Au repos, rien n'est calcule. */
#pragma once
#include <stdint.h>

enum { PT_NONE, PT_RPT, PT_REV, PT_PITCH, PT_TDN, PT_TUP, PT_GRAIN, PT_LPF, PT_HPF, PT_ROLL, PT_FLEX, PT_G5U, PT_G5D,
       PT_GOU, PT_GOD, PT_GATE, PT_PUMP, PT_SWEEP, PT_RISER, PT_WAH, PT_PHAS, PT_FLAN, PT_RING, PT_WOW, PT_VINYL, PT_N };
#define PT_MOD0 PT_GATE           /* les modulations : PT_GATE .. PT_VINYL */
#define PT_NMOD (PT_N - PT_MOD0)
#define PS_N 24u                  /* touches d'effet */
#define PB_FRAMES 24576u          /* tampon mono a 22,05 kHz */
#define PB_MAX (2u * PB_FRAMES)   /* en echantillons a 44,1 kHz */
#define PD_N 512u                 /* ligne courte stereo (11,6 ms) */
#define PF_TOP (63 << 8)
#define PF_LOW (14 << 8)
#define SL_RAMP 128      /* 2,9 ms a 44,1 kHz */
#define SL_RAMP_LOG2 7
#define SL_SLOPE 256     /* une rampe Q15 sur SL_RAMP echantillons */
enum { BM_NONE, BM_LOOP, BM_TAPE, BM_FLEX, BM_GRAIN };

/* ---- les valeurs (un indice ; PITCH : -12..+12 demi-tons) */
#define PV_DIV_N 5
static const char *const PV_DIV[PV_DIV_N] = {"1/4", "1/8", "1/16", "1/32", "1/64"};
#define PV_TDN_N 10
#define PV_TUP_N 15
static const uint16_t PV_TAPE_MS[PV_TUP_N] = {100, 150, 200, 300, 400, 500, 750, 1000, 1500, 2000, 3000, 4000, 5000, 6000, 8000};
#define TUP_BUF_MS 4000u          /* TAPE + au-dela : par la hauteur des synthes (main.c) */
#define PV_GRAIN_N 7
static const uint8_t PV_GRAIN_MS[PV_GRAIN_N] = {20, 40, 60, 90, 120, 160, 240};
#define PV_GL_N 13
static const uint16_t PV_GL_MS[PV_GL_N] = {50, 100, 200, 300, 500, 750, 1000, 1500, 2000, 3000, 4000, 6000, 8000};
#define PV_GATE_N 5
static const char *const PV_GATE[PV_GATE_N] = {"1/4", "1/8", "1/16", "1/32", "3-3-2"};
#define PV_BARS_N 4               /* SWEEP, WAH, PHASER, FLANGER : periode ; RISER : duree x 2 */
static const char *const PV_BARS[PV_BARS_N] = {"1/2 mes.", "1 mes.", "2 mes.", "4 mes."};
static const char *const PV_RISE[PV_BARS_N] = {"1 mes.", "2 mes.", "4 mes.", "8 mes."};
static const char *const PV_WAH[PV_BARS_N] = {"1/2 tps", "1 tps", "2 tps", "4 tps"};
#define PV_RING_N 7
static const uint16_t PV_RING_HZ[PV_RING_N] = {30, 60, 110, 220, 440, 880, 1760};
#define PV_LVL_N 4                /* PUMP 25..100 %, WOW et VINYL 1..4 */
#define PV_FLEX_N 27
static const char *const PV_FLEX[PV_FLEX_N] = {"Bt rpt", "Hf rpt", "Bt rev", "Skip", "Trance", "Gate 8", "Double",
                                               "Shuffle", "Bck-fwd", "Roll out", "Build", "Scratch", "Dropout", "Jump bk",
                                               "Halves", "Swap", "Mirror", "Lag", "Slowmo", "Skip 3", "Stut up",
                                               "Stut dn", "Tresillo", "Offbeat", "Cut 4", "Rev 8", "Half gap"};
/* FLEX (Dark-1) : 16 pas ; e (bits 0-3) = la double-croche jouee (0 la derniere enregistree .. 7), 15 = le son direct ;
 * bit 4 = a l'envers, bit 5 = muet, bits 6-7 = coupee en 2 / 4 / 8 et repetee */
#define FL(e, r, m, d) ((uint8_t)((e) | (r) << 4 | (m) << 5 | (d) << 6))
#define FLP(e) FL(e, 0, 0, 0)
#define FLR(e) FL(e, 1, 0, 0)
#define FLM FL(0, 0, 1, 0)
#define FLV FL(15, 0, 0, 0)
#define FLD(d) FL(0, 0, 0, d)
static const uint8_t PF_FLEX[PV_FLEX_N][16] = {
    {FLP(3), FLP(2), FLP(1), FLP(0), FLP(3), FLP(2), FLP(1), FLP(0), FLP(3), FLP(2), FLP(1), FLP(0), FLP(3), FLP(2), FLP(1), FLP(0)},
    {FLP(7), FLP(6), FLP(5), FLP(4), FLP(3), FLP(2), FLP(1), FLP(0), FLP(7), FLP(6), FLP(5), FLP(4), FLP(3), FLP(2), FLP(1), FLP(0)},
    {FLR(0), FLR(1), FLR(2), FLR(3), FLR(0), FLR(1), FLR(2), FLR(3), FLR(0), FLR(1), FLR(2), FLR(3), FLR(0), FLR(1), FLR(2), FLR(3)},
    {FLP(3), FLM, FLP(1), FLM, FLP(3), FLM, FLP(1), FLM, FLP(3), FLM, FLP(1), FLM, FLP(3), FLM, FLP(1), FLM},
    {FLV, FLM, FLM, FLV, FLM, FLM, FLV, FLM, FLV, FLM, FLM, FLV, FLM, FLM, FLV, FLM},
    {FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM},
    {FLP(3), FLP(3), FLP(2), FLP(2), FLP(1), FLP(1), FLP(0), FLP(0), FLP(3), FLP(3), FLP(2), FLP(2), FLP(1), FLP(1), FLP(0), FLP(0)},
    {FLP(1), FLP(3), FLP(0), FLP(2), FLP(1), FLP(3), FLP(0), FLP(2), FLP(1), FLP(3), FLP(0), FLP(2), FLP(1), FLP(3), FLP(0), FLP(2)},
    {FLP(3), FLP(2), FLP(1), FLP(0), FLR(0), FLR(1), FLR(2), FLR(3), FLP(3), FLP(2), FLP(1), FLP(0), FLR(0), FLR(1), FLR(2), FLR(3)},
    {FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLD(1), FLD(1), FLD(1), FLD(1)},
    {FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLP(0), FLP(0), FLP(0), FLP(0), FLD(1), FLD(1), FLD(2), FLD(2)},
    {FLP(1), FLR(1), FLP(1), FLR(1), FLP(0), FLR(0), FLP(0), FLR(0), FLP(1), FLR(1), FLP(1), FLR(1), FLP(0), FLR(0), FLP(0), FLR(0)},
    {FLM, FLM, FLM, FLV, FLM, FLM, FLM, FLV, FLM, FLM, FLM, FLV, FLM, FLM, FLV, FLV},
    {FLP(3), FLP(2), FLP(1), FLP(0), FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV, FLV},
    {FLP(3), FLP(2), FLP(1), FLP(0), FLP(7), FLP(6), FLP(5), FLP(4), FLP(3), FLP(2), FLP(1), FLP(0), FLP(7), FLP(6), FLP(5), FLP(4)},
    {FLP(6), FLP(7), FLP(4), FLP(5), FLP(2), FLP(3), FLP(0), FLP(1), FLP(6), FLP(7), FLP(4), FLP(5), FLP(2), FLP(3), FLP(0), FLP(1)},
    {FLP(7), FLP(6), FLP(5), FLP(4), FLR(0), FLR(1), FLR(2), FLR(3), FLP(7), FLP(6), FLP(5), FLP(4), FLR(0), FLR(1), FLR(2), FLR(3)},
    {FLP(7), FLP(6), FLP(5), FLP(4), FLM, FLP(3), FLP(2), FLP(1), FLP(0), FLP(7), FLP(6), FLP(5), FLP(4), FLM, FLP(3), FLP(2)},
    {FLP(7), FLP(7), FLP(6), FLP(6), FLP(5), FLP(5), FLP(4), FLP(4), FLP(3), FLP(3), FLP(2), FLP(2), FLP(1), FLP(1), FLP(0), FLP(0)},
    {FLP(2), FLP(1), FLP(0), FLP(2), FLP(1), FLP(0), FLP(2), FLP(1), FLP(0), FLP(2), FLP(1), FLP(0), FLP(2), FLP(1), FLP(0), FLP(2)},
    {FLP(0), FLP(0), FLP(0), FLP(0), FLD(1), FLD(1), FLD(1), FLD(1), FLD(2), FLD(2), FLD(2), FLD(2), FLD(3), FLD(3), FLD(3), FLD(3)},
    {FLD(3), FLD(3), FLD(3), FLD(3), FLD(2), FLD(2), FLD(2), FLD(2), FLD(1), FLD(1), FLD(1), FLD(1), FLP(0), FLP(0), FLP(0), FLP(0)},
    {FLP(0), FLM, FLM, FLP(0), FLM, FLM, FLP(0), FLM, FLP(0), FLM, FLM, FLP(0), FLM, FLM, FLP(0), FLM},
    {FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV, FLM, FLV},
    {FLV, FLV, FLV, FLM, FLV, FLV, FLV, FLM, FLV, FLV, FLV, FLM, FLV, FLV, FLV, FLM},
    {FLR(0), FLR(1), FLR(2), FLR(3), FLR(4), FLR(5), FLR(6), FLR(7), FLR(0), FLR(1), FLR(2), FLR(3), FLR(4), FLR(5), FLR(6), FLR(7)},
    {FLP(7), FLP(6), FLP(5), FLP(4), FLP(3), FLP(2), FLP(1), FLP(0), FLM, FLM, FLM, FLM, FLM, FLM, FLM, FLM},
};

static int16_t pb_buf[PB_FRAMES] POOL;
static int16_t pd_buf[2u * PD_N] POOL;
static volatile uint8_t perf_kill;       /* main : tout couper (on quitte la page) */
static volatile int8_t perf_k[4];        /* main : FILTER -100..100 (- LPF, + HPF), CRUSH 0..100, THROW, DEPTH 0..100 */
static volatile uint32_t perf_held;      /* main : les touches tenues ou verrouillees (bit = touche d'effet) */
static volatile uint32_t perf_act;       /* audio : .. en marche */
static volatile uint8_t perf_type[PS_N]; /* main : l'effet de chaque touche (PT_*) */
static volatile int8_t perf_val[PS_N];   /* main : sa valeur */
static volatile uint8_t perf_throw;      /* audio : le THROW du RISER (0..100), pour main.c */
static uint32_t perf_ord[PS_N], perf_seq;
static volatile uint32_t pf_tempo = 120; /* main : le tempo */
static volatile uint8_t pf_playing;      /* main : la lecture */

static inline int32_t clamp(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline int32_t mulq16(int32_t a, uint32_t b) { return (int32_t)(((int64_t)a * (int64_t)b) >> 16); }
static const int16_t PF_SIN[257] = {0,804,1608,2410,3212,4011,4808,5602,6393,7179,7962,8739,9512,10278,11039,11793,12539,13279,14010,14732,15446,16151,16846,17530,18204,18868,19519,20159,20787,21403,22005,22594,23170,23731,24279,24811,25329,25832,26319,26790,27245,27683,28105,28510,28898,29268,29621,29956,30273,30571,30852,31113,31356,31580,31785,31971,32137,32285,32412,32521,32609,32678,32728,32757,32767,32757,32728,32678,32609,32521,32412,32285,32137,31971,31785,31580,31356,31113,30852,30571,30273,29956,29621,29268,28898,28510,28105,27683,27245,26790,26319,25832,25329,24811,24279,23731,23170,22594,22005,21403,20787,20159,19519,18868,18204,17530,16846,16151,15446,14732,14010,13279,12539,11793,11039,10278,9512,8739,7962,7179,6393,5602,4808,4011,3212,2410,1608,804,0,-804,-1608,-2410,-3212,-4011,-4808,-5602,-6393,-7179,-7962,-8739,-9512,-10278,-11039,-11793,-12539,-13279,-14010,-14732,-15446,-16151,-16846,-17530,-18204,-18868,-19519,-20159,-20787,-21403,-22005,-22594,-23170,-23731,-24279,-24811,-25329,-25832,-26319,-26790,-27245,-27683,-28105,-28510,-28898,-29268,-29621,-29956,-30273,-30571,-30852,-31113,-31356,-31580,-31785,-31971,-32137,-32285,-32412,-32521,-32609,-32678,-32728,-32757,-32767,-32757,-32728,-32678,-32609,-32521,-32412,-32285,-32137,-31971,-31785,-31580,-31356,-31113,-30852,-30571,-30273,-29956,-29621,-29268,-28898,-28510,-28105,-27683,-27245,-26790,-26319,-25832,-25329,-24811,-24279,-23731,-23170,-22594,-22005,-21403,-20787,-20159,-19519,-18868,-18204,-17530,-16846,-16151,-15446,-14732,-14010,-13279,-12539,-11793,-11039,-10278,-9512,-8739,-7962,-7179,-6393,-5602,-4808,-4011,-3212,-2410,-1608,-804,0};
static inline int32_t osc_sine(uint32_t ph) { /* une periode = 2^32, Q15 */
  uint32_t i = ph >> 24, f = (ph >> 8) & 0xFFFFu;
  return PF_SIN[i] + (int32_t)(((int64_t)(PF_SIN[i + 1] - PF_SIN[i]) * f) >> 16);
}
static inline uint32_t osc_tri(uint32_t ph) { return ph < 0x80000000u ? ph >> 15 : (~ph) >> 15; } /* 0..65535 */
static uint32_t pf_rng_s = 0x9E3779B9u;
static inline uint32_t rng(void) {
  pf_rng_s ^= pf_rng_s << 13, pf_rng_s ^= pf_rng_s >> 17, pf_rng_s ^= pf_rng_s << 5;
  return pf_rng_s;
}
static uint32_t beat_samples(void) { return 2646000u / (pf_tempo ? pf_tempo : 120u); } /* 44100 x 60 / tempo */

static uint32_t pv_index(uint32_t s, uint32_t n) { int v = perf_val[s]; return v < 0 ? 0u : (uint32_t)v >= n ? n - 1u : (uint32_t)v; }
static uint32_t perf_tape_ms(uint32_t s) { return PV_TAPE_MS[pv_index(s, perf_type[s] == PT_TDN ? PV_TDN_N : PV_TUP_N)]; }
/* FLEX : les doubles-croches enregistrees (8, ou 4 si elles ne tiennent pas) */
static uint32_t flex_n(void) { return 8u * (beat_samples() >> 2) <= PB_MAX ? 8u : 4u; }
/* la longueur a enregistrer (REPEAT, REVERSE, ROLL, FLEX) en echantillons a 44,1 kHz ; 0 = rien */
static uint32_t perf_len(uint32_t s) {
  uint32_t t = perf_type[s];
  if (t == PT_RPT || t == PT_REV) return beat_samples() >> pv_index(s, PV_DIV_N);
  if (t == PT_ROLL) return beat_samples() >> pv_index(s, 3);
  if (t == PT_FLEX) return flex_n() * (beat_samples() >> 2);
  return 0u;
}
static int perf_is_buf(uint32_t s) { /* les touches qui passent par le tampon */
  uint32_t t = perf_type[s];
  return t == PT_RPT || t == PT_REV || t == PT_ROLL || t == PT_FLEX || t == PT_GRAIN || t == PT_TDN ||
         (t == PT_TUP && perf_tape_ms(s) <= TUP_BUF_MS);
}
/* les touches utilisables au tempo : ce qui est plus long que le tampon ne l'est pas */
static uint32_t perf_avail(void) {
  uint32_t m = 0, s;
  for (s = 0; s < PS_N; s++)
    if (perf_type[s] != PT_NONE && perf_len(s) <= PB_MAX) m |= 1u << s;
  return m;
}

static struct {
  uint32_t ph, ph0, P, split;    /* echantillons depuis PLAY (ph0 : au debut du bloc) ; la double-croche ; ou elle tombe */
  uint32_t act, act0;
  uint8_t busy, sync;
  uint8_t mode, src, next, rev;  /* BM_*, la touche jouee (PS_N : aucune), celle qui attend le fondu, a l'envers */
  uint8_t state, odd, xrev, tup; /* 0 enregistre, 1 joue ; l'echantillon d'une paire ; l'ancienne boucle ; TAPE + */
  uint8_t rsh, xrsh, tdone, roll;
  uint32_t len, wr, rp, rst;     /* boucle (echantillons), trames ecrites, lecture, ROLL : echantillons a ce pas */
  uint32_t xrp, xlen, xn;
  uint32_t tpos, tt, tinv, tw;   /* TAPE : lecture (trames Q16, modulo le tampon), echantillons depuis le debut, 2^32 / T, ecriture */
  /* FLEX */
  uint8_t fpat, fstep, flive, fmute, frev, fsh;
  uint32_t fsl, fn, ft, fsub, fsc, foff;
  /* GRAINS */
  uint32_t glen, gp[2], gs[2], ginv;
  int32_t hl;
  int32_t w, wt;                 /* la part du tampon et sa cible, Q15 */
  /* modulations : la valeur de chacune en marche (-1 : coupee), leurs parts (Q15) et etats */
  int8_t mv[PT_NMOD];
  uint8_t mod;                   /* au moins une */
  int32_t gg, pg, sr, sf, sw, sp, sh, sv;  /* GATE gain, PUMP profondeur, parts RING, FLANGER, WOW, PHASER, WAH, VINYL */
  uint32_t gt, gper, pp, pinc, rph, rinc, fph, finc, wph, fph2, wtph;
  uint32_t pdw;
  int32_t ax1[8], ay1[8], aco, pfl, pfr;   /* PHASER : 4 passe-tout par cote, leur coefficient */
  int32_t wz[4];
  int16_t wk[4];
  int32_t pop;
  uint32_t rt;                   /* RISER : echantillons depuis le debut */
  /* filtres, CRUSH */
  int32_t lc, hc, la, ha;
  int32_t lz[4], hz[4];
  int16_t lk[4], hk[4];
  int32_t lq, hq;                /* LPF / HPF : k (1 / resonance), Q14 */
  uint32_t lt, ht;
  int32_t cw, cc, chl, chr;
  uint32_t cn;
} pf = {.src = PS_N, .next = PS_N, .lc = PF_TOP, .gg = 32768, .lq = 16384, .hq = 16384};

static uint32_t ramp_sh(uint32_t len) { /* la rampe d'une boucle : au plus un quart de sa longueur */
  uint32_t sh = SL_RAMP_LOG2;
  while (sh > 2u && (4u << sh) > len) sh--;
  return sh;
}
static uint32_t perf_pick(uint32_t a) { /* la touche du tampon a jouer : la derniere appuyee de celles en marche */
  uint32_t s, best = PS_N;
  for (s = 0; s < PS_N; s++)
    if (((a >> s) & 1u) && perf_is_buf(s) && (best == PS_N || perf_ord[s] - perf_ord[best] < 0x80000000u)) best = s;
  return best;
}
static void flex_load(void) { /* le pas du motif */
  uint8_t b = PF_FLEX[pf.fpat][pf.fstep & 15u];
  uint32_t e = b & 15u, div = b >> 6 & 3u;
  pf.fmute = (uint8_t)(b >> 5 & 1u), pf.frev = (uint8_t)(b >> 4 & 1u), pf.flive = e == 15u;
  if (!pf.flive) {
    pf.foff = (pf.fn - 1u - (e * pf.fn >> 3)) * pf.fsl;
    pf.fsub = pf.fsl >> div;
    if (pf.fsub < 32u) pf.fsub = 32u;
    pf.fsh = (uint8_t)ramp_sh(pf.fsub);
  }
  pf.ft = 0, pf.fsc = 0;
}
static void perf_buf_start(uint32_t s) {
  uint32_t t = perf_type[s];
  pf.src = (uint8_t)s, pf.next = PS_N;
  pf.wr = pf.rp = 0, pf.odd = 0, pf.xn = 0, pf.state = 0;
  if (t == PT_TDN || t == PT_TUP) {
    uint32_t T = perf_tape_ms(s) * 441u / 10u;
    pf.mode = BM_TAPE, pf.tup = t == PT_TUP, pf.tdone = 0;
    pf.tinv = 0xFFFFFFFFu / T;
    pf.tpos = 0, pf.tt = 0, pf.tw = 0;
  } else if (t == PT_FLEX) {
    pf.mode = BM_FLEX;
    pf.fpat = (uint8_t)pv_index(s, PV_FLEX_N), pf.fsl = beat_samples() >> 2, pf.fn = flex_n();
    pf.len = pf.fn * pf.fsl;
  } else if (t == PT_GRAIN) {
    pf.mode = BM_GRAIN;
    pf.glen = (uint32_t)PV_GRAIN_MS[pv_index(s, PV_GRAIN_N)] * 441u / 10u & ~1u;
    pf.gp[0] = 0, pf.gp[1] = pf.glen / 2u, pf.gs[0] = pf.gs[1] = 0;
    pf.ginv = 0x40000000u / (pf.glen / 2u);
  } else {
    pf.mode = BM_LOOP;
    pf.len = perf_len(s);
    pf.rev = t == PT_REV, pf.roll = t == PT_ROLL, pf.rst = 0;
    pf.rsh = (uint8_t)ramp_sh(pf.len);
  }
}
static int perf_is_rr(uint32_t s) { return s < PS_N && (perf_type[s] == PT_RPT || perf_type[s] == PT_REV); }

/* la touche du tampon devient s : une boucle plus courte de ce qui est enregistre bascule en fondu croise, sinon
 * l'ancien effet s'efface d'abord */
static void perf_buf_select(uint32_t s) {
  if (s == pf.src && pf.next == PS_N) return;
  if (s != PS_N && pf.mode == BM_LOOP && pf.state && perf_is_rr(s) && perf_is_rr(pf.src) && perf_len(s) <= 2u * pf.wr) {
    pf.xrp = pf.rp, pf.xlen = pf.len, pf.xrev = pf.rev, pf.xrsh = pf.rsh, pf.xn = SL_RAMP;
    pf.src = (uint8_t)s, pf.next = PS_N;
    pf.len = perf_len(s), pf.rev = perf_type[s] == PT_REV, pf.rsh = (uint8_t)ramp_sh(pf.len);
    pf.rp = 0;
    return;
  }
  if (pf.mode == BM_NONE || !pf.w) {
    if (s == PS_N) pf.src = PS_N, pf.next = PS_N;
    else perf_buf_start(s);
    return;
  }
  pf.src = PS_N;
  pf.next = (uint8_t)s;
}

static inline int32_t pf_mix(int32_t x, int32_t y, int32_t w) { return w == 32768 ? y : x + mulq16(y - x, (uint32_t)w << 1); }
static inline void pb_put(uint32_t f, int32_t v) { pb_buf[f] = (int16_t)clamp(v, -32768, 32767); }
/* echantillon s de ce qui est enregistre depuis 0 (n trames, n <= PB_FRAMES) : niveau x2 */
static inline int32_t pb_at(uint32_t s, uint32_t n) {
  uint32_t f = s >> 1 < n ? s >> 1 : n - 1u;
  int32_t p = pb_buf[f], q;
  if (s & 1u) q = f + 1u < n ? pb_buf[f + 1u] : p;
  else q = f ? pb_buf[f - 1u] : p;
  return (3 * p + q) >> 1;
}
static inline int32_t pb_loop(uint32_t rp, uint32_t len, int rev, uint32_t n, uint32_t sh) {
  uint32_t e = len - 1u - rp;
  int32_t y = pb_at(rev ? e : rp, n);
  if (rp < e) e = rp;
  if (e < (1u << sh)) y = (y * (int32_t)e) >> sh;
  return y;
}
/* enregistre une paire (mono : la moyenne des 4, / 2 pour la marge) ; 1 = une trame ecrite en f */
static inline int pb_rec(uint32_t f, int32_t l, int32_t r) {
  if (!pf.odd) {
    pf.hl = l + r, pf.odd = 1;
    return 0;
  }
  pf.odd = 0;
  pb_put(f, (pf.hl + l + r) >> 3);
  return 1;
}

static __attribute__((noinline)) void perf_buf_done(void) {
  if (pf.next != PS_N) perf_buf_start(pf.next);
  else pf.mode = BM_NONE;
}

/* TAPE : lu derriere l'ecriture (tampon circulaire), a la vitesse de la courbe ; 0 = rien a jouer */
static __attribute__((noinline)) int perf_tape(int32_t l, int32_t r, int32_t *y) {
  uint32_t u, sp, f, g, env;
  int32_t a, b, fr;
  if (pb_rec(pf.tw, l, r) && ++pf.tw >= PB_FRAMES) pf.tw = 0;
  if (pf.wr < 2u) return pf.wr += 1u - pf.odd, 0; /* (deux trames avant de lire) */
  u = (uint32_t)(((uint64_t)pf.tt * pf.tinv) >> 16);
  if (u > 65536u) u = 65536u;
  if (pf.tup) {
    uint32_t d = 65536u - u;
    if (pf.tdone || u >= 65536u) return pf.tdone = 1, 0; /* a la vitesse normale : le son direct revient */
    sp = 65536u - (uint32_t)(((uint64_t)d * d) >> 17);
    env = u >= 8192u ? 32768u : u << 2;
  } else {
    sp = 65536u - (uint32_t)(((uint64_t)u * u) >> 16);
    env = sp >= 8192u ? 32768u : sp << 2;
  }
  f = pf.tpos >> 16, fr = (int32_t)((pf.tpos >> 1) & 0x7FFFu);
  g = f + 1u >= PB_FRAMES ? 0u : f + 1u;
  a = pb_buf[f], b = pb_buf[g];
  *y = mulq16((a + (((b - a) * fr) >> 15)) * 2, env << 1);
  pf.tpos += sp >> 1, pf.tt++;
  if (pf.tpos >= (PB_FRAMES << 16)) pf.tpos -= PB_FRAMES << 16;
  return 1;
}
/* FLEX : le pas en cours ; 2 = le son direct */
static __attribute__((noinline)) int perf_flex(int32_t *y) {
  int r = 1;
  if (pf.flive) {
    r = 2;
  } else if (pf.fmute) {
    *y = 0;
  } else {
    uint32_t t = pf.frev ? pf.fsub - 1u - pf.fsc : pf.fsc;
    *y = pb_at(pf.foff + t, pf.wr);
    { /* adoucie aux deux bouts de la tranche */
      uint32_t e = pf.fsub - 1u - pf.fsc;
      if (pf.fsc < e) e = pf.fsc;
      if (e < (1u << pf.fsh)) *y = (*y * (int32_t)e) >> pf.fsh;
    }
  }
  if (++pf.fsc >= pf.fsub) pf.fsc = 0;
  if (++pf.ft >= pf.fsl) pf.fstep = (uint8_t)((pf.fstep + 1u) & 15u), flex_load();
  return r;
}
/* GRAINS : deux grains (fenetres en triangle) pris au hasard dans ce qui est enregistre */
static __attribute__((noinline)) int perf_grain(int32_t *y) {
  int32_t acc = 0;
  uint32_t h = pf.glen / 2u, g;
  if (pf.wr < h) return 0;
  for (g = 0; g < 2u; g++) {
    uint32_t p = pf.gp[g], tri = p < h ? p : pf.glen - p;
    if (!p) pf.gs[g] = (uint32_t)(((uint64_t)(rng() >> 16) * (pf.wr - h + 1u)) >> 16);
    acc += pb_at(2u * pf.gs[g] + p, pf.wr) * (int32_t)tri;
    pf.gp[g] = p + 1u < pf.glen ? p + 1u : 0u;
  }
  *y = (int32_t)(((int64_t)acc * pf.ginv) >> 30);
  return 1;
}

/* l'effet du tampon sur un echantillon : la part pf.w de ce qu'il joue, le reste en direct */
static inline void perf_buf(int32_t *pl, int32_t *pr) {
  int32_t l = *pl, r = *pr, y = 0, on = 0;
  if (pf.mode == BM_LOOP || pf.mode == BM_FLEX) {
    if (!pf.state) {
      if (pb_rec(pf.wr, l, r)) pf.wr++;
      if (++pf.rp >= pf.len) {
        pf.state = 1, pf.rp = 0;
        if (pf.mode == BM_FLEX) pf.fstep = 0, flex_load();
      }
    } else if (pf.mode == BM_FLEX) {
      on = perf_flex(&y);
      if (on == 2) y = 0;
    } else {
      y = pb_loop(pf.rp, pf.len, pf.rev, pf.wr, pf.rsh);
      if (pf.xn) {
        y += (pb_loop(pf.xrp, pf.xlen, pf.xrev, pf.wr, pf.xrsh) * (int32_t)pf.xn) >> SL_RAMP_LOG2;
        pf.xn--;
        if (++pf.xrp >= pf.xlen) pf.xrp = 0;
      }
      if (++pf.rp >= pf.len) {
        pf.rp = 0;
        if (pf.roll) { /* ROLL : la boucle se raccourcit de moitie a chaque temps, jusqu'a la 1/64 */
          uint32_t b = beat_samples();
          pf.rst += pf.len;
          if (pf.rst >= b && pf.len > (b >> 4)) pf.len >>= 1, pf.rsh = (uint8_t)ramp_sh(pf.len), pf.rst = 0;
        }
      }
      on = 1;
    }
  } else if (pf.mode == BM_TAPE) {
    on = perf_tape(l, r, &y);
  } else if (pf.mode == BM_GRAIN) {
    if (pf.wr < PB_FRAMES && pb_rec(pf.wr, l, r)) pf.wr++;
    on = perf_grain(&y);
  }
  pf.wt = on == 1 && pf.src != PS_N ? 32768 - perf_k[3] * 327 : 0;
  pf.w += clamp(pf.wt - pf.w, -SL_SLOPE, SL_SLOPE);
  if (pf.w) {
    *pl = pf_mix(l, y, pf.w);
    *pr = pf_mix(r, y, pf.w);
  } else if (pf.src == PS_N) {
    perf_buf_done();
  }
}

/* the ZDF state-variable filter at cutoff index i (30 Hz * 2^(i / 7), 0..63: up to 15.4 kHz), k = 1:
 * a1 a2 a3 in Q14 (tools: g = tan(pi fc / fs), a1 = 1 / (1 + g (g + k)), a2 = g a1, a3 = g a2) */
static const int16_t PF_SVF[64][3] = {
    {16349, 35, 0}, {16345, 39, 0}, {16341, 43, 0}, {16337, 47, 0}, {16332, 52, 0}, {16327, 57, 0}, {16321, 63, 0},
    {16314, 70, 0}, {16307, 77, 0}, {16299, 85, 0}, {16290, 94, 1}, {16280, 103, 1}, {16269, 114, 1},
    {16257, 126, 1}, {16244, 139, 1}, {16229, 153, 1}, {16213, 169, 2}, {16196, 186, 2}, {16176, 205, 3},
    {16154, 227, 3}, {16130, 250, 4}, {16104, 275, 5}, {16075, 303, 6}, {16043, 334, 7}, {16007, 368, 8},
    {15968, 406, 10}, {15925, 447, 13}, {15877, 492, 15}, {15824, 541, 19}, {15766, 596, 22}, {15702, 655, 27},
    {15631, 720, 33}, {15553, 791, 40}, {15467, 869, 49}, {15372, 953, 59}, {15267, 1046, 72}, {15151, 1146, 87},
    {15024, 1255, 105}, {14883, 1374, 127}, {14729, 1502, 153}, {14559, 1640, 185}, {14372, 1790, 223},
    {14166, 1950, 268}, {13940, 2121, 323}, {13692, 2304, 388}, {13420, 2499, 465}, {13122, 2704, 557},
    {12797, 2921, 667}, {12441, 3147, 796}, {12053, 3382, 949}, {11631, 3624, 1129}, {11173, 3870, 1341},
    {10677, 4119, 1589}, {10140, 4365, 1879}, {9562, 4605, 2218}, {8940, 4832, 2612}, {8274, 5040, 3070},
    {7563, 5219, 3602}, {6807, 5359, 4219}, {6006, 5444, 4934}, {5163, 5456, 5766}, {4282, 5369, 6733},
    {3372, 5149, 7863}, {2449, 4745, 9190},
};

/* one channel of a state-variable filter (k = 1): x in Q15 >> 2 ; hp : 0 passe-bas, 1 passe-haut, 2 passe-bande */
static inline int32_t pf_svf(int32_t x, int32_t *z, const int16_t *c, int hp) {
  int32_t v3 = x - z[1], v1 = (c[0] * z[0] + c[1] * v3) >> 14, v2 = z[1] + ((c[1] * z[0] + c[2] * v3) >> 14);
  z[0] = 2 * v1 - z[0];
  z[1] = 2 * v2 - z[1];
  return hp == 2 ? v1 : hp ? x - ((c[3] * v1) >> 14) - v2 : v2; /* c[3] : k (1 / Q), Q14 */
}
static inline int32_t pd_read(uint32_t d8, int ch) { /* la ligne courte, d8 echantillons en arriere (Q8) */
  uint32_t d = d8 >> 8, i = (pf.pdw - d) & (PD_N - 1u), j = (i - 1u) & (PD_N - 1u);
  int32_t a = pd_buf[2u * i + (uint32_t)ch], b = pd_buf[2u * j + (uint32_t)ch], f = (int32_t)(d8 & 255u);
  return a + (((b - a) * f) >> 8);
}
static inline int32_t softclip(int32_t x) {
  if (x > 24576) x = 24576 + ((x - 24576) >> 2);
  if (x < -24576) x = -24576 + ((x + 24576) >> 2);
  return clamp(x, -32767, 32767);
}
#define MV(t) pf.mv[(t) - PT_MOD0]
#define SLEW(s, on) ((s) += clamp(((on) ? 32768 : 0) - (s), -SL_SLOPE, SL_SLOPE))
/* les modulations sur un echantillon */
static __attribute__((noinline)) void perf_mods(int32_t *pl, int32_t *pr) {
  int32_t l = *pl, r = *pr;
  { /* GATE, PUMP : un gain */
    int32_t gt = 32768, g;
    if (MV(PT_GATE) >= 0) {
      uint32_t t = pf.gt, P = pf.P;
      int on = MV(PT_GATE) == 4 ? (t < P + P / 2u || (t >= 3u * P && t < 4u * P + P / 2u) || (t >= 6u * P && t < 7u * P))
                                : t < pf.gper / 2u;
      gt = on ? 32768 : 0;
      if (++pf.gt >= pf.gper) pf.gt = 0;
    }
    pf.gg += clamp(gt - pf.gg, -SL_SLOPE, SL_SLOPE);
    g = pf.gg;
    SLEW(pf.pg, MV(PT_PUMP) >= 0);
    if (pf.pg) {
      uint32_t d = 65536u - (pf.pp >> 16);
      int32_t dd = (int32_t)(((uint64_t)d * d) >> 17), dep = MV(PT_PUMP) >= 0 ? (MV(PT_PUMP) + 1) * 7372 : 29491;
      g = (int32_t)(((int64_t)g * (32768 - ((((dd * dep) >> 15) * pf.pg) >> 15))) >> 15);
      pf.pp += pf.pinc;
    }
    if (g < 32768) l = (int32_t)(((int64_t)l * g) >> 15), r = (int32_t)(((int64_t)r * g) >> 15);
  }
  SLEW(pf.sr, MV(PT_RING) >= 0);
  if (pf.sr) { /* RING */
    int32_t s = osc_sine(pf.rph);
    pf.rph += pf.rinc;
    l = pf_mix(l, (l * s) >> 15, pf.sr), r = pf_mix(r, (r * s) >> 15, pf.sr);
  }
  SLEW(pf.sw, MV(PT_WOW) >= 0);
  SLEW(pf.sf, MV(PT_FLAN) >= 0);
  if (pf.sw || pf.sf) { /* la ligne courte : WOW (bande usee) ou FLANGER */
    int32_t dl, dr, il = l, ir = r;
    if (pf.sw) {
      int32_t dep = MV(PT_WOW) >= 0 ? MV(PT_WOW) + 1 : 2;
      uint32_t d8 = (264u << 8) + (uint32_t)(((osc_sine(pf.wph) * 66 + osc_sine(pf.wtph) * 7) * dep) >> 9);
      pf.wph += 81147u, pf.wtph += 681835u; /* 0,83 Hz et 7 Hz */
      dl = pd_read(d8, 0), dr = pd_read(d8 + 512u, 1);
      pd_buf[2u * pf.pdw] = (int16_t)clamp(l, -32768, 32767), pd_buf[2u * pf.pdw + 1u] = (int16_t)clamp(r, -32768, 32767);
      l = pf_mix(l, softclip(dl + (dl >> 2)), pf.sw), r = pf_mix(r, softclip(dr + (dr >> 2)), pf.sw);
    } else {
      uint32_t a = (uint32_t)(osc_sine(pf.fph) + 32768), b = (uint32_t)(osc_sine(pf.fph + 0x40000000u) + 32768);
      pf.fph += pf.finc;
      dl = pd_read((13u << 8) + (a * 163u >> 8), 0), dr = pd_read((13u << 8) + (b * 163u >> 8), 1); /* 0,3 .. 5 ms */
      pd_buf[2u * pf.pdw] = (int16_t)clamp(il + (dl >> 1), -32768, 32767);
      pd_buf[2u * pf.pdw + 1u] = (int16_t)clamp(ir + (dr >> 1), -32768, 32767);
      l = pf_mix(l, softclip((l + dl) * 5 / 8), pf.sf), r = pf_mix(r, softclip((r + dr) * 5 / 8), pf.sf);
    }
    pf.pdw = (pf.pdw + 1u) & (PD_N - 1u);
  }
  SLEW(pf.sp, MV(PT_PHAS) >= 0);
  if (pf.sp) { /* PHASER : 4 passe-tout, avec retour */
    int32_t xl = l + (pf.pfl >> 1), xr = r + (pf.pfr >> 1), k, a = pf.aco;
    for (k = 0; k < 4; k++) {
      int32_t yl = ((a * (xl - pf.ay1[k])) >> 15) + pf.ax1[k], yr = ((a * (xr - pf.ay1[4 + k])) >> 15) + pf.ax1[4 + k];
      pf.ax1[k] = xl, pf.ay1[k] = yl, pf.ax1[4 + k] = xr, pf.ay1[4 + k] = yr;
      xl = yl, xr = yr;
    }
    pf.pfl = clamp(xl, -32767, 32767), pf.pfr = clamp(xr, -32767, 32767);
    l = pf_mix(l, softclip((l + xl) * 3 / 4), pf.sp), r = pf_mix(r, softclip((r + xr) * 3 / 4), pf.sp);
  }
  SLEW(pf.sh, MV(PT_WAH) >= 0);
  if (pf.sh) { /* WAH : un passe-bande qui balaie */
    int32_t bl = pf_svf(clamp(l >> 2, -32767, 32767), &pf.wz[0], pf.wk, 2) * 6;
    int32_t br = pf_svf(clamp(r >> 2, -32767, 32767), &pf.wz[2], pf.wk, 2) * 6;
    l = pf_mix(l, softclip(bl), pf.sh), r = pf_mix(r, softclip(br), pf.sh);
  }
  SLEW(pf.sv, MV(PT_VINYL) >= 0);
  if (pf.sv) { /* VINYL : craquements et souffle */
    int32_t amt = MV(PT_VINYL) >= 0 ? MV(PT_VINYL) + 1 : 1, n;
    uint32_t x = rng();
    if ((x >> 20) < (uint32_t)amt) pf.pop += (int32_t)(rng() >> 16) - 32768;
    pf.pop -= pf.pop >> 3;
    n = ((pf.pop >> 3) + ((int32_t)x >> (24 - amt))) * pf.sv >> 15;
    l += n, r += n;
  }
  *pl = l, *pr = r;
}

static __attribute__((noinline)) void perf_switch(uint32_t a) { perf_buf_select(perf_pick(a)); }
static uint32_t pf_lpf_m, pf_hpf_m; /* les touches LPF / HPF (perf_begin) */
static int32_t pf_sweep = -1, pf_rise = -1; /* SWEEP : la coupure (indice Q8) ; RISER : le passe-haut */

static __attribute__((noinline)) void perf_block(int32_t *out, uint32_t n) {
  uint32_t i, a = pf.act0, sh, hold;
  int32_t c = perf_k[1], lt, ht, ct;
  if (c) pf.cc = c;
  ct = c ? 32768 : 0;
  sh = 4u + (uint32_t)pf.cc * 7u / 100u;
  hold = sh - 3u;
  if (pf.split) perf_switch(a);
  for (i = 0; i < n; i++) {
    int32_t l = out[2 * i], r = out[2 * i + 1];
    if (i == pf.split) a = pf.act, perf_switch(a);
    if (pf.mode != BM_NONE) perf_buf(&l, &r);
    if (pf.mod) perf_mods(&l, &r);
    lt = (a & pf_lpf_m) || perf_k[0] < 0 || pf.lc < PF_TOP || pf_sweep >= 0 ? 32768 : 0;
    pf.la += clamp(lt - pf.la, -SL_SLOPE, SL_SLOPE);
    if (pf.la) {
      int32_t fl = softclip(pf_svf(clamp(l >> 2, -32767, 32767), &pf.lz[0], pf.lk, 0) * 4);
      int32_t fr = softclip(pf_svf(clamp(r >> 2, -32767, 32767), &pf.lz[2], pf.lk, 0) * 4);
      l = pf_mix(l, fl, pf.la), r = pf_mix(r, fr, pf.la);
    } else {
      pf.lz[0] = pf.lz[1] = pf.lz[2] = pf.lz[3] = 0;
    }
    ht = (a & pf_hpf_m) || perf_k[0] > 0 || pf.hc > 0 || pf_rise >= 0 ? 32768 : 0;
    pf.ha += clamp(ht - pf.ha, -SL_SLOPE, SL_SLOPE);
    if (pf.ha) {
      int32_t fl = softclip(pf_svf(clamp(l >> 2, -32767, 32767), &pf.hz[0], pf.hk, 1) * 4);
      int32_t fr = softclip(pf_svf(clamp(r >> 2, -32767, 32767), &pf.hz[2], pf.hk, 1) * 4);
      l = pf_mix(l, fl, pf.ha), r = pf_mix(r, fr, pf.ha);
    } else {
      pf.hz[0] = pf.hz[1] = pf.hz[2] = pf.hz[3] = 0;
    }
    pf.cw += clamp(ct - pf.cw, -SL_SLOPE, SL_SLOPE);
    if (pf.cw) {
      if (++pf.cn >= hold) {
        pf.cn = 0;
        pf.chl = ((l >> sh) << sh) + (1 << (sh - 1u));
        pf.chr = ((r >> sh) << sh) + (1 << (sh - 1u));
      }
      l = pf_mix(l, pf.chl, pf.cw), r = pf_mix(r, pf.chr, pf.cw);
    }
    out[2 * i] = l, out[2 * i + 1] = r;
  }
  pf.mod = 0;
  for (i = 0; i < PT_NMOD; i++)
    if (pf.mv[i] >= 0) pf.mod = 1;
  if (pf.gg < 32768 || pf.pg || pf.sr || pf.sf || pf.sw || pf.sp || pf.sh || pf.sv) pf.mod = 1;
  pf.busy = pf.act || pf.mode != BM_NONE || pf.w || pf.la || pf.ha || pf.cw || pf.mod || perf_k[0] || perf_k[1];
}

/* une periode synchronisee : phase (2^32 = une periode) au debut du bloc et son pas */
static uint32_t lfo_at(uint32_t per, uint32_t *inc) {
  *inc = 0xFFFFFFFFu / per;
  return (pf.ph0 % per) * *inc;
}
/* les coefficients a la coupure c (indice Q8) et au k = 1 / Q (Q14) : la table est pour k = 1 ; g = a2 / a1 en est tire,
 * puis a1 = 1 / (1 + g (g + k)), a2 = g a1, a3 = g a2 */
static void svf_coef(int16_t *k, int32_t c, int32_t kq) {
  int32_t i = c >> 8, f = c & 255, j, t[3], g, a1, a2;
  for (j = 0; j < 3; j++) t[j] = PF_SVF[i][j] + (((PF_SVF[i < 63 ? i + 1 : 63][j] - PF_SVF[i][j]) * f) >> 8);
  k[3] = (int16_t)kq;
  if (kq == 16384 || t[0] <= 0) {
    k[0] = (int16_t)t[0], k[1] = (int16_t)t[1], k[2] = (int16_t)t[2];
    return;
  }
  g = (t[1] << 14) / t[0];
  a1 = (int32_t)((1u << 28) / (uint32_t)(16384 + ((g * (g + kq)) >> 14)));
  a2 = (g * a1) >> 14;
  k[0] = (int16_t)a1, k[1] = (int16_t)a2, k[2] = (int16_t)((g * a2) >> 14);
}
/* LPF / HPF : la resonance (valeur 0..4) */
static const int16_t PF_RES_K[5] = {16384, 11469, 7373, 4588, 2458};
/* chaque bloc, avant perf_block : ce qui tourne, la double-croche, les filtres, les modulations. 1 = a faire */
static int perf_begin(uint32_t n) {
  uint32_t held = perf_kill ? 0u : perf_held, qm = 0, q, ph0, bnd, s, B, bar;
  uint32_t newest[PT_NMOD];
  int32_t m;
  if (!held && !pf.busy && !(perf_k[0] | perf_k[1])) { /* au repos : l'horloge seulement */
    pf.ph += n, pf.sync = 0, perf_act = 0, perf_throw = 0;
    return 0;
  }
  held &= perf_avail();
  for (s = 0; s < PS_N; s++) {
    uint32_t t = perf_type[s];
    if (t == PT_RPT || t == PT_REV || t == PT_ROLL || t == PT_FLEX) qm |= 1u << s; /* a la double-croche */
  }
  B = beat_samples(), pf.P = B >> 2, bar = 16u * pf.P;
  if (pf.sync) pf.ph = 0, pf.sync = 0;
  pf.ph0 = pf.ph;
  ph0 = pf.ph % pf.P;
  bnd = ph0 ? (pf.P - ph0 < n ? pf.P - ph0 : n) : 0u;
  pf.ph += n;
  pf.act &= held;
  pf.act |= held & ~qm;
  pf.act0 = pf.act;
  q = held & qm & ~pf.act;
  pf.split = n;
  if (q && (!pf_playing || bnd < n)) {
    pf.split = pf_playing ? bnd : 0u;
    pf.act |= q;
  }
  perf_act = pf.act;
  pf_lpf_m = pf_hpf_m = 0;
  for (s = 0; s < PT_NMOD; s++) pf.mv[s] = -1, newest[s] = PS_N;
  {
    uint32_t nl = PS_N, nh = PS_N;
    for (s = 0; s < PS_N; s++) { /* LPF / HPF : la resonance de la derniere appuyee */
      uint32_t t = perf_type[s];
      if (t != PT_LPF && t != PT_HPF) continue;
      if (t == PT_LPF) pf_lpf_m |= 1u << s;
      else pf_hpf_m |= 1u << s;
      if (!(pf.act >> s & 1u)) continue;
      if (t == PT_LPF && (nl == PS_N || perf_ord[s] - perf_ord[nl] < 0x80000000u)) nl = s;
      if (t == PT_HPF && (nh == PS_N || perf_ord[s] - perf_ord[nh] < 0x80000000u)) nh = s;
    }
    pf.lq = nl < PS_N ? PF_RES_K[pv_index(nl, 5)] : 16384;
    pf.hq = nh < PS_N ? PF_RES_K[pv_index(nh, 5)] : 16384;
  }
  for (s = 0; s < PS_N; s++) { /* les modulations en marche : la derniere appuyee de chaque sorte */
    uint32_t t = perf_type[s];
    if (t >= PT_MOD0 && t < PT_N && (pf.act >> s & 1u)) {
      uint32_t k = t - PT_MOD0;
      if (newest[k] == PS_N || perf_ord[s] - perf_ord[newest[k]] < 0x80000000u) newest[k] = s, pf.mv[k] = perf_val[s];
    }
  }
  for (s = 0; s < PT_NMOD; s++) {
    if (pf.mv[s] < 0 && newest[s] != PS_N) pf.mv[s] = 0;
    if (pf.mv[s] >= 0) pf.mod = 1;
  }
  if (MV(PT_GATE) >= 0) { /* GATE : la position dans sa periode */
    int v = MV(PT_GATE) > 4 ? 4 : MV(PT_GATE);
    pf.gper = v == 4 ? 8u * pf.P : B >> v;
    pf.gt = pf.ph0 % pf.gper;
  }
  if (MV(PT_PUMP) >= 0) pf.pp = lfo_at(B, &pf.pinc);
  if (MV(PT_RING) >= 0) pf.rinc = (uint32_t)PV_RING_HZ[MV(PT_RING) % PV_RING_N] * 97391u;
  if (MV(PT_FLAN) >= 0) pf.fph = lfo_at((bar >> 1) << (MV(PT_FLAN) & 3), &pf.finc);
  if (MV(PT_PHAS) >= 0) { /* le coefficient des passe-tout : 0,25 .. 0,9 */
    uint32_t inc, p = lfo_at((bar >> 1) << (MV(PT_PHAS) & 3), &inc);
    pf.aco = -31130 + (int32_t)((osc_tri(p) * 18000u) >> 16); /* v0.33 : -0,95 .. -0,4 : creux de 150 Hz a 2,5 kHz */
  }
  if (MV(PT_WAH) >= 0) {
    uint32_t inc, p = lfo_at((bar >> 3) << (MV(PT_WAH) & 3), &inc);
    svf_coef(pf.wk, (28 << 8) + (int32_t)((osc_tri(p) * (22u << 8)) >> 16), 16384);
  }
  pf_sweep = -1;
  if (MV(PT_SWEEP) >= 0) {
    if (pf.lq == 16384) pf.lq = 7373; /* SWEEP : un peu de resonance */
    uint32_t inc, p = lfo_at((bar >> 1) << (MV(PT_SWEEP) & 3), &inc);
    pf_sweep = PF_LOW + 1024 + (int32_t)((osc_tri(p) * (uint32_t)(PF_TOP - PF_LOW - 1024)) >> 16);
  }
  pf_rise = -1;
  if (MV(PT_RISER) >= 0) {
    if (pf.hq == 16384) pf.hq = 11469;
    uint32_t T = bar << (MV(PT_RISER) & 3), u;
    u = pf.rt >= T ? 65536u : (uint32_t)(((uint64_t)pf.rt * (0xFFFFFFFFu / T)) >> 16);
    pf_rise = (int32_t)((u * (uint32_t)((PF_TOP - PF_LOW) * 3 / 4)) >> 16);
    perf_throw = (uint8_t)(u * 100u >> 16);
    pf.rt += n;
  } else {
    pf.rt = 0, perf_throw = 0;
  }
  m = perf_k[0];
  {
    uint32_t t;
    int32_t lt = PF_TOP, ht = 0;
    pf.lt = (pf.act & pf_lpf_m) ? pf.lt + n : 0u;
    pf.ht = (pf.act & pf_hpf_m) ? pf.ht + n : 0u;
    if (pf.lt) {
      t = pf.lt < bar ? pf.lt : bar;
      lt = PF_TOP - (int32_t)((uint32_t)(PF_TOP - PF_LOW) / 64u * (t * 64u / bar));
    }
    if (m < 0 && PF_TOP + m * (PF_TOP - PF_LOW) / 100 < lt) lt = PF_TOP + m * (PF_TOP - PF_LOW) / 100;
    if (pf_sweep >= 0 && pf_sweep < lt) lt = pf_sweep;
    if (pf.ht) {
      t = pf.ht < bar ? pf.ht : bar;
      ht = (int32_t)((uint32_t)(PF_TOP - PF_LOW) / 64u * (t * 64u / bar));
    }
    if (m > 0 && m * (PF_TOP - PF_LOW) / 100 > ht) ht = m * (PF_TOP - PF_LOW) / 100;
    if (pf_rise > ht) ht = pf_rise;
    pf.lc += clamp(lt - pf.lc, -192, 192);
    pf.hc += clamp(ht - pf.hc, -192, 192);
    svf_coef(pf.lk, pf.lc, pf.lq), svf_coef(pf.hk, pf.hc, pf.hq);
  }
  pf.busy = 1;
  return 1;
}
static void perf_start(void) { pf.ph = 0, pf.sync = 1; } /* la lecture demarre : la double-croche aussi */
static void perf_press(uint32_t s, int down) {           /* main : une touche d'effet */
  if (s >= PS_N) return;
  if (down) perf_held |= 1u << s, perf_ord[s] = ++perf_seq;
  else perf_held &= ~(1u << s);
}
