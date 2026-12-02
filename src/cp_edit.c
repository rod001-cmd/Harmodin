/* Compodin FM1 - edition (editing.py), variations (variations.py), annuler (history.py). */
#include "cp_edit.h"
#include "fm1.h" /* POOL */

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static slot_t work[MAX_SLOTS] POOL;

/* ======================================================================== edition */
int edit_clear(song_t *s, int lo, int hi) {
  int n = 0, any = 0;
  lo = clampi(lo, 0, s->nslots - 1), hi = clampi(hi, 0, s->nslots - 1);
  for (int i = lo; i <= hi; i++) any |= s->slots[i].chord.n != 0;
  if (!any) return 0;
  for (int i = lo; i <= hi; i++) slot_set(&s->slots[i], 0, s->slots[i].beats), n++;
  return n;
}

void edit_clear_all(song_t *s) {
  s->nslots = 0;
  song_fit(s);
}

int edit_write_chord(song_t *s, int lo, int hi, const chord_t *c) {
  chord_t x = *c;
  int n = 0;
  ch_sort(&x);
  for (int i = clampi(lo, 0, s->nslots - 1); i <= hi && i < s->nslots; i++) s->slots[i].chord = x, n++;
  return n;
}

static void remove_at(song_t *s, int j) {
  for (int i = j; i < s->nslots - 1; i++) s->slots[i] = s->slots[i + 1];
  s->nslots--;
}
static void insert_at(song_t *s, int j, const slot_t *x) {
  if (s->nslots >= MAX_SLOTS) return;
  for (int i = s->nslots; i > j; i--) s->slots[i] = s->slots[i - 1];
  s->slots[j] = *x;
  s->nslots++;
}

int edit_set_length(song_t *s, int lo, int hi, int delta) {
  lo = clampi(lo, 0, s->nslots - 1), hi = clampi(hi, 0, s->nslots - 1);
  int nb = hi - lo + 1, changes[MAX_SLOTS], total = 0;
  for (int k = 0; k < nb; k++) {
    int b = s->slots[lo + k].beats;
    changes[k] = clampi(b + delta, 1, 64) - b;
    total += changes[k];
  }
  if (total > 0) {
    int avail = 0;
    for (int j = hi + 1; j < s->nslots; j++) avail += s->slots[j].beats;
    if (avail <= 0) return 0; /* fin de grille : allonger la grille (HOME) */
    int k = nb - 1;
    while (total > avail) { /* pas assez de place : on allonge moins */
      if (changes[k] > 0)
        changes[k]--, total--;
      else
        k--;
    }
    int need = total, j = hi + 1;
    while (need > 0 && j < s->nslots) { /* on prend sur les cases qui suivent */
      if (s->slots[j].beats > need) {
        s->slots[j].beats = (uint8_t)(s->slots[j].beats - need);
        need = 0;
      } else {
        need -= s->slots[j].beats;
        remove_at(s, j);
      }
    }
  }
  for (int k = 0; k < nb; k++) s->slots[lo + k].beats = (uint8_t)(s->slots[lo + k].beats + changes[k]);
  if (total < 0) { /* la place liberee devient une case vide */
    if (hi + 1 < s->nslots && s->slots[hi + 1].chord.n == 0) {
      s->slots[hi + 1].beats = (uint8_t)(s->slots[hi + 1].beats - total);
    } else {
      slot_t e;
      slot_set(&e, 0, -total);
      insert_at(s, hi + 1, &e);
    }
  }
  song_fit(s);
  return 1;
}

int edit_copy(const song_t *s, int lo, int hi, slot_t *clip) {
  int n = 0;
  for (int i = clampi(lo, 0, s->nslots - 1); i <= hi && i < s->nslots; i++) clip[n++] = s->slots[i];
  return n;
}

