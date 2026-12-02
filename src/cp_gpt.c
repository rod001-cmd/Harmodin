/* Compodin FM1 - ChordGPT v2 (style_engine.py, generate.py). Entiers seulement :
 * les probabilites sont en Q24 (x 2^24), les puissances passent par des logarithmes en base 2 (Q16). */
#include "cp_gpt.h"
#include "cp_render.h" /* cgm_identify */

extern const uint32_t GPT_PROBS[5][15][180]; /* cp_matrices.c : blues, bossa, jazz, pop, soul */

#define TARGET 66
#define LOW 40
#define HIGH 92
#define COLOR_FROM 3
#define NCELLS 180

/* ======================================================================== petits outils */
static int m12(int x) { return ((x % 12) + 12) % 12; }
static int iabs(int x) { return x < 0 ? -x : x; }

static uint32_t rnd(gpt_rng_t *s) {
  uint32_t x = *s ? *s : 0x9E3779B9u;
  x ^= x << 13, x ^= x >> 17, x ^= x << 5;
  return *s = x;
}
/* tirage "rng.random() < p" avec p en Q24 */
static int chance(gpt_rng_t *r, uint32_t p_q24) { return (rnd(r) >> 8) < p_q24; }
/* pour mille -> Q24 (x 16777,216) */
static uint32_t pm_q24(int pm) { return (uint32_t)(((uint64_t)pm * 17179869u) >> 10); }
static int rnd_below(gpt_rng_t *r, int n) { return (int)(((uint64_t)rnd(r) * (uint32_t)n) >> 32); }

/* division 64 bits faite a la main (la puce n'a pas la division 64 bits) */
static uint64_t udiv64(uint64_t n, uint64_t d) {
  uint64_t q = 0, r = 0;
  if (!d) return 0;
  for (int i = 63; i >= 0; i--) {
    r = (r << 1) | ((n >> i) & 1u);
    if (r >= d) r -= d, q |= (uint64_t)1 << i;
  }
  return q;
}
static uint32_t isqrt64(uint64_t x) {
  uint64_t r = 0, bit = (uint64_t)1 << 62;
  while (bit > x) bit >>= 2;
  while (bit) {
    if (x >= r + bit)
      x -= r + bit, r = (r >> 1) + bit;
    else
      r >>= 1;
    bit >>= 2;
  }
  return (uint32_t)r;
}

/* log2(x) en Q16, x > 0 */
static int32_t lg2(uint32_t x) {
  int msb = 31;
  while (!(x >> msb)) msb--;
  uint64_t m = ((uint64_t)x << 30) >> msb; /* mantisse dans [1, 2) en Q30 */
  int32_t y = (msb) << 16;
  for (int b = 15; b >= 0; b--) {
    m = (m * m) >> 30;
    if (m >= ((uint64_t)2 << 30)) m >>= 1, y |= 1 << b;
  }
  return y;
}
/* 2^(y / 65536) pour y <= 0, en Q20 (1.0 = 2^20) */
static uint32_t ex2(int32_t y) {
  static const uint32_t T[16] = {/* 2^(-2^-k) en Q31, k = 1..16 */
      1518500250u, 1805811301u, 1969251188u, 2056437387u, 2101467502u, 2124350982u, 2135885998u, 2141676973u, 2144578345u, 2146030505u, 2146756953u, 2147120270u, 2147301951u, 2147392798u, 2147438222u, 2147460935u};
  if (y > 0) y = 0;
  if (y <= -(30 << 16)) return 0;
  int ip = (-y) >> 16, fp = (-y) & 0xFFFF;
  uint64_t v = (uint64_t)1 << 31;
  for (int k = 0; k < 16; k++)
    if (fp & (1 << (15 - k))) v = (v * T[k]) >> 31;
  v >>= 11; /* Q31 -> Q20 */
  return (uint32_t)(v >> ip);
}

/* ======================================================================== styles */
enum { F_MAJ, F_MIN, F_DOM, F_SUS, F_HDIM, F_DIM, F_AUG, NB_FAM };
enum { OP_TRITONE, OP_BACKDOOR, OP_ALTERED, OP_MINOR_IV, OP_FLAT_SIX, OP_FLAT_SEVEN, OP_RELATIVE, OP_DIATONIC_THIRD,
       OP_SECDOM, OP_SUS, OP_SUS_FLOAT, OP_DIM_PASS, OP_CHROMATIC_UP, OP_CHROMATIC_APPROACH, OP_PLANING, OP_PLANING2,
       OP_CHROMATIC, OP_DOM_ALL, OP_MEDIANT, OP_CHROMATIC_MEDIANT, OP_BORROW, OP_LYDIAN, OP_TRITONE_ANY, OP_END = 255 };

typedef struct {
  const char *suf;
  uint8_t w;
} opt_t;
#define END {0, 0}

typedef struct {
  const char *name;
  uint8_t matrices[5]; /* poids en % : blues, bossa, jazz, pop, soul */
  const opt_t *colors[NB_FAM];
  uint8_t voicing;
  uint8_t subs[6], derail[7]; /* termines par OP_END */
  const opt_t *wild[NB_FAM];
  uint8_t fit, dominant_v;    /* fit = 0 : l'idiome sort volontiers de la gamme ; dominant_v : le V majeur joue en 7 */
} style_t;

/* -- pop */
static const opt_t POP_MAJ[] = {{"add9", 3}, {"", 3}, {"sus2", 2}, {"maj7", 1}, END}, POP_MIN[] = {{"m", 3}, {"m7", 3}, {"madd9", 2}, END},
                   POP_DOM[] = {{"7sus4", 3}, {"7", 2}, END}, POP_WMAJ[] = {{"sus2", 2}, {"add9", 2}, {"maj7", 1}, END},
                   POP_WMIN[] = {{"madd9", 2}, {"m7", 1}, END}, POP_WDOM[] = {{"7sus4", 2}, END};
/* -- blues */
static const opt_t BL_MAJ[] = {{"7", 6}, {"9", 2}, {"6", 1}, END}, BL_MIN[] = {{"m7", 3}, {"m9", 1}, END},
                   BL_DOM[] = {{"7", 4}, {"9", 3}, {"13", 2}, {"7#9", 1}, END}, BL_WDOM[] = {{"7#9", 3}, {"13", 2}, {"9", 2}, END},
                   BL_WMAJ[] = {{"7", 2}, {"9", 1}, END}, BL_WMIN[] = {{"m7", 1}, {"m9", 1}, END};
/* -- bossa */
static const opt_t BO_MAJ[] = {{"maj9", 5}, {"69", 3}, END}, BO_MIN[] = {{"m9", 5}, {"m6", 2}, END},
                   BO_DOM[] = {{"9", 3}, {"13", 3}, {"7b9", 2}, {"7#11", 1}, END}, BO_HDIM[] = {{"m7b5", 1}, END},
                   BO_WDOM[] = {{"7b9", 3}, {"7#11", 2}, {"13", 2}, END}, BO_WMAJ[] = {{"maj7#11", 2}, {"69", 2}, END},
                   BO_WMIN[] = {{"m69", 2}, {"m6", 1}, END};
