/* Compodin FM1 - rendu en direct (render.py), voicings de ChordGPT mini (cgm/chords.py), voix max (voices.py).
 * Toutes les notes de "etrangete" sont calculees en entiers (meme resultat que les fractions du Python). */
#include "cp_render.h"
#include "fm1.h" /* POOL */

#define LOW_LIMIT 24
#define HIGH_LIMIT 108
#define CENTER_NOTE 60
#define MAX_VOICINGS 120
#define VMAX 12 /* notes au plus dans un voicing */

/* ======================================================================== ChordGPT mini : qualites */
enum { Q_MAJ, Q_MIN, Q_7, Q_MAJ7, Q_MIN7, Q_6, Q_MIN6, Q_9, Q_SUS4, Q_SUS2, Q_7SUS4, Q_M7B5, Q_DIM, Q_DIM7, Q_AUG, NB_CQ };
static const struct {
  uint8_t n, ivs[5];
  uint8_t nt, tens[4]; /* notes de couleur, par ordre de preference */
} CQ[NB_CQ] = {
    {3, {0, 4, 7}, 3, {2, 9, 6}},          {3, {0, 3, 7}, 3, {2, 5, 10}},        {4, {0, 4, 7, 10}, 3, {2, 9, 6}},
    {4, {0, 4, 7, 11}, 3, {2, 6, 9}},      {4, {0, 3, 7, 10}, 3, {2, 5, 9}},     {4, {0, 4, 7, 9}, 3, {2, 6, 11}},
    {4, {0, 3, 7, 9}, 3, {2, 5, 11}},      {5, {0, 4, 7, 10, 14}, 3, {9, 6, 5}}, {3, {0, 5, 7}, 3, {2, 9, 10}},
    {3, {0, 2, 7}, 3, {5, 9, 11}},         {4, {0, 5, 7, 10}, 3, {2, 9, 3}},     {4, {0, 3, 6, 10}, 3, {5, 8, 2}},
    {3, {0, 3, 6}, 4, {2, 5, 8, 11}},      {4, {0, 3, 6, 9}, 4, {2, 5, 8, 11}},  {3, {0, 4, 8}, 3, {2, 6, 11}},
};
static const uint8_t DOUBLING_PRIORITY[12] = {0, 7, 4, 3, 10, 11, 9, 5, 2, 6, 8, 1};
static const uint8_t DENSITY[13][2] = {{1, 0}, {1, 0}, {1, 1}, {2, 0}, {2, 1}, {2, 2}, {3, 1},
                                       {3, 2}, {3, 3}, {4, 1}, {4, 2}, {4, 3}, {4, 4}}; /* (octaves, notes ajoutees) */
static const uint8_t ROUGHNESS[12] = {0, 100, 60, 20, 15, 10, 90, 5, 15, 20, 45, 80};    /* en centiemes */

static int m12(int x) { return ((x % 12) + 12) % 12; }
static int iabs(int x) { return x < 0 ? -x : x; }
static int popc(unsigned m) {
  int n = 0;
  for (; m; m &= m - 1u) n++;
  return n;
}
static unsigned cq_mask(int root, int q) {
  unsigned m = 0;
  for (int i = 0; i < CQ[q].n; i++) m |= 1u << m12(root + CQ[q].ivs[i]);
  return m;
}
static void sortv(uint8_t *v, int n) {
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && v[j - 1] > v[j]; j--) {
      uint8_t t = v[j];
      v[j] = v[j - 1], v[j - 1] = t;
    }
}

/* identify_chord : l'accord de ChordGPT mini qui correspond le mieux (la basse departage) */
void cgm_identify(const chord_t *c, int *root, int *q) {
  unsigned pcs = 0;
  int bass = 127, bi = -1, bu = 1, bb = 0;
  for (int i = 0; i < c->n; i++) pcs |= 1u << (c->notes[i] % 12), bass = c->notes[i] < bass ? c->notes[i] : bass;
  bass %= 12;
  for (int r = 0; r < 12; r++)
    for (int k = 0; k < NB_CQ; k++) {
      unsigned t = cq_mask(r, k);
      int in = popc(t & pcs), un = popc(t | pcs), b = r == bass;
      if (bi < 0 || (int32_t)(100 * in + b * un) * bu > (int32_t)(100 * bi + bb * bu) * un) bi = in, bu = un, bb = b, *root = r, *q = k;
    }
}