int edit_paste(song_t *s, int at, const slot_t *clip, int n, int *first) {
  if (n <= 0) return *first = at, 0;
  at = clampi(at, 0, s->nslots);
  int start = song_start_of(s, at), end = start;
  for (int i = 0; i < n; i++) end += clip[i].beats;
  if (end > song_grid_beats(s)) {
    int bars = (end + s->beats_per_bar - 1) / s->beats_per_bar;
    s->bars = (uint8_t)(bars > MAX_BARS ? MAX_BARS : bars);
    song_fit(s);
  }
  int m = 0, pos = 0, f = -1;
  for (int i = 0; i < s->nslots; i++) {
    const slot_t *x = &s->slots[i];
    int a = pos, b = pos + x->beats;
    pos = b;
    if (b <= start) {
      if (m < MAX_SLOTS) work[m++] = *x;
      continue;
    }
    if (a < start && m < MAX_SLOTS) work[m] = *x, work[m].beats = (uint8_t)(start - a), m++;
    if (f < 0) {
      f = m;
      for (int k = 0; k < n && m < MAX_SLOTS; k++) work[m++] = clip[k];
    }
    if (a >= end) {
      if (m < MAX_SLOTS) work[m++] = *x;
    } else if (b > end && m < MAX_SLOTS) {
      work[m] = *x, work[m].beats = (uint8_t)(b - end), m++;
    }
  }
  if (f < 0) {
    f = m;
    for (int k = 0; k < n && m < MAX_SLOTS; k++) work[m++] = clip[k];
  }
  for (int i = 0; i < m; i++) s->slots[i] = work[i];
  s->nslots = (uint16_t)m;
  song_fit(s);
  *first = f;
  return n < s->nslots - f ? n : s->nslots - f;
}

void edit_replace_range(song_t *s, int lo, int count, const slot_t *repl, int n) {
  int m = 0;
  for (int i = 0; i < lo && i < s->nslots; i++) work[m++] = s->slots[i];
  for (int k = 0; k < n && m < MAX_SLOTS; k++) work[m++] = repl[k];
  for (int i = lo + count; i < s->nslots && m < MAX_SLOTS; i++) work[m++] = s->slots[i];
  for (int i = 0; i < m; i++) s->slots[i] = work[i];
  s->nslots = (uint16_t)m;
}

int edit_delete(song_t *s, int lo, int hi) {
  lo = clampi(lo, 0, s->nslots - 1), hi = clampi(hi, 0, s->nslots - 1);
  int n = hi - lo + 1;
  for (int i = hi; i >= lo; i--) remove_at(s, i);
  song_fit(s);
  return n;
}

/* case qui contient le temps `beat` */
static int slot_at_beat(const song_t *s, int beat) {
  int pos = 0;
  for (int i = 0; i < s->nslots; i++) {
    if (beat < pos + s->slots[i].beats) return i;
    pos += s->slots[i].beats;
  }
  return s->nslots - 1;
}

int edit_move(song_t *s, int *plo, int *phi, int d) {
  int lo = clampi(*plo, 0, s->nslots - 1), hi = clampi(*phi, 0, s->nslots - 1);
  int start = song_start_of(s, lo), len = song_start_of(s, hi + 1) - start;
  slot_t e;
  slot_set(&e, 0, 1);
  if (d < 0) {
    if (lo == 0) return 0;
    if (--s->slots[lo - 1].beats == 0) remove_at(s, lo - 1), lo--, hi--; /* la case d'avant raccourcit */
    if (hi + 1 < s->nslots && !s->slots[hi + 1].chord.n)
      s->slots[hi + 1].beats++; /* la place liberee derriere */
    else
      insert_at(s, hi + 1, &e);
    start--;
  } else {
    if (hi >= s->nslots - 1) return 0;
    if (--s->slots[hi + 1].beats == 0) remove_at(s, hi + 1); /* la case d'apres raccourcit */
    if (lo > 0 && !s->slots[lo - 1].chord.n)
      s->slots[lo - 1].beats++; /* la place liberee devant */
    else
      insert_at(s, lo, &e);
    start++;
  }
  song_fit(s);
  *plo = slot_at_beat(s, start);
  *phi = slot_at_beat(s, start + len - 1);
  return 1;
}

/* ======================================================================== variations */
static uint32_t rnd(uint32_t *g) {
  uint32_t x = *g ? *g : 0x9E3779B9u;
  x ^= x << 13, x ^= x >> 17, x ^= x << 5;
  return *g = x;
}