/* -- jazz */
static const opt_t JZ_MAJ[] = {{"maj9", 4}, {"69", 3}, {"maj7", 2}, {"maj7#11", 1}, END},
                   JZ_MIN[] = {{"m9", 4}, {"m11", 3}, {"m7", 2}, {"m69", 1}, END},
                   JZ_DOM[] = {{"13", 3}, {"9", 2}, {"7b9", 2}, {"7#11", 1}, {"7alt", 1}, END}, JZ_HDIM[] = {{"m7b5", 1}, END},
                   JZ_DIM[] = {{"dim7", 1}, END}, JZ_WDOM[] = {{"7alt", 4}, {"7b9", 2}, {"7#9", 2}, {"7#11", 2}, END},
                   JZ_WMAJ[] = {{"maj7#11", 3}, {"aug", 1}, END}, JZ_WMIN[] = {{"m69", 2}, {"m11", 2}, END};
/* -- soul */
static const opt_t SO_MAJ[] = {{"maj9", 4}, {"add9", 3}, END}, SO_MIN[] = {{"m9", 4}, {"m11", 3}, END},
                   SO_DOM[] = {{"9sus4", 4}, {"13", 3}, {"7#9", 1}, END}, SO_WMAJ[] = {{"maj9", 2}, {"69", 2}, END},
                   SO_WMIN[] = {{"m11", 2}, END}, SO_WDOM[] = {{"9sus4", 3}, {"7#9", 2}, {"13", 1}, END};
/* -- neo-soul */
static const opt_t NS_MAJ[] = {{"maj9", 4}, {"maj7#11", 3}, {"69", 2}, END}, NS_MIN[] = {{"m11", 5}, {"m9", 3}, END},
                   NS_DOM[] = {{"9sus4", 4}, {"13", 3}, {"7#9", 2}, END}, NS_WMAJ[] = {{"maj7#11", 3}, {"maj9", 2}, END},
                   NS_WMIN[] = {{"m11", 3}, {"m69", 1}, END}, NS_WDOM[] = {{"9sus4", 2}, {"7#9", 2}, {"7alt", 1}, END};
/* -- gospel */
static const opt_t GO_MAJ[] = {{"maj9", 3}, {"69", 3}, {"add9", 2}, END}, GO_MIN[] = {{"m9", 4}, {"m11", 2}, END},
                   GO_DOM[] = {{"13", 3}, {"9sus4", 3}, {"7#9", 1}, END}, GO_DIM[] = {{"dim7", 1}, END},
                   GO_WMAJ[] = {{"69", 2}, {"maj9", 2}, END}, GO_WMIN[] = {{"m9", 2}, END},
                   GO_WDOM[] = {{"7#9", 2}, {"7b9", 2}, {"13", 2}, END};
/* -- funk */
static const opt_t FU_MAJ[] = {{"6", 3}, {"add9", 2}, {"9", 2}, END}, FU_MIN[] = {{"m7", 4}, {"m9", 3}, {"m11", 2}, END},
                   FU_DOM[] = {{"9", 4}, {"13", 2}, {"7#9", 3}, END}, FU_WDOM[] = {{"7#9", 3}, {"13", 2}, {"9sus4", 1}, END},
                   FU_WMIN[] = {{"m11", 2}, {"m9", 2}, END}, FU_WMAJ[] = {{"9", 2}, {"6", 1}, END};
/* -- musique de film */
static const opt_t FI_MAJ[] = {{"add9", 3}, {"maj7#11", 2}, {"sus2", 2}, {"", 1}, END},
                   FI_MIN[] = {{"madd9", 3}, {"m6", 2}, {"m", 1}, END}, FI_DOM[] = {{"7sus4", 2}, {"sus2", 1}, END},
                   FI_WMAJ[] = {{"maj7#11", 2}, {"add9", 2}, {"sus2", 1}, END}, FI_WMIN[] = {{"madd9", 2}, {"m6", 1}, END},
                   FI_WDOM[] = {{"7sus4", 1}, END};

#define X OP_END
static const style_t STYLES[GPT_STYLES] = {
    {"pop", {0, 0, 0, 100, 0}, {POP_MAJ, POP_MIN, POP_DOM}, V_OPEN, {OP_FLAT_SEVEN, OP_RELATIVE, OP_FLAT_SIX, X},
     {OP_BORROW, OP_FLAT_SEVEN, OP_FLAT_SIX, OP_MEDIANT, OP_SUS, X}, {POP_WMAJ, POP_WMIN, POP_WDOM}, 1, 0},
    {"blues", {100, 0, 0, 0, 0}, {BL_MAJ, BL_MIN, BL_DOM}, V_SHELL, {OP_DIM_PASS, OP_SECDOM, OP_TRITONE, X},
     {OP_DOM_ALL, OP_CHROMATIC, OP_SECDOM, OP_TRITONE, X}, {BL_WMAJ, BL_WMIN, BL_WDOM}, 0, 1},
    {"bossa", {0, 100, 0, 0, 0}, {BO_MAJ, BO_MIN, BO_DOM, 0, BO_HDIM}, V_DROP2, {OP_SECDOM, OP_TRITONE, X},
     {OP_CHROMATIC_APPROACH, OP_DIM_PASS, OP_TRITONE, OP_ALTERED, X}, {BO_WMAJ, BO_WMIN, BO_WDOM}, 1, 1},
    {"jazz", {0, 0, 100, 0, 0}, {JZ_MAJ, JZ_MIN, JZ_DOM, 0, JZ_HDIM, JZ_DIM}, V_ROOTLESS, {OP_TRITONE, OP_BACKDOOR, OP_SECDOM, X},
     {OP_TRITONE, OP_BACKDOOR, OP_ALTERED, OP_CHROMATIC_APPROACH, OP_PLANING, X}, {JZ_WMAJ, JZ_WMIN, JZ_WDOM}, 1, 1},
    {"soul", {0, 0, 0, 0, 100}, {SO_MAJ, SO_MIN, SO_DOM}, V_CLUSTER, {OP_MINOR_IV, OP_FLAT_SIX, OP_FLAT_SEVEN, X},
     {OP_MINOR_IV, OP_FLAT_SIX, OP_FLAT_SEVEN, OP_SECDOM, OP_BORROW, OP_CHROMATIC_APPROACH, X}, {SO_WMAJ, SO_WMIN, SO_WDOM}, 1, 1},
    {"neo-soul", {0, 0, 30, 0, 70}, {NS_MAJ, NS_MIN, NS_DOM}, V_QUARTAL, {OP_PLANING, OP_FLAT_SIX, OP_FLAT_SEVEN, OP_MINOR_IV, X},
     {OP_PLANING, OP_SUS_FLOAT, OP_PLANING2, OP_MEDIANT, OP_CHROMATIC, X}, {NS_WMAJ, NS_WMIN, NS_WDOM}, 1, 1},
    {"gospel", {0, 0, 0, 40, 60}, {GO_MAJ, GO_MIN, GO_DOM, 0, 0, GO_DIM}, V_OPEN, {OP_MINOR_IV, OP_DIM_PASS, OP_SECDOM, OP_SUS, X},
     {OP_SECDOM, OP_MINOR_IV, OP_DIM_PASS, OP_TRITONE, OP_CHROMATIC_APPROACH, X}, {GO_WMAJ, GO_WMIN, GO_WDOM, 0, 0, GO_DIM}, 1, 1},
    {"funk", {50, 0, 0, 0, 50}, {FU_MAJ, FU_MIN, FU_DOM}, V_STAB, {OP_SUS, OP_PLANING, OP_SECDOM, X},
     {OP_DOM_ALL, OP_PLANING, OP_PLANING2, OP_CHROMATIC, OP_TRITONE, X}, {FU_WMAJ, FU_WMIN, FU_WDOM}, 0, 1},
    {"film", {0, 0, 30, 70, 0}, {FI_MAJ, FI_MIN, FI_DOM}, V_WIDE, {OP_MEDIANT, OP_FLAT_SIX, OP_MINOR_IV, OP_FLAT_SEVEN, X},
     {OP_CHROMATIC_MEDIANT, OP_BORROW, OP_LYDIAN, OP_FLAT_SIX, OP_TRITONE_ANY, X}, {FI_WMAJ, FI_WMIN, FI_WDOM}, 1, 0},
};
#undef X
const char *const GPT_STYLE_NAMES[GPT_STYLES] = {"pop", "blues", "bossa", "jazz", "soul", "neo-soul", "gospel", "funk", "film"};

