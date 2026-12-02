/* Compodin FM1 - accords (traduction de chords.py et degrees.py). Entiers seulement. */
#include "cp_chords.h"

const char *const NOTE_NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

/* meme ordre que QUALITIES dans chords.py : l'ordre decide en cas d'egalite */
const quality_t QUALITIES[] = {
    {"", 3, {0, 4, 7}},
    {"m", 3, {0, 3, 7}},
    {"7", 4, {0, 4, 7, 10}},
    {"maj7", 4, {0, 4, 7, 11}},
    {"m7", 4, {0, 3, 7, 10}},
    {"dim", 3, {0, 3, 6}},
    {"aug", 3, {0, 4, 8}},
    {"sus2", 3, {0, 2, 7}},
    {"sus4", 3, {0, 5, 7}},
    {"6", 4, {0, 4, 7, 9}},
    {"m6", 4, {0, 3, 7, 9}},
    {"add9", 4, {0, 4, 7, 14}},
    {"m7b5", 4, {0, 3, 6, 10}},
    {"dim7", 4, {0, 3, 6, 9}},
    {"9", 5, {0, 4, 7, 10, 14}},
    {"m9", 5, {0, 3, 7, 10, 14}},
    {"7sus4", 4, {0, 5, 7, 10}},
    {"5", 2, {0, 7}},
    {"maj9", 5, {0, 4, 7, 11, 14}},
    {"69", 5, {0, 4, 7, 9, 14}},
    {"m69", 5, {0, 3, 7, 9, 14}},
    {"m11", 6, {0, 3, 7, 10, 14, 17}},
    {"13", 5, {0, 4, 10, 14, 21}},
    {"7b9", 5, {0, 4, 7, 10, 13}},
    {"7#9", 5, {0, 4, 7, 10, 15}},
    {"7#11", 5, {0, 4, 7, 10, 18}},
    {"7alt", 5, {0, 4, 10, 15, 20}},
    {"madd9", 4, {0, 3, 7, 14}},
    {"9sus4", 5, {0, 5, 7, 10, 14}},
    {"maj7#11", 5, {0, 4, 7, 11, 18}},
};
const int NB_QUALITIES = (int)(sizeof QUALITIES / sizeof QUALITIES[0]);

/* ---- petites aides */
int cp_mod12(int x) {
  x %= 12;
  return x < 0 ? x + 12 : x;
}
int cp_strlen(const char *s) {
  int n = 0;
  while (s[n]) n++;
  return n;
}
int cp_streq(const char *a, const char *b) {
  while (*a && *a == *b) a++, b++;
  return *a == *b;
}
void cp_strcpy(char *dst, const char *src, int size) {
  int i = 0;
  while (src[i] && i < size - 1) dst[i] = src[i], i++;
  dst[i] = 0;
}
void cp_strcat(char *dst, const char *src, int size) {
  int n = cp_strlen(dst);
  cp_strcpy(dst + n, src, size - n);
}
void cp_itoa(int v, char *out) {
  char tmp[12];
  int n = 0, neg = v < 0;
  unsigned u = neg ? (unsigned)(-v) : (unsigned)v;
  do tmp[n++] = (char)('0' + u % 10u), u /= 10u;
  while (u);
  if (neg) *out++ = '-';
  while (n) *out++ = tmp[--n];
  *out = 0;
}
static int popcount12(unsigned m) {
  int n = 0;
  for (; m; m &= m - 1u) n++;
  return n;
}

void ch_sort(chord_t *c) {
  for (int i = 1; i < c->n; i++)
    for (int j = i; j > 0 && c->notes[j - 1] > c->notes[j]; j--) {
      uint8_t t = c->notes[j];
      c->notes[j] = c->notes[j - 1];
      c->notes[j - 1] = t;
    }
}
int ch_equal(const chord_t *a, const chord_t *b) {
  if (a->n != b->n) return 0;
  for (int i = 0; i < a->n; i++)
    if (a->notes[i] != b->notes[i]) return 0;
  return 1;
}
int ch_min(const chord_t *c) {
  int m = 127;
  for (int i = 0; i < c->n; i++)
    if (c->notes[i] < m) m = c->notes[i];
  return m;
}
static unsigned pc_mask(const chord_t *c) {
  unsigned m = 0;
  for (int i = 0; i < c->n; i++) m |= 1u << (c->notes[i] % 12);
  return m;
}
static unsigned quality_mask(int q, int root) {
  unsigned m = 0;
  for (int i = 0; i < QUALITIES[q].n; i++) m |= 1u << cp_mod12(root + QUALITIES[q].ivs[i]);
  return m;
}
int ch_is_minor(int q) {
  static const char *const MIN[] = {"m", "m7", "m6", "m9", "m11", "m69", "madd9", "m7b5", "dim", "dim7"};
  for (unsigned i = 0; i < sizeof MIN / sizeof MIN[0]; i++)
    if (cp_streq(QUALITIES[q].suffix, MIN[i])) return 1;
  return 0;
}