/* ======================================================================== voicings */
static int nearest(int pc, int target) {
  int base = target - m12(target - pc);
  return target - base <= 6 ? base : base + 12;
}
static int next_above(int pc, int floor) {
  int n = floor + 1;
  return n + m12(pc - n);
}

/* place les classes de notes `order` (la premiere a la basse) sur `octaves` octaves */
static void spread(const uint8_t *order, int n, int octaves, int *out) {
  if (octaves <= 1) {
    out[0] = nearest(order[0], CENTER_NOTE - 5);
    for (int k = 1; k < n; k++) out[k] = next_above(order[k], out[k - 1]);
    return;
  }
  int span = 12 * octaves - 3, bottom = nearest(order[0], CENTER_NOTE - span / 2);
  out[0] = bottom;
  for (int k = 1; k < n; k++) {
    int T = bottom * (n - 1) + k * span; /* cible x (n - 1) */
    int cand = next_above(order[k], out[k - 1]);
    while (iabs((cand + 12) * (n - 1) - T) < iabs(cand * (n - 1) - T)) cand += 12;
    out[k] = cand;
  }
}

/* notes ajoutees au-dessus de `top` : doublures ou couleurs ; renvoie leur nombre */
static int extras(int root, int q, int top, int count, int couleurs, unsigned scale, int *out) {
  if (count <= 0) return 0;
  uint8_t doubl[6];
  int nd = 0;
  unsigned seen = 0;
  for (int p = 0; p < 12; p++) /* classes de l'accord, dans l'ordre DOUBLING_PRIORITY */
    for (int i = 0; i < CQ[q].n; i++)
      if (CQ[q].ivs[i] % 12 == DOUBLING_PRIORITY[p] && !(seen >> DOUBLING_PRIORITY[p] & 1u)) {
        seen |= 1u << DOUBLING_PRIORITY[p];
        doubl[nd++] = DOUBLING_PRIORITY[p];
      }
  uint8_t pcs[32];
  int np = 0;
  if (couleurs)
    for (int i = 0; i < CQ[q].nt; i++) {
      int pc = m12(root + CQ[q].tens[i]), dup = 0;
      for (int j = 0; j < np; j++) dup |= pcs[j] == pc;
      if ((!scale || (scale >> pc & 1u)) && !dup) pcs[np++] = (uint8_t)pc;
    }
  do
    for (int i = 0; i < nd && np < 32; i++) pcs[np++] = (uint8_t)m12(root + doubl[i]);
  while (np < count);
  /* on empile le plus serre possible, au moins un ton entre deux notes voisines */
  uint8_t rem[32];
  int nr = count, last = top;
  for (int i = 0; i < nr; i++) rem[i] = pcs[i];
  for (int o = 0; o < count; o++) {
    int best = -1, bn = 0;
    for (int i = 0; i < nr; i++) {
      int note = next_above(rem[i], last);
      if (note - last < 2) note += 12;
      if (best < 0 || note < bn) best = i, bn = note;
    }
    out[o] = bn;
    last = bn;
    for (int i = best; i < nr - 1; i++) rem[i] = rem[i + 1];
    nr--;
  }
  return count;
}

static int next_perm(uint8_t *a, int n) { /* permutation suivante (ordre lexicographique, comme itertools) */
  int i = n - 2;
  while (i >= 0 && a[i] >= a[i + 1]) i--;
  if (i < 0) return 0;
  int j = n - 1;
  while (a[j] <= a[i]) j--;
  uint8_t t = a[i];
  a[i] = a[j], a[j] = t;
  for (int l = i + 1, r = n - 1; l < r; l++, r--) t = a[l], a[l] = a[r], a[r] = t;
  return 1;
}

typedef struct {
  uint8_t n;
  uint8_t v[VMAX];
} voicing_t;

static voicing_t vbuf[MAX_VOICINGS] POOL; /* POOL : RAM supplementaire de la puce */

static int add_unique(voicing_t *list, int count, const int *notes, int n) {
  voicing_t x;
  x.n = (uint8_t)n;
  for (int i = 0; i < n; i++) x.v[i] = (uint8_t)notes[i];
  for (int k = 0; k < count; k++) {
    if (list[k].n != n) continue;
    int same = 1;
    for (int i = 0; i < n && same; i++) same = list[k].v[i] == x.v[i];
    if (same) return count;
  }
  if (count < MAX_VOICINGS) list[count++] = x;
  return count;
}