/* couleurs rares (repli quand un style n'a rien prevu) */
static const opt_t R_MAJ[] = {{"maj7#11", 2}, {"aug", 1}, {"69", 1}, END}, R_MIN[] = {{"m69", 2}, {"madd9", 1}, {"m6", 1}, END},
                   R_DOM[] = {{"7alt", 3}, {"7b9", 2}, {"7#11", 2}, {"7#9", 1}, END}, R_SUS[] = {{"9sus4", 1}, {"sus2", 1}, END},
                   R_HDIM[] = {{"m7b5", 1}, END}, R_DIM[] = {{"dim7", 1}, END}, R_AUG[] = {{"aug", 1}, END};
static const opt_t *const RARE[NB_FAM] = {R_MAJ, R_MIN, R_DOM, R_SUS, R_HDIM, R_DIM, R_AUG};

static const char *const PLAIN[NB_FAM] = {"", "m", "7", "sus4", "m7b5", "dim7", "aug"};
static const char *const TRIAD[NB_FAM] = {"", "m", "", "sus4", "dim", "dim", "aug"};
static const char *const FIT_ORDER[NB_FAM][5] = {{"maj7", "7", "6", "", 0}, {"m7", "m6", "m", 0}, {"7", "7sus4", "", 0},
                                                 {"sus4", "sus2", "", 0},     {"m7b5", "dim", 0},     {"dim", "dim7", 0}, {0}};
/* qualite ChordGPT mini (ordre des matrices) -> famille et suffixe */
static const uint8_t CGM_FAM[15] = {F_MAJ, F_MIN, F_DOM, F_MAJ, F_MIN, F_MAJ, F_MIN, F_DOM, F_SUS, F_SUS, F_DOM, F_HDIM, F_DIM, F_DIM, F_AUG};
static const char *const CGM_SUF[15] = {"", "m", "7", "maj7", "m7", "6", "m6", "9", "sus4", "sus2", "7sus4", "m7b5", "dim", "dim7", "aug"};

static int qi(const char *suf) { /* indice dans QUALITIES (Compodin) */
  for (int q = 0; q < NB_QUALITIES; q++)
    if (cp_streq(QUALITIES[q].suffix, suf)) return q;
  return 0;
}
static int family_of(int q) {
  static const char *const MAJ[] = {"", "maj7", "6", "add9", "maj9", "69", "maj7#11", "5"};
  static const char *const MIN[] = {"m", "m7", "m6", "m9", "m11", "m69", "madd9"};
  static const char *const DOM[] = {"7", "9", "13", "7b9", "7#9", "7#11", "7alt", "7sus4", "9sus4"};
  const char *s = QUALITIES[q].suffix;
  for (unsigned i = 0; i < 8; i++)
    if (cp_streq(s, MAJ[i])) return F_MAJ;
  for (unsigned i = 0; i < 7; i++)
    if (cp_streq(s, MIN[i])) return F_MIN;
  for (unsigned i = 0; i < 9; i++)
    if (cp_streq(s, DOM[i])) return F_DOM;
  if (cp_streq(s, "sus2") || cp_streq(s, "sus4")) return F_SUS;
  if (cp_streq(s, "m7b5")) return F_HDIM;
  if (cp_streq(s, "aug")) return F_AUG;
  return F_DIM;
}
static int tetrad(int q) { /* accord enrichi -> sa tetrade (ou triade) de base */
  static const char *const T[][2] = {{"maj9", "maj7"}, {"69", "6"},  {"maj7#11", "maj7"}, {"add9", ""},  {"5", ""},     {"9", "7"},
                                     {"13", "7"},      {"7b9", "7"}, {"7#9", "7"},        {"7#11", "7"}, {"7alt", "7"}, {"9sus4", "7sus4"},
                                     {"m9", "m7"},     {"m11", "m7"}, {"m69", "m6"},      {"madd9", "m"}};
  for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++)
    if (cp_streq(QUALITIES[q].suffix, T[i][0])) return qi(T[i][1]);
  return q;
}

static unsigned scale_mask(const gpt_t *g) {
  static const uint8_t MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, MIN[7] = {0, 2, 3, 5, 7, 8, 10};
  unsigned m = 0;
  for (int i = 0; i < 7; i++) m |= 1u << ((g->tonic + (g->minor ? MIN : MAJ)[i]) % 12);
  return m;
}
static int outside(int root, int q, unsigned scale) {
  int n = 0;
  for (int i = 0; i < QUALITIES[q].n; i++) n += !((scale >> m12(root + QUALITIES[q].ivs[i])) & 1u);
  return n;
}

/* tirage pondere parmi des options ; sharp (Q16) = exposant applique aux poids (65536 = poids tels quels) */
static int pick_opt(const opt_t *o, gpt_rng_t *r, int32_t sharp) {
  uint32_t w[16], total = 0;
  int n = 0;
  int32_t lmax = -(1 << 30), lw[16];
  for (; o[n].suf && n < 16; n++) {
    lw[n] = (int32_t)(((int64_t)lg2(o[n].w) * sharp) >> 16);
    if (lw[n] > lmax) lmax = lw[n];
  }
  for (int i = 0; i < n; i++) total += w[i] = ex2(lw[i] - lmax);
  uint32_t x = (uint32_t)(((uint64_t)(rnd(r) >> 8) * total) >> 24);
  for (int i = 0; i < n; i++) {
    if (x < w[i]) return qi(o[i].suf);
    x -= w[i];
  }
  return qi(o[n - 1].suf);
}