/* ---- reconnaissance */
int ch_recognize_exact(const chord_t *c, int *root, int *quality) {
  if (!c->n) return 0;
  chord_t s = *c;
  ch_sort(&s);
  unsigned pcs = pc_mask(&s), tried = 0;
  for (int k = 0; k < s.n; k++) { /* la plus grave d'abord comme fondamentale */
    int r = s.notes[k] % 12;
    if (tried >> r & 1u) continue;
    tried |= 1u << r;
    for (int q = 0; q < NB_QUALITIES; q++)
      if (quality_mask(q, r) == pcs) {
        *root = r, *quality = q;
        return 1;
      }
  }
  return 0;
}

/* accord connu le plus ressemblant (indice de Jaccard, la basse departage de 0,01).
 * Score = inter / union + bonus / 100, compare en produits croises (pas de virgule). */
static void closest_chord(const chord_t *c, int *root, int *quality) {
  unsigned pcs = pc_mask(c);
  int bass = ch_min(c) % 12, bi = -1, bu = 1, bb = 0;
  for (int r = 0; r < 12; r++)
    for (int q = 0; q < NB_QUALITIES; q++) {
      unsigned t = quality_mask(q, r);
      int in = popcount12(t & pcs), un = popcount12(t | pcs), b = r == bass;
      /* nouveau > meilleur :  (100 in + b un) / (100 un)  >  (100 bi + bb bu) / (100 bu) */
      if (bi < 0 || (int32_t)(100 * in + b * un) * bu > (int32_t)(100 * bi + bb * bu) * un) {
        bi = in, bu = un, bb = b;
        *root = r, *quality = q;
      }
    }
}

int ch_recognize(const chord_t *c, int *root, int *quality) {
  if (!c->n) return 0;
  if (ch_recognize_exact(c, root, quality)) return 1;
  closest_chord(c, root, quality);
  return 1;
}

void ch_name(const chord_t *c, char *out, int size) {
  int r, q;
  out[0] = 0;
  if (!ch_recognize(c, &r, &q)) return;
  cp_strcpy(out, NOTE_NAMES[r], size);
  cp_strcat(out, QUALITIES[q].suffix, size);
  int bass = ch_min(c) % 12;
  if (bass != r) {
    cp_strcat(out, "/", size);
    cp_strcat(out, NOTE_NAMES[bass], size);
  }
}

void ch_notes_text(const chord_t *c, char *out, int size) {
  chord_t s = *c;
  char oct[12];
  ch_sort(&s);
  out[0] = 0;
  for (int i = 0; i < s.n; i++) {
    if (i) cp_strcat(out, " ", size);
    cp_strcat(out, NOTE_NAMES[s.notes[i] % 12], size);
    cp_itoa(s.notes[i] / 12 - 1, oct);
    cp_strcat(out, oct, size);
  }
}

/* ---- construction */
int ch_build(int root_pc, int q, int base, chord_t *out) {
  int rm = base + cp_mod12(root_pc - base);
  out->n = QUALITIES[q].n;
  for (int i = 0; i < out->n; i++) out->notes[i] = (uint8_t)(rm + QUALITIES[q].ivs[i]);
  return 1;
}
static int in_range(const chord_t *c) {
  for (int i = 0; i < c->n; i++)
    if (c->notes[i] < MIN_MIDI || c->notes[i] > MAX_MIDI) return 0;
  return 1;
}
void ch_transpose(chord_t *c, int st) {
  chord_t o = *c;
  for (int i = 0; i < o.n; i++) {
    int v = o.notes[i] + st;
    if (v < MIN_MIDI || v > MAX_MIDI) return;
    o.notes[i] = (uint8_t)v;
  }
  *c = o;
}
void ch_invert_up(chord_t *c) {
  ch_sort(c);
  if (!c->n || c->notes[0] + 12 > MAX_MIDI - 12) return;
  c->notes[0] = (uint8_t)(c->notes[0] + 12);
  ch_sort(c);
}
void ch_invert_down(chord_t *c) {
  ch_sort(c);
  if (!c->n || c->notes[c->n - 1] - 12 < MIN_MIDI) return;
  c->notes[c->n - 1] = (uint8_t)(c->notes[c->n - 1] - 12);
  ch_sort(c);
}
void ch_with_quality(chord_t *c, int q) {
  int r, oldq;
  if (!ch_recognize(c, &r, &oldq)) return;
  int low = ch_min(c), rm = low - cp_mod12(low - r);
  chord_t o;
  ch_build(r, q, rm, &o);
  if (in_range(&o)) *c = o;
}
void ch_next_quality(chord_t *c, int d) {
  int r, q;
  if (!ch_recognize(c, &r, &q)) return;
  int n = ((q + d) % NB_QUALITIES + NB_QUALITIES) % NB_QUALITIES;
  ch_with_quality(c, n);
}