int var_nudge(const slot_t *in, int n, int k, slot_t *out) {
  int total = 0, m = 0, pos = 0;
  for (int i = 0; i < n; i++) total += in[i].beats;
  if (!n || total <= 1 || k % total == 0) {
    for (int i = 0; i < n; i++) out[i] = in[i];
    return n;
  }
  k = ((k % total) + total) % total;
  int starts[MAX_SLOTS * 2];
  for (int i = 0; i < n && m < MAX_SLOTS - 1; i++) {
    int st = (pos + k) % total, end = st + in[i].beats;
    if (end <= total) {
      out[m] = in[i], starts[m++] = st;
    } else {
      out[m] = in[i], out[m].beats = (uint8_t)(total - st), starts[m++] = st;
      out[m] = in[i], out[m].beats = (uint8_t)(end - total), starts[m++] = 0;
    }
    pos += in[i].beats;
  }
  for (int i = 1; i < m; i++) /* range par debut (tri stable) */
    for (int j = i; j > 0 && starts[j - 1] > starts[j]; j--) {
      slot_t t = out[j];
      int u = starts[j];
      out[j] = out[j - 1], starts[j] = starts[j - 1];
      out[j - 1] = t, starts[j - 1] = u;
    }
  return m;
}

int var_mix(const slot_t *in, int n, int v, slot_t *out) {
  int order[MAX_SLOTS];
  for (int i = 0; i < n; i++) order[i] = i;
  if (n >= 2 && v != 0) {
    if (v < n) {
      for (int i = 0; i < n; i++) order[i] = (i + v) % n;
    } else { /* melange au hasard (graine v), en evitant l'original */
      uint32_t g = 1000u + (uint32_t)v;
      for (int t = 0; t < 8; t++) {
        for (int i = n - 1; i > 0; i--) {
          int j = (int)(rnd(&g) % (uint32_t)(i + 1)), x = order[i];
          order[i] = order[j], order[j] = x;
        }
        int same = 1;
        for (int i = 0; i < n; i++) same &= order[i] == i;
        if (!same) break;
      }
    }
  }
  for (int i = 0; i < n; i++) { /* le rythme (durees) reste en place */
    out[i] = in[order[i]];
    out[i].beats = in[i].beats;
  }
  return n;
}

static int distance(const chord_t *a, const chord_t *b) {
  chord_t x = *a, y = *b;
  ch_sort(&x), ch_sort(&y);
  int m = x.n < y.n ? x.n : y.n, d = 0;
  for (int i = 0; i < m; i++) d += x.notes[i] > y.notes[i] ? x.notes[i] - y.notes[i] : y.notes[i] - x.notes[i];
  return d + 6 * (x.n > y.n ? x.n - y.n : y.n - x.n);
}

static int chord_cmp(const chord_t *a, const chord_t *b) { /* ordre des tuples Python */
  for (int i = 0; i < a->n && i < b->n; i++)
    if (a->notes[i] != b->notes[i]) return a->notes[i] < b->notes[i] ? -1 : 1;
  return a->n - b->n;
}

/* renversements et octaves serres, proches du registre de l'accord ; tries et sans doublon */
static int inversions(const chord_t *c, chord_t *out) {
  chord_t cur = *c;
  int n = 0, Sb = 0;
  ch_sort(&cur);
  for (int i = 0; i < cur.n; i++) Sb += cur.notes[i];
  for (int r = 0; r < c->n; r++) {
    for (int sh = -24; sh <= 24; sh += 12) {
      chord_t x = cur;
      int ok = 1, S = 0;
      for (int i = 0; i < x.n; i++) {
        int v = x.notes[i] + sh;
        ok &= v >= MIN_MIDI && v <= MAX_MIDI;
        x.notes[i] = (uint8_t)(v < 0 ? 0 : v);
        S += v;
      }
      if (!ok) continue;
      int d = S - Sb;
      if (2 * (d < 0 ? -d : d) <= 15 * x.n) { /* moyenne a 7,5 demi-tons au plus */
        int k = n;
        while (k > 0 && chord_cmp(&out[k - 1], &x) > 0) k--;
        if (k > 0 && chord_cmp(&out[k - 1], &x) == 0) continue;
        for (int j = n; j > k; j--) out[j] = out[j - 1];
        out[k] = x, n++;
      }
    }
    uint8_t lo = cur.notes[0]; /* renversement suivant */
    for (int i = 0; i < cur.n - 1; i++) cur.notes[i] = cur.notes[i + 1];
    cur.notes[cur.n - 1] = (uint8_t)(lo + 12);
    ch_sort(&cur);
  }
  if (!n) out[0] = *c, ch_sort(&out[0]), n = 1;
  return n;
}