/* ======================================================================== mouvement (corpus contraste) */
void gpt_movement(int pq, const gpt_t *g, int L, uint32_t *out) {
  const style_t *st = &STYLES[g->style % GPT_STYLES];
  static uint32_t gen[NCELLS];
  for (int c = 0; c < NCELLS; c++) {
    uint32_t s = 0;
    for (int m = 0; m < 5; m++) s += GPT_PROBS[m][pq][c];
    gen[c] = s / 5;
  }
  int bw = L < 0 ? (-L * 250 > 1000 ? 1000 : -L * 250) : (L * 200 > 600 ? 600 : L * 200); /* part du style, pour mille */
  if (bw <= 0) {
    for (int c = 0; c < NCELLS; c++) out[c] = gen[c];
    return;
  }
  static uint64_t sty[NCELLS], con[NCELLS];
  uint64_t ssum = 0, csum = 0;
  for (int c = 0; c < NCELLS; c++) {
    uint64_t s = 0;
    for (int m = 0; m < 5; m++) s += (uint64_t)st->matrices[m] * GPT_PROBS[m][pq][c];
    sty[c] = s, ssum += s;
  }
  for (int c = 0; c < NCELLS; c++) {
    uint64_t sn = udiv64(sty[c] << 24, ssum);             /* style normalise, Q24 */
    uint32_t sq = isqrt64((uint64_t)gen[c] << 24);         /* racine du general, Q24 */
    con[c] = sq ? udiv64(sn << 24, sq) : 0;                /* p_style / p_general^0,5 */
    csum += con[c];
  }
  for (int c = 0; c < NCELLS; c++)
    out[c] = (uint32_t)udiv64((uint64_t)(1000 - bw) * gen[c] + (uint64_t)bw * udiv64(con[c] << 24, csum), 1000u);
}

/* exposant de choix (millièmes) : gauche resserre sur le plus typique ; droite favorise les moins attendus */
static int exponent_pm(int L) {
  if (L <= 0) return 1000 + 200 * -L;
  if (L <= 2) return 1000 - 100 * L;
  int e = 700 - 60 * (L - 3);
  return e < 250 ? 250 : e;
}

/* ======================================================================== habillage (idiome) */
static int functional(int root, int fam, const gpt_t *g) {
  if (root < 0) return fam;
  if (fam == F_MAJ && STYLES[g->style].dominant_v && m12(root - g->tonic) == 7) return F_DOM;
  return fam;
}

static int style_tetrad(int fam, const gpt_t *g, gpt_rng_t *r) {
  const opt_t *o = STYLES[g->style].colors[fam];
  if (!o) return qi(PLAIN[fam]);
  return tetrad(pick_opt(o, r, 65536));
}

/* hors gamme ? un habillage voisin qui y reste (couleurs du style, puis tetrades simples) */
static int fit(int root, int fam, int q, const gpt_t *g, gpt_rng_t *r, const opt_t *opts) {
  if (root < 0 || !g->use_scale || !STYLES[g->style].fit) return q;
  unsigned sc = scale_mask(g);
  if (outside(root, q, sc) == 0 || outside(root, qi(TRIAD[fam]), sc) > 0) return q;
  if (opts) {
    opt_t ok[16];
    int n = 0;
    for (int i = 0; opts[i].suf; i++)
      if (outside(root, qi(opts[i].suf), sc) == 0) ok[n++] = opts[i];
    ok[n].suf = 0, ok[n].w = 0;
    if (n) return pick_opt(ok, r, 65536);
  }
  for (int i = 0; FIT_ORDER[fam][i]; i++)
    if (outside(root, qi(FIT_ORDER[fam][i]), sc) == 0) return qi(FIT_ORDER[fam][i]);
  return q;
}

static int dress_raw(int root, int fam, const gpt_t *g, gpt_rng_t *r, int L, int base) {
  const style_t *st = &STYLES[g->style];
  int a = iabs(L);
  int plain = base >= 0 && family_of(base) == fam ? tetrad(base) : qi(TRIAD[fam]);
  if (a == 0) return plain;
  int f = (L <= -2 || L >= COLOR_FROM) ? functional(root, fam, g) : fam;
  if (a < COLOR_FROM) { /* +-1, +-2 : triades et tetrades */
    if (L < 0 && chance(r, a == 1 ? 5872026u : 10905190u)) return style_tetrad(f, g, r); /* 35 % / 65 % */
    return f == fam ? plain : style_tetrad(f, g, r);
  }
  int p = 350 + 100 * (a - COLOR_FROM); /* cran 3 : 35 % d'accords habilles ... 10 : tous */
  if (p > 1000) p = 1000;
  if (!chance(r, pm_q24(p))) return style_tetrad(f, g, r);
  if (L < 0) {
    const opt_t *o = st->colors[f];
    if (!o) return qi(PLAIN[f]);
    return pick_opt(o, r, 65536 + 19661 * (a - COLOR_FROM)); /* resserre : exposant 1 + 0,3 (a - 3) */
  }
  uint32_t qwild = pm_q24((a - COLOR_FROM) * 1000 / (GPT_LEVELS - COLOR_FROM));
  const opt_t *pool = chance(r, qwild) ? (st->wild[f] ? st->wild[f] : RARE[f]) : st->colors[f];
  if (!pool) return qi(PLAIN[f]);
  return pick_opt(pool, r, 65536);
}

static int dress(int root, int fam, const gpt_t *g, gpt_rng_t *r, int L, int base) {
  int q = dress_raw(root, fam, g, r, L, base);
  if (L < 0 || iabs(L) < COLOR_FROM) {
    int f = (L <= -2 || L >= COLOR_FROM) ? functional(root, fam, g) : fam;
    const opt_t *opts = L <= -COLOR_FROM ? STYLES[g->style].colors[f] : 0;
    q = fit(root, family_of(q), q, g, r, opts);
  }
  return q;
}

/* ======================================================================== voicings de style */
static int has(const int *v, int n, int x) {
  for (int i = 0; i < n; i++)
    if (v[i] == x) return 1;
  return 0;
}
static int sort_unique(int *v, int n) {
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && v[j - 1] > v[j]; j--) {
      int t = v[j];
      v[j] = v[j - 1], v[j - 1] = t;
    }
  int m = 0;
  for (int i = 0; i < n; i++)
    if (!m || v[m - 1] != v[i]) v[m++] = v[i];
  return m;
}
/* la fondamentale reste toujours la note la plus grave */
static int root_below(int *rel, int n) {
  n = sort_unique(rel, n);
  if (m12(rel[0]) == 0) return n;
  for (int i = n; i > 0; i--) rel[i] = rel[i - 1];
  rel[0] = rel[1] - m12(rel[1]);
  return n + 1;
}