/* generate_voicings : tous les voicings d'un accord a une densite */
static int generate_voicings(int root, int q, int density, int couleurs, unsigned scale, voicing_t *list) {
  int octaves = DENSITY[density][0], extra = DENSITY[density][1], np = 0, count = 0;
  uint8_t pcs[6], idx[6];
  for (int i = 0; i < CQ[q].n; i++) {
    int pc = m12(root + CQ[q].ivs[i]), dup = 0;
    for (int j = 0; j < np; j++) dup |= pcs[j] == pc;
    if (!dup) pcs[np++] = (uint8_t)pc;
  }
  for (int i = 0; i < np; i++) idx[i] = (uint8_t)i;
  int nrot = 0;
  for (;;) {
    uint8_t order[6];
    if (octaves <= 1) {
      if (nrot >= np) break;
      for (int i = 0; i < np; i++) order[i] = pcs[(nrot + i) % np];
      nrot++;
    } else {
      for (int i = 0; i < np; i++) order[i] = pcs[idx[i]];
    }
    int notes[VMAX], n = np, top = 0;
    spread(order, np, octaves, notes);
    for (int i = 0; i < n; i++) top = notes[i] > top ? notes[i] : top;
    n += extras(root, q, top, extra, couleurs, scale, notes + n);
    uint8_t s[VMAX];
    for (int i = 0; i < n; i++) s[i] = (uint8_t)notes[i];
    sortv(s, n);
    for (int i = 0; i < n; i++) notes[i] = s[i];
    while (notes[n - 1] > HIGH_LIMIT)
      for (int i = 0; i < n; i++) notes[i] -= 12;
    while (notes[0] < LOW_LIMIT)
      for (int i = 0; i < n; i++) notes[i] += 12;
    count = add_unique(list, count, notes, n);
    if (octaves > 1 && !next_perm(idx, np)) break;
  }
  return count;
}

/* generic_voicings : accord enrichi (9e, 11e, 13e...) que ChordGPT mini ne connait pas */
static int generic_voicings(const chord_t *c, int density, voicing_t *list) {
  int root, q, octaves = DENSITY[density][0], extra = DENSITY[density][1], count = 0;
  ch_recognize(c, &root, &q);
  uint8_t others[12];
  int no = 0;
  for (int d = 1; d < 12; d++) /* classes de l'accord sans la fondamentale, rangees par intervalle */
    for (int i = 0; i < c->n; i++)
      if (m12(c->notes[i] - root) == d) {
        others[no++] = (uint8_t)m12(root + d);
        break;
      }
  for (int k = 0; k < (no > 1 ? no : 1); k++) {
    uint8_t order[12];
    int n = 0, notes[VMAX + 4];
    order[n++] = (uint8_t)root;
    for (int i = k; i < no; i++) order[n++] = others[i];
    for (int i = 0; i < k; i++) order[n++] = others[i];
    spread(order, n, octaves, notes);
    int top = 0;
    for (int i = 0; i < n; i++) top = notes[i] > top ? notes[i] : top;
    for (int j = 0; j < extra && n < VMAX; j++) {
      int pc = j % 2 ? m12(root + 7) : root, nxt = top + 1 + m12(pc - top - 1);
      notes[n++] = nxt, top = nxt;
    }
    uint8_t s[VMAX];
    for (int i = 0; i < n; i++) s[i] = (uint8_t)notes[i];
    sortv(s, n);
    if (count < MAX_VOICINGS) {
      list[count].n = (uint8_t)n;
      for (int i = 0; i < n; i++) list[count].v[i] = s[i];
      count++;
    }
  }
  return count;
}

/* place : decale d'octaves pour que la hauteur moyenne soit au plus pres de celle de l'accord ecrit
 * (somme W de m notes), sans sortir de LOW_LIMIT / HIGH_LIMIT si possible */
static void place(voicing_t *v, int W, int m) {
  int n = v->n, S = 0, best_k = 0, bo = -1, bd = 0;
  for (int i = 0; i < n; i++) S += v->v[i];
  for (int k = -4; k < 4; k++) {
    int lo = v->v[0] + 12 * k, hi = v->v[n - 1] + 12 * k;
    int over = (lo < LOW_LIMIT ? LOW_LIMIT - lo : 0) + (hi > HIGH_LIMIT ? hi - HIGH_LIMIT : 0);
    int d = iabs((S + 12 * k * n) * m - W * n);
    if (bo < 0 || over < bo || (over == bo && d < bd)) bo = over, bd = d, best_k = k;
  }
  for (int i = 0; i < n; i++) v->v[i] = (uint8_t)(v->v[i] + 12 * best_k);
}