/* ---- ecriture par degre (degrees.py) */
static const uint8_t MAJOR[7] = {0, 2, 4, 5, 7, 9, 11}, MINOR[7] = {0, 2, 3, 5, 7, 8, 10};
#define DG_BASE 53
const char *const COLOR_NAMES[NB_COLORS] = {"triade", "7e", "9e", "sus2", "sus4", "6te", "add9"};
static const struct {
  uint8_t n, deg[5], chrom[5];
} COLORS[NB_COLORS] = {
    {3, {0, 2, 4}, {0, 4, 7}},
    {4, {0, 2, 4, 6}, {0, 4, 7, 10}},
    {5, {0, 2, 4, 6, 8}, {0, 4, 7, 10, 14}},
    {3, {0, 1, 4}, {0, 2, 7}},
    {3, {0, 3, 4}, {0, 5, 7}},
    {4, {0, 2, 4, 5}, {0, 4, 7, 9}},
    {4, {0, 2, 4, 8}, {0, 4, 7, 14}},
};
static const char *const ROMAN[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
static const char *const CHROM_NAMES[12] = {"I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII"};

static int scale_index(const uint8_t *sc, int pc) {
  for (int i = 0; i < 7; i++)
    if (sc[i] == pc) return i;
  return -1;
}

void dg_build(int tonic, int minor, int root, int color, chord_t *out) {
  const uint8_t *sc = minor ? MINOR : MAJOR;
  root = cp_mod12(root);
  color = ((color % NB_COLORS) + NB_COLORS) % NB_COLORS;
  int rm = DG_BASE + cp_mod12(tonic + root - DG_BASE), step = scale_index(sc, root);
  out->n = COLORS[color].n;
  for (int i = 0; i < out->n; i++) {
    int iv;
    if (step >= 0) {
      int j = step + COLORS[color].deg[i];
      iv = sc[j % 7] + 12 * (j / 7) - sc[step];
    } else {
      iv = COLORS[color].chrom[i];
    }
    out->notes[i] = (uint8_t)(rm + iv);
  }
  ch_sort(out);
}

static int suffix_color(const char *s) {
  static const struct {
    const char *s;
    uint8_t c;
  } T[] = {{"7", 1},     {"maj7", 1}, {"m7", 1},    {"m7b5", 1}, {"dim7", 1}, {"7sus4", 1}, {"9", 2},
           {"m9", 2},    {"maj9", 2}, {"9sus4", 2}, {"13", 2},   {"m11", 2},  {"sus2", 3},  {"sus4", 4},
           {"6", 5},     {"m6", 5},   {"69", 5},    {"m69", 5},  {"add9", 6}, {"madd9", 6}};
  for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++)
    if (cp_streq(s, T[i].s)) return T[i].c;
  return 0;
}

void dg_analyse(int tonic, int minor, const chord_t *c, int *root, int *color) {
  int r, q;
  (void)minor;
  if (!c->n || !ch_recognize(c, &r, &q)) {
    *root = 0, *color = 0;
    return;
  }
  *root = cp_mod12(r - tonic);
  *color = suffix_color(QUALITIES[q].suffix);
}

int dg_step(int tonic, int minor, int root, int d, int chromatic) {
  const uint8_t *sc = minor ? MINOR : MAJOR;
  (void)tonic;
  if (chromatic) return cp_mod12(root + d);
  int i = scale_index(sc, root);
  if (i >= 0) return sc[((i + d) % 7 + 7) % 7];
  for (int k = 1; k < 12; k++) {
    int r = cp_mod12(root + d * k);
    if (scale_index(sc, r) >= 0) return r;
  }
  return root;
}

/* chiffrage romain. La police du FM-1 est ASCII : dim = "o", dim7 = "o7", m7b5 = "m7b5" */
void dg_label(int tonic, int minor, const chord_t *c, char *out, int size) {
  const uint8_t *sc = minor ? MINOR : MAJOR;
  int r, q;
  out[0] = 0;
  if (!c->n || !ch_recognize(c, &r, &q)) return;
  int rel = cp_mod12(r - tonic), i = scale_index(sc, rel);
  cp_strcpy(out, i >= 0 ? ROMAN[i] : CHROM_NAMES[rel], size);
  const char *suf = QUALITIES[q].suffix;
  if (ch_is_minor(q)) {
    for (char *p = out; *p; p++)
      if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
    if (cp_streq(suf, "dim"))
      cp_strcat(out, "o", size);
    else if (cp_streq(suf, "dim7"))
      cp_strcat(out, "o7", size);
    else if (cp_streq(suf, "m7b5"))
      cp_strcat(out, "m7b5", size);
    else
      cp_strcat(out, suf + 1, size);
  } else {
    cp_strcat(out, suf, size);
  }
}
