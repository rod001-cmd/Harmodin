/* Tests croises ChordGPT, cote C : lit scenarios3.txt, ecrit obtenu3.txt. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/cp_gpt.c" /* acces aux fonctions internes (voice, ...) */

static void parse_chord(const char *t, chord_t *c) {
  c->n = 0;
  if (!strcmp(t, "-")) return;
  char b[200];
  strcpy(b, t);
  char *q;
  for (char *x = strtok_r(b, ",", &q); x; x = strtok_r(0, ",", &q)) c->notes[c->n++] = (uint8_t)atoi(x);
}
static void put(const chord_t *c) {
  if (!c->n) { printf("-"); return; }
  for (int i = 0; i < c->n; i++) printf("%s%d", i ? "," : "", c->notes[i]);
}
static const char *FN[NB_FAM] = {"maj", "min", "dom", "sus", "hdim", "dim", "aug"};
static int cmpstr(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }
static void hist_print(int *h, double nn, int N) {
  char *keys[200]; static char buf[200][16]; int k = 0;
  for (int r = 0; r < 12; r++) for (int f = 0; f < NB_FAM; f++) if (h[r * NB_FAM + f]) { sprintf(buf[k], "%d:%s=%d", r, FN[f], h[r * NB_FAM + f]); keys[k] = buf[k]; k++; }
  qsort(keys, k, sizeof keys[0], cmpstr);
  printf("%.3f", nn / N);
  for (int i = 0; i < k; i++) printf(" %s", keys[i]);
  printf("\n");
}
static void fam_of(const chord_t *c, int tonic, int *h) {
  int r, q; ch_recognize(c, &r, &q);
  h[m12(r - tonic) * NB_FAM + family_of(q)]++;
}

int main(void) {
  static char line[20000];
  FILE *f = fopen("scenarios3.txt", "r");
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\n")] = 0;
    char w[16]; sscanf(line, "%15s", w);
    if (!strcmp(w, "SHAPE")) {
      int q, v, rel[16]; sscanf(line + 6, "%d %d", &q, &v);
      int n = gpt_shape(q, v, rel);
      printf("SHAPE"); for (int i = 0; i < n; i++) printf("%s%d", i ? "," : " ", rel[i]); printf("\n");
    } else if (!strcmp(w, "PLACE")) {
      int root, q, v, num, den, rel[16]; char p[200]; chord_t prev, out;
      sscanf(line + 6, "%d %d %d %d %d %199s", &root, &q, &v, &num, &den, p);
      parse_chord(p, &prev);
      int n = gpt_shape(q, v, rel);
      gpt_place(root, rel, n, num, den, prev.n ? &prev : 0, &out);
      printf("PLACE "), put(&out), printf("\n");
    } else if (!strcmp(w, "GENTLE")) {
      char a[200], p[200]; chord_t c, prev, out;
      sscanf(line + 7, "%199s %199s", a, p); parse_chord(a, &c); parse_chord(p, &prev);
      gpt_gentle(&c, prev.n ? &prev : 0, 0, &out);
      printf("GENTLE "), put(&out), printf("\n");
    } else if (!strcmp(w, "VOICE")) {
      int st, q, root, gentle, num, den; char p[200]; chord_t prev, out; gpt_t g;
      sscanf(line + 6, "%d %d %d %d %d %d %199s", &st, &q, &root, &gentle, &num, &den, p);
      parse_chord(p, &prev); gpt_default(&g); g.style = (uint8_t)st; g.level = 5;
      voice(root, q, &g, num, den, prev.n ? &prev : 0, gentle ? V_GENTLE : -1, 0, &out);
      printf("VOICE "), put(&out), printf("\n");
    } else if (!strcmp(w, "MOVE")) {
      int st, L, pq; gpt_t g; uint32_t mv[180];
      sscanf(line + 5, "%d %d %d", &st, &L, &pq); gpt_default(&g); g.style = (uint8_t)st; g.level = (int8_t)L;
      gpt_movement(pq, &g, L, mv);
      printf("MOVE"); for (int c = 0; c < 180; c++) printf(" %.7f", mv[c] / 16777216.0); printf("\n");
    } else if (!strcmp(w, "DIAT")) {
      int t, mi, r; gpt_t g; sscanf(line + 5, "%d %d %d", &t, &mi, &r);
      gpt_default(&g); g.tonic = (uint8_t)t, g.minor = (uint8_t)mi;
      int fa = gpt_diatonic_family(r, &g);
      printf("DIAT %s\n", fa < 0 ? "None" : FN[fa]);
    } else if (!strcmp(w, "GEN")) {
      int st, L, t, mi, N; char p[200]; chord_t prev, out; gpt_t g; int h[12 * NB_FAM] = {0}; double nn = 0;
      sscanf(line + 4, "%d %d %d %d %d %199s", &st, &L, &t, &mi, &N, p); parse_chord(p, &prev);
      gpt_default(&g); g.style = (uint8_t)st, g.level = (int8_t)L, g.tonic = (uint8_t)t, g.minor = (uint8_t)mi;
      gpt_rng_t r = 12345u + (uint32_t)st * 31u + (uint32_t)(L + 20);
      for (int i = 0; i < N; i++) { gpt_next_chord(i % 2 ? &prev : 0, &g, &r, &out); fam_of(&out, t, h); nn += out.n; }
      printf("GEN "), hist_print(h, nn, N);
    } else if (!strcmp(w, "TRA")) {
      int st, L, t, mi, N; char a[200], p[200], x[200]; chord_t src, prev, nxt; gpt_t g; int h[12 * NB_FAM] = {0}; double nn = 0;
      sscanf(line + 4, "%d %d %d %d %d %199s %199s %199s", &st, &L, &t, &mi, &N, a, p, x);
      parse_chord(a, &src), parse_chord(p, &prev), parse_chord(x, &nxt);
      gpt_default(&g); g.style = (uint8_t)st, g.level = (int8_t)L, g.tonic = (uint8_t)t, g.minor = (uint8_t)mi;
      slot_t in, out;
      slot_set(&in, &src, 4);
      for (int v = 1; v <= N; v++) { gpt_transform(&in, 1, &g, v, &prev, &nxt, &out); fam_of(&out.chord, t, h); nn += out.chord.n; }
      printf("TRA "), hist_print(h, nn, N);
    }
  }
  return 0;
}