/* ======================================================================== etrangete d'un voicing
 * score = 6 x rugosite moyenne + 1,5 x notes serrees dans le grave + deplacement depuis l'accord
 * precedent / nombre de notes + 0,25 x ecart au registre ecrit + 3 si la fondamentale n'est pas
 * a la basse. Calcule multiplie par K = 400 x paires x n x m (meme K pour tous les candidats). */
static int64_t score(const voicing_t *v, const chord_t *prev, int W, int m, int root) {
  int n = v->n, P = n * (n - 1) / 2, T = 0, mud = 0, S = 0;
  if (P < 1) P = 1;
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++) T += ROUGHNESS[iabs(v->v[i] - v->v[j]) % 12];
  for (int i = 0; i + 1 < n; i++) /* v est range du grave a l'aigu */
    mud += v->v[i] < 52 && v->v[i + 1] - v->v[i] <= 4;
  for (int i = 0; i < n; i++) S += v->v[i];
  int64_t sc = (int64_t)6 * T * n * m * 4 + (int64_t)600 * mud * P * n * m;
  if (prev && prev->n) {
    chord_t a = *prev;
    ch_sort(&a);
    int mm = a.n < n ? a.n : n, vl = 0;
    for (int i = 0; i < mm; i++) vl += iabs(a.notes[i] - v->v[i]);
    vl += 6 * iabs(a.n - n);
    sc += (int64_t)vl * 400 * P * m;
  }
  sc += (int64_t)iabs(S * m - W * n) * 100 * P;
  if (v->v[0] % 12 != root) sc += (int64_t)1200 * P * n * m;
  return sc;
}

void render_voice_one(const chord_t *notes, int density, int couleurs, const chord_t *prev, unsigned scale, chord_t *out) {
  if (density <= 0) {
    *out = *notes;
    return;
  }
  if (density > 12) density = 12;
  int root, q, W = 0, m = notes->n, count;
  cgm_identify(notes, &root, &q);
  for (int i = 0; i < m; i++) W += notes->notes[i];
  unsigned pcs = 0;
  for (int i = 0; i < m; i++) pcs |= 1u << (notes->notes[i] % 12);
  if ((pcs & ~cq_mask(root, q)) == 0)
    count = generate_voicings(root, q, density, couleurs, scale, vbuf);
  else
    count = generic_voicings(notes, density, vbuf);
  int best = -1;
  int64_t bs = 0;
  for (int k = 0; k < count; k++) {
    place(&vbuf[k], W, m);
    int64_t s = score(&vbuf[k], prev, W, m, root);
    if (best < 0 || s < bs) best = k, bs = s;
  }
  out->n = vbuf[best].n > CH_MAX ? CH_MAX : vbuf[best].n;
  for (int i = 0; i < out->n; i++) out->notes[i] = vbuf[best].v[i];
}

/* ======================================================================== la grille */
static int base_step(const slot_t *x) { return x->var < 0 ? x->dens : 0; }

static unsigned key_scale(const song_t *s) {
  static const uint8_t MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, MIN[7] = {0, 2, 3, 5, 7, 8, 10};
  unsigned m = 0;
  for (int i = 0; i < 7; i++) m |= 1u << ((s->key_tonic + (s->key_minor ? MIN : MAJ)[i]) % 12);
  return m;
}

static void voice_step(const chord_t *notes, int step, const chord_t *prev, unsigned scale, chord_t *out) {
  render_voice_one(notes, (step + 1) / 2, step % 2 == 0, prev, scale, out);
}