int gpt_shape(int q, int vtype, int *rel) {
  const quality_t *Q = &QUALITIES[q];
  int pcs[12], np = 0, n = 0;
  for (int i = 0; i < Q->n; i++) pcs[np++] = Q->ivs[i] % 12;
  np = sort_unique(pcs, np);
  int third = -1, seventh = -1, fifth = -1;
  static const int T3[4] = {4, 3, 5, 2}, T7[3] = {10, 11, 9}, T5[3] = {7, 6, 8};
  for (int i = 0; i < 4 && third < 0; i++)
    if (has(pcs, np, T3[i])) third = T3[i];
  for (int i = 0; i < 3 && seventh < 0; i++)
    if (has(pcs, np, T7[i])) seventh = T7[i];
  int others[12], no = 0;
  for (int i = 0; i < np; i++)
    if (pcs[i] != 0 && pcs[i] != 7 && pcs[i] != third) others[no++] = pcs[i];
  int ext[6], ne = 0;
  for (int i = 0; i < Q->n; i++)
    if (Q->ivs[i] > 12) ext[ne++] = Q->ivs[i];
  if (vtype == V_ROOTLESS && np >= 4) {
    int rest[12], nr = 0;
    for (int i = 0; i < np; i++)
      if (pcs[i]) rest[nr++] = pcs[i];
    if (nr >= 5 && has(rest, nr, 7)) {
      int k = 0;
      for (int i = 0; i < nr; i++)
        if (rest[i] != 7) rest[k++] = rest[i];
      nr = k;
    }
    for (int i = 0; i < nr; i++) rel[n++] = rest[i] + 12;
    return root_below(rel, n);
  }
  if (vtype == V_DROP2) {
    int top[12], nt = 0, from = np > 4 ? np - 4 : 0;
    for (int i = from; i < np; i++) top[nt++] = pcs[i];
    if (nt >= 4) {
      int second = top[nt - 2], k = 0;
      for (int i = 0; i < nt; i++)
        if (top[i] != second) top[k++] = top[i];
      top[k++] = second - 12;
      nt = sort_unique(top, k);
    }
    for (int i = 0; i < nt; i++) rel[n++] = top[i] + 12;
    return root_below(rel, n);
  }
  if (vtype == V_SHELL) {
    for (int i = 0; i < 3 && fifth < 0; i++)
      if (has(pcs, np, T5[i])) fifth = T5[i];
    if (fifth < 0) fifth = 7;
    rel[n++] = 0;
    rel[n++] = seventh >= 0 ? seventh : fifth;
    rel[n++] = (third >= 0 ? third : fifth) + 12;
    if (fifth != 7) rel[n++] = fifth;
    if (ne) rel[n++] = ext[0];
    return sort_unique(rel, n);
  }
  if (vtype == V_OPEN || vtype == V_WIDE) {
    rel[n++] = 0;
    if (has(pcs, np, 7)) rel[n++] = 7;
    if (third >= 0) rel[n++] = third + (vtype == V_WIDE ? 24 : 12);
    for (int i = 0; i < no; i++) rel[n++] = others[i] + 12;
    return sort_unique(rel, n);
  }
  if (vtype == V_CLUSTER) {
    rel[n++] = 0;
    for (int i = 0; i < np; i++)
      if (pcs[i]) rel[n++] = pcs[i] + 12;
    return n;
  }
  if (vtype == V_QUARTAL) {
    int left[12], nl = 0, cur = 0;
    for (int i = 0; i < np; i++)
      if (pcs[i]) left[nl++] = pcs[i];
    rel[n++] = 0;
    while (nl) {
      int best = 0;
      for (int i = 1; i < nl; i++)
        if (iabs(m12(left[i] - cur) - 5) < iabs(m12(left[best] - cur) - 5)) best = i;
      int step = m12(left[best] - cur);
      cur += step ? step : 12;
      rel[n++] = cur;
      for (int i = best; i < nl - 1; i++) left[i] = left[i + 1];
      nl--;
    }
    return n;
  }
  if (vtype == V_STAB) {
    int rest[12], nr = 0;
    for (int i = 0; i < np; i++)
      if (pcs[i]) rest[nr++] = pcs[i];
    if (!nr)
      for (int i = 0; i < np; i++) rest[nr++] = pcs[i];
    for (int i = 0; i < nr; i++) rel[n++] = rest[i] + 12;
    return root_below(rel, n);
  }
  for (int i = 0; i < Q->n; i++) rel[n++] = Q->ivs[i]; /* serre : position fondamentale */
  return sort_unique(rel, n);
}

static int chord_sum(const chord_t *c) {
  int s = 0;
  for (int i = 0; i < c->n; i++) s += c->notes[i];
  return s;
}

/* place a l'octave la plus naturelle : moyenne au plus pres de la cible tnum / tden
 * (avec un accord precedent : 0,6 x ecart a la cible + 0,4 x ecart a l'accord precedent) */
void gpt_place(int root_pc, const int *rel, int n, int tnum, int tden, const chord_t *prev, chord_t *out) {
  int best = -1, bc = 0, pn = prev && prev->n ? prev->n : 0, sp = pn ? chord_sum(prev) : 0;
  for (int octv = 2; octv < 8; octv++) {
    int base = 12 * octv + root_pc, lo = 999, hi = -999, S = 0;
    for (int i = 0; i < n; i++) {
      int x = base + rel[i];
      lo = x < lo ? x : lo, hi = x > hi ? x : hi, S += x;
    }
    if (lo < LOW - 12 || hi > HIGH + 12) continue;
    int cost = iabs(S * tden - tnum * n);
    if (pn) cost = 6 * pn * cost + 4 * tden * iabs(S * pn - sp * n);
    if (best < 0 || cost < bc) best = octv, bc = cost;
  }
  int base = best < 0 ? 60 + root_pc : 12 * best + root_pc;
  out->n = (uint8_t)(n > CH_MAX ? CH_MAX : n);
  for (int i = 0; i < out->n; i++) {
    int x = base + rel[i];
    out->notes[i] = (uint8_t)(x < 0 ? 0 : x > 127 ? 127 : x);
  }
  ch_sort(out);
}

static int chord_cmp(const chord_t *a, const chord_t *b) {
  for (int i = 0; i < a->n && i < b->n; i++)
    if (a->notes[i] != b->notes[i]) return a->notes[i] < b->notes[i] ? -1 : 1;
  return a->n - b->n;
}

/* voicing serre, renversements doux : la position fondamentale d'abord, le 1er renversement seulement
 * s'il enchaine nettement mieux. Avec rng : tirage parmi les 3 meilleures possibilites. */
void gpt_gentle(const chord_t *notes, const chord_t *prev, gpt_rng_t *rng, chord_t *out) {
  chord_t base = *notes, cur, cand[CH_MAX * 3];
  int cost[CH_MAX * 3], nc = 0, n = base.n;
  ch_sort(&base);
  int rnum = prev && prev->n ? chord_sum(prev) : chord_sum(&base), rden = prev && prev->n ? prev->n : n;
  int root_pc = base.notes[0] % 12;
  cur = base;
  for (int k = 0; k < n; k++) {
    for (int sh = -12; sh <= 12; sh += 12) {
      chord_t c = cur;
      int ok = 1, S = 0;
      for (int i = 0; i < n; i++) c.notes[i] = (uint8_t)(cur.notes[i] + sh), S += c.notes[i];
      ok = c.notes[0] >= LOW - 6 && c.notes[n - 1] <= HIGH + 12;
      if (!ok) continue;
      int bass = m12(c.notes[0] - root_pc);
      if (k > 0) {
        int r, q;
        if (!ch_recognize(&c, &r, &q) || r != root_pc) continue; /* renversement ambigu : on l'ecarte */
        if (bass != 3 && bass != 4) continue;                    /* seulement la tierce a la basse */
      }
      int pen = k == 0 ? 0 : 3 * n * rden;
      int x = iabs(S * rden - rnum * n) + pen;
      /* insertion triee : cout, puis notes */
      int j = nc;
      while (j > 0 && (cost[j - 1] > x || (cost[j - 1] == x && chord_cmp(&cand[j - 1], &c) > 0))) j--;
      for (int m = nc; m > j; m--) cand[m] = cand[m - 1], cost[m] = cost[m - 1];
      cand[j] = c, cost[j] = x, nc++;
    }
    uint8_t lo = cur.notes[0]; /* renversement suivant */
    for (int i = 0; i < n - 1; i++) cur.notes[i] = cur.notes[i + 1];
    cur.notes[n - 1] = (uint8_t)(lo + 12);
    ch_sort(&cur);
  }
  if (!nc) {
    *out = base;
    return;
  }
  if (!rng) {
    *out = cand[0];
    return;
  }
  int top = nc < 3 ? nc : 3, d = n * rden;
  uint32_t w[3], total = 0;
  for (int i = 0; i < top; i++) total += w[i] = (uint32_t)(((uint32_t)d << 20) / (uint32_t)(d + cost[i])); /* 1 / (1 + cout) */
  uint32_t x = (uint32_t)(((uint64_t)(rnd(rng) >> 8) * total) >> 24);
  for (int i = 0; i < top; i++) {
    if (x < w[i]) {
      *out = cand[i];
      return;
    }
    x -= w[i];
  }
  *out = cand[top - 1];
}