int var_revoice(const slot_t *in, int n, int v, const chord_t *prev, slot_t *out) {
  chord_t cands[CH_MAX * 5], last;
  int has_prev = prev && prev->n;
  if (has_prev) last = *prev;
  uint32_t g = 2000u + (uint32_t)v;
  for (int i = 0; i < n; i++) {
    out[i] = in[i];
    if (v == 0 || !in[i].chord.n) continue;
    int nc = inversions(&in[i].chord, cands), pick = 0;
    if (v == 1 && has_prev) {
      int bd = -1;
      for (int k = 0; k < nc; k++) {
        int d = distance(&last, &cands[k]);
        if (bd < 0 || d < bd) bd = d, pick = k;
      }
      out[i].chord = cands[pick];
    } else if (v == 1) {
      ch_sort(&out[i].chord);
    } else {
      out[i].chord = cands[rnd(&g) % (uint32_t)nc];
    }
    last = out[i].chord, has_prev = 1;
  }
  return n;
}

int var_apply(int revoice, const slot_t *in, int n, int value, const chord_t *prev, slot_t *out) {
  if (!revoice) return value < 0 ? var_nudge(in, n, -value, out) : var_mix(in, n, value, out);
  return var_revoice(in, n, value < 0 ? -value : value, prev, out);
}

/* ======================================================================== annuler / retablir */
typedef struct {
  slot_t slots[MAX_SLOTS];
  uint16_t nslots;
  uint8_t bars, bpb;
  euclid_t euclid;
} snap_t;

#define UNDO_DEPTH 6 /* v0.31 : 10 -> 6 (place pour le PUNCH IN) */
#define REDO_DEPTH 3
static snap_t undo_st[UNDO_DEPTH] POOL, redo_st[REDO_DEPTH] POOL;
static int n_undo, n_redo, last_key = -1;
static uint32_t last_t;

static void take(snap_t *p, const song_t *s) {
  for (int i = 0; i < s->nslots; i++) p->slots[i] = s->slots[i];
  p->nslots = s->nslots, p->bars = s->bars, p->bpb = s->beats_per_bar, p->euclid = s->euclid;
}
static void restore(song_t *s, const snap_t *p) {
  for (int i = 0; i < p->nslots; i++) s->slots[i] = p->slots[i];
  s->nslots = p->nslots, s->bars = p->bars, s->beats_per_bar = p->bpb, s->euclid = p->euclid;
}
static void push_undo(const song_t *s) {
  if (n_undo == UNDO_DEPTH) { /* la plus ancienne photo est oubliee */
    for (int i = 0; i < UNDO_DEPTH - 1; i++) undo_st[i] = undo_st[i + 1];
    n_undo--;
  }
  take(&undo_st[n_undo++], s);
}

void hist_push(const song_t *s, int key, uint32_t now) {
  if (key >= 0 && key == last_key && now - last_t < 1500u) { /* crans rapproches = une seule modification */
    last_t = now;
    n_redo = 0;
    return;
  }
  n_redo = 0;
  push_undo(s);
  last_key = key, last_t = now;
}

int hist_undo(song_t *s) {
  if (!n_undo) return 0;
  if (n_redo == REDO_DEPTH) {
    for (int i = 0; i < REDO_DEPTH - 1; i++) redo_st[i] = redo_st[i + 1];
    n_redo--;
  }
  take(&redo_st[n_redo++], s);
  restore(s, &undo_st[--n_undo]);
  last_key = -1;
  return 1;
}

int hist_redo(song_t *s) {
  if (!n_redo) return 0;
  push_undo(s);
  restore(s, &redo_st[--n_redo]);
  last_key = -1;
  return 1;
}

int hist_count(void) { return n_undo; }
void hist_clear(void) { n_undo = n_redo = 0, last_key = -1; }