static uint32_t fnv(uint32_t h, const void *p, int n) {
  const uint8_t *b = (const uint8_t *)p;
  for (int i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
  return h;
}

static uint32_t rnd(uint32_t *s) {
  uint32_t x = *s ? *s : 0x9E3779B9u;
  x ^= x << 13, x ^= x >> 17, x ^= x << 5;
  return *s = x;
}

void render_song(song_t *s) {
  unsigned scale = key_scale(s);
  const chord_t *prev = 0;
  s->render_active = 0;
  for (int i = 0; i < s->nslots; i++) s->render_active |= s->slots[i].chord.n && !slot_plain(&s->slots[i]);
  for (int i = 0; i < s->nslots; i++) {
    slot_t *x = &s->slots[i];
    rendered_t *r = &s->rendered[i];
    if (!x->chord.n) {
      r->voiced.n = 0, r->alt_n = 0, r->sig = 0;
      continue;
    }
    uint32_t h = 2166136261u;
    h = fnv(h, &x->chord, sizeof x->chord);
    h = fnv(h, &x->dens, 1), h = fnv(h, &x->var, 1), h = fnv(h, &scale, sizeof scale), h = fnv(h, &i, sizeof i);
    if (prev) h = fnv(h, prev, sizeof *prev);
    if (!h) h = 1;
    if (h != r->sig) {
      int step = slot_plain(x) ? 0 : base_step(x);
      voice_step(&x->chord, step, prev, scale, &r->voiced);
      r->alt_n = 0;
      if (x->var > 0) { /* Variation au hasard : quelques densites tirees d'avance */
        uint32_t g = (uint32_t)i * 2654435761u + 17u;
        for (int k = 0; k < ALT_COUNT; k++) voice_step(&x->chord, 1 + (int)(rnd(&g) % DENS_STEPS), prev, scale, &r->alt[r->alt_n++]);
      }
      r->sig = h;
    }
    prev = &r->voiced;
  }
}

const chord_t *render_voicing(const song_t *s, int idx, uint32_t hit) {
  const slot_t *x = &s->slots[idx];
  const rendered_t *r = &s->rendered[idx];
  if (!s->render_active || !x->chord.n) return &x->chord;
  if (slot_plain(x)) return &r->voiced;
  uint32_t g = hit * 7919u + (uint32_t)idx * 31u + 5u;
  rnd(&g);
  int k = 0, v = x->var;
  if (v < 0) {
    k = (int)(rnd(&g) % VAR_MAX) < -v ? x->dens : 0;
  } else if (v > 0 && (int)(rnd(&g) % VAR_MAX) < v) {
    if (r->alt_n) return &r->alt[rnd(&g) % r->alt_n];
  }
  if (k == base_step(x)) return &r->voiced;
  return &x->chord; /* k = 0 : l'accord ecrit */
}

int render_set_density(song_t *s, int lo, int hi, int step) {
  int n = 0;
  step = step < 0 ? 0 : step > DENS_STEPS ? DENS_STEPS : step;
  for (int i = lo; i <= hi && i < s->nslots; i++)
    if (i >= 0 && s->slots[i].chord.n) s->slots[i].dens = (uint8_t)step, n++;
  return n;
}

int render_set_variation(song_t *s, int lo, int hi, int v) {
  int n = 0;
  v = v < -VAR_MAX ? -VAR_MAX : v > VAR_MAX ? VAR_MAX : v;
  for (int i = lo; i <= hi && i < s->nslots; i++)
    if (i >= 0 && s->slots[i].chord.n) s->slots[i].var = (int8_t)v, n++;
  return n;
}

void render_step_label(int k, char *out, int size) {
  char b[8];
  if (k <= 0) {
    cp_strcpy(out, "ecrite", size);
    return;
  }
  cp_itoa((k + 1) / 2, b);
  cp_strcpy(out, b, size);
  cp_strcat(out, k % 2 ? " doubl." : " coul.", size);
}

void render_variation_label(int v, char *out, int size) {
  char b[8];
  if (v == 0) {
    cp_strcpy(out, "ecrite", size);
    return;
  }
  cp_strcpy(out, v < 0 ? "dens. " : "hasard ", size);
  cp_itoa((v < 0 ? -v : v) * 10, b);
  cp_strcat(out, b, size);
  cp_strcat(out, "%", size);
}

/* ======================================================================== voix max */
void voices_limit(chord_t *c, int n) {
  static const uint8_t PRIO[12] = {0, 4, 3, 1, 1, 3, 4, 5, 4, 3, 2, 2}; /* selon l'intervalle depuis la fondamentale */
  ch_sort(c);
  if (n <= 0 || c->n <= n) return;
  int root, q;
  if (!ch_recognize(c, &root, &q)) root = c->notes[0] % 12;
  uint8_t prio[CH_MAX], keep[CH_MAX] = {0};
  unsigned seen = 0;
  for (int k = 0; k < c->n; k++) {
    int pc = c->notes[k] % 12;
    prio[k] = (seen >> pc & 1u) ? 10 : PRIO[m12(pc - root)];
    seen |= 1u << pc;
  }
  for (int t = 0; t < n; t++) { /* les n meilleures (priorite, puis du grave a l'aigu) */
    int best = -1;
    for (int k = 0; k < c->n; k++)
      if (!keep[k] && (best < 0 || prio[k] < prio[best])) best = k;
    if (best < 0) break;
    keep[best] = 1;
  }
  int m = 0;
  for (int k = 0; k < c->n; k++)
    if (keep[k]) c->notes[m++] = c->notes[k];
  c->n = (uint8_t)m;
}