/* notes MIDI d'un accord ; vtype -1 = voicing du style ; V_GENTLE = serre, renversements doux */
static void voice(int root, int q, const gpt_t *g, int tnum, int tden, const chord_t *prev, int vtype, gpt_rng_t *rng, chord_t *out) {
  int rel[16], n;
  if (vtype == V_GENTLE) {
    chord_t tmp;
    n = 0;
    for (int i = 0; i < QUALITIES[q].n; i++) rel[n++] = QUALITIES[q].ivs[i];
    n = sort_unique(rel, n);
    gpt_place(root, rel, n, tnum, tden, 0, &tmp);
    gpt_gentle(&tmp, prev, rng, out);
    return;
  }
  if (vtype < 0) vtype = STYLES[g->style].voicing;
  n = gpt_shape(q, vtype, rel);
  gpt_place(root, rel, n, tnum, tden, prev, out);
  if (vtype == V_STAB) gpt_place(root, rel, n, tnum + 5 * tden, tden, 0, out);
  int r, qq;
  if (!ch_recognize(out, &r, &qq) || r != m12(root)) { /* voicing ambigu : position fondamentale */
    n = 0;
    for (int i = 0; i < QUALITIES[q].n; i++) rel[n++] = QUALITIES[q].ivs[i];
    n = sort_unique(rel, n);
    gpt_place(root, rel, n, tnum, tden, prev, out);
  }
}

/* ======================================================================== substitutions et deraillements */
int gpt_diatonic_family(int root, const gpt_t *g) {
  static const uint8_t MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, MIN[7] = {0, 2, 3, 5, 7, 8, 10};
  int sc[7];
  for (int i = 0; i < 7; i++) sc[i] = (g->tonic + (g->minor ? MIN : MAJ)[i]) % 12;
  sort_unique(sc, 7);
  int i = -1;
  for (int k = 0; k < 7; k++)
    if (sc[k] == m12(root)) i = k;
  if (i < 0) return -1;
  int third = m12(sc[(i + 2) % 7] - root), fifth = m12(sc[(i + 4) % 7] - root);
  if (third == 4) return fifth == 7 ? F_MAJ : F_AUG;
  return fifth == 7 ? F_MIN : F_DIM;
}

typedef struct {
  int root, fam, q; /* q = -1 : pas de suffixe impose */
} op_res_t;

static int choose(gpt_rng_t *r, const int *v, int n) { return v[rnd_below(r, n)]; }

static int apply_op(int op, int root, int fam, const gpt_t *g, gpt_rng_t *r, int nxt_root, op_res_t *o) {
  int t = g->tonic % 12;
  static const int PM1[2] = {1, -1}, PM2[2] = {2, -2}, MED[4] = {3, 4, 8, 9};
  o->q = -1;
  switch (op) {
    case OP_TRITONE:
      if (fam != F_DOM) return 0;
      o->root = m12(root + 6), o->fam = F_DOM;
      return 1;
    case OP_BACKDOOR:
      if (fam != F_DOM) return 0;
      o->root = m12(root + 3), o->fam = F_DOM;
      return 1;
    case OP_ALTERED: {
      static const char *const A[3] = {"7alt", "7b9", "7#9"};
      if (fam != F_DOM) return 0;
      o->root = root, o->fam = F_DOM, o->q = qi(A[rnd_below(r, 3)]);
      return 1;
    }
    case OP_MINOR_IV:
      if (fam != F_MAJ || !(root == m12(t + 5) || (g->minor && root == t))) return 0;
      o->root = root, o->fam = F_MIN;
      return 1;
    case OP_FLAT_SIX:
      if (root == t) return 0;
      o->root = m12(t + 8), o->fam = F_MAJ;
      return 1;
    case OP_FLAT_SEVEN:
      if (root == t) return 0;
      o->root = m12(t + 10), o->fam = F_MAJ;
      return 1;
    case OP_RELATIVE:
      if (fam == F_MAJ) return o->root = m12(root + 9), o->fam = F_MIN, 1;
      if (fam == F_MIN) return o->root = m12(root + 3), o->fam = F_MAJ, 1;
      return 0;
    case OP_DIATONIC_THIRD: { /* tierce au-dessus ou au-dessous, dans la gamme (ordre au hasard) */
      int d[4] = {3, 4, 8, 9};
      for (int i = 3; i > 0; i--) {
        int j = rnd_below(r, i + 1), x = d[i];
        d[i] = d[j], d[j] = x;
      }
      for (int i = 0; i < 4; i++) {
        int rr = m12(root + d[i]), f = gpt_diatonic_family(rr, g);
        if (f == F_MAJ || f == F_MIN) return o->root = rr, o->fam = f, 1;
      }
      return 0;
    }
    case OP_SECDOM:
      if (nxt_root < 0) return 0;
      o->root = m12(nxt_root + 7), o->fam = F_DOM;
      return 1;
    case OP_SUS:
      if (fam != F_DOM && fam != F_MAJ) return 0;
      o->root = root, o->fam = F_SUS;
      return 1;
    case OP_SUS_FLOAT:
      o->root = root, o->fam = F_DOM, o->q = qi("9sus4");
      return 1;
    case OP_DIM_PASS:
      if (nxt_root < 0) return 0;
      o->root = m12(nxt_root - 1), o->fam = F_DIM, o->q = qi("dim7");
      return 1;
    case OP_CHROMATIC_UP:
      o->root = m12(root + 1), o->fam = F_DIM, o->q = qi("dim7");
      return 1;
    case OP_CHROMATIC_APPROACH: {
      int target = nxt_root >= 0 ? nxt_root : root;
      o->root = m12(target + choose(r, PM1, 2)), o->fam = F_DOM;
      return 1;
    }
    case OP_PLANING:
    case OP_CHROMATIC:
      o->root = m12(root + choose(r, PM1, 2)), o->fam = fam;
      return 1;
    case OP_PLANING2:
      o->root = m12(root + choose(r, PM2, 2)), o->fam = fam;
      return 1;
    case OP_DOM_ALL:
      if (fam != F_MAJ && fam != F_MIN) return 0;
      o->root = root, o->fam = F_DOM;
      return 1;
    case OP_MEDIANT:
      if (fam != F_MAJ && fam != F_MIN) return 0;
      o->root = m12(root + choose(r, MED, 4)), o->fam = F_MAJ;
      return 1;
    case OP_CHROMATIC_MEDIANT: {
      static const int F3[3] = {F_MAJ, F_MAJ, F_MIN};
      o->root = m12(root + choose(r, MED, 4));
      o->fam = choose(r, F3, 3);
      return 1;
    }
    case OP_BORROW: /* emprunt au mode parallele */
      if (g->minor) {
        static const int R[3][2] = {{5, F_MAJ}, {7, F_DOM}, {0, F_MAJ}};
        int k = rnd_below(r, 3);
        o->root = m12(t + R[k][0]), o->fam = R[k][1];
      } else {
        static const int R[4][2] = {{3, F_MAJ}, {8, F_MAJ}, {10, F_MAJ}, {5, F_MIN}};
        int k = rnd_below(r, 4);
        o->root = m12(t + R[k][0]), o->fam = R[k][1];
      }
      return 1;
    case OP_LYDIAN:
      if (fam != F_MAJ) return 0;
      if (rnd_below(r, 2) == 0)
        o->root = root, o->fam = F_MAJ, o->q = qi("maj7#11");
      else
        o->root = m12(root + 2), o->fam = F_MAJ;
      return 1;
    case OP_TRITONE_ANY:
      o->root = m12(root + 6), o->fam = fam;
      return 1;
  }
  return 0;
}

static int try_ops(const uint8_t *ops_in, int root, int fam, const gpt_t *g, gpt_rng_t *r, int nxt_root, op_res_t *o) {
  uint8_t ops[8];
  int n = 0;
  while (n < 8 && ops_in[n] != OP_END) ops[n] = ops_in[n], n++;
  for (int i = n - 1; i > 0; i--) { /* ordre au hasard */
    int j = rnd_below(r, i + 1);
    uint8_t x = ops[i];
    ops[i] = ops[j], ops[j] = x;
  }
  for (int i = 0; i < n; i++)
    if (apply_op(ops[i], root, fam, g, r, nxt_root, o) && (o->root != root || o->fam != fam || o->q >= 0)) return 1;
  return 0;
}

/* deraillements cote droit au cran L : probabilite (Q24) et operations */
static uint32_t derail_plan(int L, const gpt_t *g, uint8_t *ops) {
  ops[0] = OP_END;
  if (L <= 1) return 0;
  if (L == 2) {
    ops[0] = OP_RELATIVE, ops[1] = OP_BORROW, ops[2] = OP_END;
    return 2516582u; /* 0,15 */
  }
  const uint8_t *all = STYLES[g->style].derail;
  int n = 0;
  while (all[n] != OP_END) n++;
  int k = 2 + (L - 3) / 2;
  if (k > n) k = n;
  for (int i = 0; i < k; i++) ops[i] = all[i];
  ops[k] = OP_END;
  return pm_q24(200 + 80 * (L - 3));
}

/* ======================================================================== GENERER */
void gpt_level_label(int L, char *out, int size) {
  char b[8];
  if (L == 0) {
    cp_strcpy(out, "sans style", size);
    return;
  }
  cp_strcpy(out, L < 0 ? "idiome " : "improb. ", size);
  cp_itoa(L < 0 ? -L : L, b);
  cp_strcat(out, b, size);
}

void gpt_default(gpt_t *g) { g->style = 0, g->level = 0, g->tonic = 0, g->minor = 0, g->use_scale = 1; }

typedef struct {
  int32_t lp;   /* log2 du poids */
  uint8_t root, fam, q;
} cell_t;

void gpt_next_chord(const chord_t *prev, const gpt_t *g, gpt_rng_t *rng, chord_t *out) {
  static uint32_t mv[NCELLS];
  static cell_t cells[NCELLS];
  static uint32_t w[NCELLS];
  int L = g->level, proot, pq, nc = 0;
  int has_prev = prev && prev->n;
  if (has_prev)
    cgm_identify(prev, &proot, &pq);
  else
    proot = g->tonic, pq = g->minor ? 1 : 0;
  unsigned sc = g->use_scale ? scale_mask(g) : 0x0FFF;
  /* une note hors gamme : x 0,12 (puis moins severe loin a droite) ; log2(0,12) = -3,0589 */
  int ex = L <= 3 ? 1000 : (1000 - 100 * (L - 3) < 300 ? 300 : 1000 - 100 * (L - 3));
  int32_t l_oos = (int32_t)(-200468 * ex / 1000);
  gpt_movement(pq, g, L, mv);
  for (int c = 0; c < NCELLS; c++) {
    int interval = c / 15, q = c % 15, root = m12(proot + interval), fam = CGM_FAM[q];
    if (interval == 0 && q == pq) continue;
    if (fam == F_AUG && iabs(L) < 5) continue;                  /* augmente : seulement loin a droite */
    if ((fam == F_DIM || fam == F_HDIM) && L > 0 && L < 4) continue; /* premiers crans improbables : pas de diminues */
    int32_t lp = lg2(mv[c] ? mv[c] : 1);
    if ((fam == F_DIM || fam == F_HDIM || fam == F_AUG) && L > 0) lp += -113834; /* x 0,3 */
    lp += outside(root, qi(CGM_SUF[q]), sc) * l_oos;
    cells[nc].lp = lp, cells[nc].root = (uint8_t)root, cells[nc].fam = (uint8_t)fam, cells[nc].q = (uint8_t)qi(CGM_SUF[q]);
    nc++;
  }
  for (int i = 1; i < nc; i++) /* du plus probable au moins probable (tri stable) */
    for (int j = i; j > 0 && cells[j - 1].lp < cells[j].lp; j--) {
      cell_t t = cells[j];
      cells[j] = cells[j - 1], cells[j - 1] = t;
    }
  int32_t lmax = cells[0].lp;
  if (L < 0) { /* on garde les idees les plus plausibles (90 % de la masse ... 60 %) */
    uint64_t total = 0, acc = 0;
    for (int i = 0; i < nc; i++) total += w[i] = ex2(cells[i].lp - lmax);
    int mass = 900 - 30 * -L, kept = 0;
    for (int i = 0; i < nc; i++) {
      acc += w[i], kept++;
      if (acc * 1000 >= (uint64_t)mass * total && kept >= 3) break;
    }
    nc = kept;
  }
  int e = exponent_pm(L);
  uint32_t total = 0;
  for (int i = 0; i < nc; i++) total += w[i] = ex2((int32_t)(((int64_t)(cells[i].lp - lmax) * e * 1049) >> 20)); /* x e / 1000 */
  uint8_t ops[8];
  uint32_t p_derail = derail_plan(L, g, ops);
  int tnum = TARGET, tden = 1;
  if (has_prev) tnum = chord_sum(prev) + TARGET * prev->n, tden = 2 * prev->n; /* moitie accord precedent, moitie centre */
  uint32_t x = (uint32_t)(((uint64_t)(rnd(rng) >> 8) * total) >> 24);
  int k = 0;
  for (; k < nc - 1; k++) {
    if (x < w[k]) break;
    x -= w[k];
  }
  int root = cells[k].root, fam = cells[k].fam, q = cells[k].q, forced = -1;
  if (ops[0] != OP_END && chance(rng, p_derail)) {
    op_res_t o;
    if (try_ops(ops, root, fam, g, rng, -1, &o)) root = o.root, fam = o.fam, forced = o.q, q = -1;
  }
  int suffix = forced >= 0 ? forced : dress(root, fam, g, rng, L, q);
  voice(root, suffix, g, tnum, tden, has_prev ? prev : 0, iabs(L) < COLOR_FROM ? V_GENTLE : -1, 0, out);
}

/* ======================================================================== TRANSFORMER */
static int toggle_size(int q, int fam, int root, const gpt_t *g, gpt_rng_t *r) {
  unsigned m = 0;
  for (int i = 0; i < QUALITIES[q].n; i++) m |= 1u << (QUALITIES[q].ivs[i] % 12);
  int n = 0;
  for (; m; m &= m - 1u) n++;
  if (n <= 3) return style_tetrad(functional(root, fam, g), g, r);
  return qi(TRIAD[fam]);
}

static void transform_one(const chord_t *notes, const gpt_t *g, gpt_rng_t *r, const chord_t *prev, const chord_t *nxt, chord_t *out) {
  int L = g->level, a = iabs(L), root, q;
  if (!notes->n || L == 0) {
    *out = *notes;
    return;
  }
  if (!ch_recognize(notes, &root, &q)) cgm_identify(notes, &root, &q), q = qi(CGM_SUF[q]);
  int fam = family_of(q), nxt_root = -1, rq;
  if (nxt && nxt->n) ch_recognize(nxt, &nxt_root, &rq);
  int is_tonic = root == g->tonic % 12 && (fam == F_MAJ || fam == F_MIN);
  int tnum = chord_sum(notes), tden = notes->n;
  int new_root = root, new_fam = fam, forced = -1;
  op_res_t o;
  if (L == -1) { /* meme accord : triade / tetrade, renversement doux */
    int s = chance(r, 10066330u) ? toggle_size(q, fam, root, g, r) : tetrad(q); /* 60 % */
    voice(root, s, g, tnum, tden, prev && prev->n ? prev : notes, V_GENTLE, r, out);
    return;
  }
  if (L < 0) {
    uint32_t p_sub;
    const uint8_t *ops;
    static const uint8_t OPS2[3] = {OP_RELATIVE, OP_SECDOM, OP_END};
    if (a == 2) {
      p_sub = 5033165u, ops = OPS2; /* 0,3 */
    } else {
      int pm = 350 + 70 * (a - COLOR_FROM);
      p_sub = pm_q24(pm > 850 ? 850 : pm);
      ops = STYLES[g->style].subs;
    }
    if (!is_tonic && chance(r, p_sub) && try_ops(ops, root, fam, g, r, nxt_root, &o)) new_root = o.root, new_fam = o.fam, forced = o.q;
  } else {
    uint32_t p_op;
    uint8_t ops[8];
    if (L == 1) {
      p_op = 10066330u, ops[0] = OP_DIATONIC_THIRD, ops[1] = OP_END; /* 0,6 */
    } else if (L == 2) {
      p_op = 11744051u, ops[0] = OP_DIATONIC_THIRD, ops[1] = OP_RELATIVE, ops[2] = OP_BORROW, ops[3] = OP_END; /* 0,7 */
    } else {
      p_op = derail_plan(L, g, ops) + 2516582u; /* + 0,15 */
      if (p_op > 15938355u) p_op = 15938355u;   /* 0,95 au plus */
    }
    if ((!is_tonic || L > 6 || L <= 2) && chance(r, p_op) && try_ops(ops, root, fam, g, r, nxt_root, &o))
      new_root = o.root, new_fam = o.fam, forced = o.q;
  }
  int same = new_root == root && new_fam == fam;
  int suffix = forced >= 0 ? forced : dress(new_root, new_fam, g, r, L, same ? q : -1);
  voice(new_root, suffix, g, tnum, tden, prev, a < COLOR_FROM ? V_GENTLE : -1, a < COLOR_FROM ? r : 0, out);
}

int gpt_transform(const slot_t *in, int n, const gpt_t *g, int variant, const chord_t *prev, const chord_t *nxt, slot_t *out) {
  const chord_t *p = prev && prev->n ? prev : 0;
  static chord_t last;
  for (int k = 0; k < n; k++) out[k] = in[k];
  if (variant == 0 || g->level == 0) return n;
  for (int k = 0; k < n; k++) {
    if (!in[k].chord.n) continue;
    const chord_t *following = 0;
    for (int d = k + 1; d < n && !following; d++)
      if (in[d].chord.n) following = &in[d].chord;
    if (!following && nxt && nxt->n) following = nxt;
    chord_t res = in[k].chord, a = in[k].chord;
    ch_sort(&a);
    for (int attempt = 0; attempt < 8; attempt++) { /* une variante doit changer quelque chose */
      gpt_rng_t r = (uint32_t)(7919 * variant + 104729 * k + 31 * g->style + 7 * (g->level + 20) + attempt) * 2654435761u + 1u;
      transform_one(&in[k].chord, g, &r, p, following, &res);
      chord_t b = res;
      ch_sort(&b);
      if (!ch_equal(&a, &b)) break;
    }
    ch_sort(&res);
    out[k].chord = res;
    last = res, p = &last;
  }
  return n;
}

/* ======================================================================== dans la grille (generate.py) */
static int same_pcs(const chord_t *a, const chord_t *b) {
  unsigned ma = 0, mb = 0;
  for (int i = 0; i < a->n; i++) ma |= 1u << (a->notes[i] % 12);
  for (int i = 0; i < b->n; i++) mb |= 1u << (b->notes[i] % 12);
  return ma == mb;
}

int gpt_propose(song_t *s, int lo, int hi, const gpt_t *g, gpt_rng_t *rng) {
  int n = 0;
  for (int i = lo < 0 ? 0 : lo; i <= hi && i < s->nslots; i++) {
    const chord_t *prev = 0, *cur = s->slots[i].chord.n ? &s->slots[i].chord : 0;
    for (int j = i - 1; j >= 0 && !prev; j--)
      if (s->slots[j].chord.n) prev = &s->slots[j].chord;
    if (!prev) prev = cur;
    chord_t c;
    for (int t = 0; t < 12; t++) { /* on evite de reproposer l'accord de la case */
      gpt_next_chord(prev, g, rng, &c);
      if (!cur || !same_pcs(&c, cur)) break;
    }
    ch_sort(&c);
    slot_set(&s->slots[i], &c, s->slots[i].beats);
    n++;
  }
  return n;
}

int gpt_fill_empties(song_t *s, const gpt_t *g, gpt_rng_t *rng) {
  int n = 0;
  chord_t prev = {0, {0}};
  for (int i = 0; i < s->nslots; i++) {
    if (s->slots[i].chord.n) {
      prev = s->slots[i].chord;
      continue;
    }
    chord_t c;
    gpt_next_chord(prev.n ? &prev : 0, g, rng, &c);
    ch_sort(&c);
    slot_set(&s->slots[i], &c, s->slots[i].beats);
    prev = c, n++;
  }
  return n;
}
