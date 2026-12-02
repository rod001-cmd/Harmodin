/* Tests croises 1b, cote C : lit scenarios2.txt, ecrit obtenu2.txt (meme format que attendu2.txt). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/cp_engine.h"
#include "../src/cp_render.h"
#include "../de_cote/cp_prog.h"
#include "../src/cp_edit.h"

static song_t song;
static engine_t en;

static void parse_chord(const char *t, chord_t *c) {
  c->n = 0;
  if (!strcmp(t, "-")) return;
  char b[200];
  strcpy(b, t);
  char *q;
  for (char *x = strtok_r(b, ",", &q); x; x = strtok_r(0, ",", &q)) c->notes[c->n++] = (uint8_t)atoi(x);
}
static void put_chord(const chord_t *c) {
  if (!c->n) { printf("-"); return; }
  for (int i = 0; i < c->n; i++) printf("%s%d", i ? "," : "", c->notes[i]);
}
static int parse_slots(const char *txt, slot_t *out) {
  char b[20000];
  strcpy(b, txt);
  int n = 0;
  char *q;
  for (char *t = strtok_r(b, " ", &q); t; t = strtok_r(0, " ", &q)) {
    if (!strcmp(t, "-")) continue;
    char *p1 = strchr(t, ':'), *p2 = strchr(p1 + 1, ':'), *p3 = strchr(p2 + 1, ':');
    *p1 = *p2 = *p3 = 0;
    slot_set(&out[n], 0, atoi(t));
    parse_chord(p1 + 1, &out[n].chord);
    out[n].dens = (uint8_t)atoi(p2 + 1), out[n].var = (int8_t)atoi(p3 + 1);
    n++;
  }
  return n;
}
static void put_slots(const slot_t *s, int n) {
  if (!n) { printf("-"); return; }
  for (int i = 0; i < n; i++) {
    printf("%s%d:", i ? " " : "", s[i].beats);
    put_chord(&s[i].chord);
    int k = s[i].chord.n || s[i].dens ? s[i].dens : 0;
    printf(":%d:%d", k, s[i].var);
  }
}
static char *after_bar(char *l) { char *p = strchr(l, '|'); return p ? p + 2 : l; }
static void header(const char *p) {
  int a, b, c;
  sscanf(p, "%d %d %d", &a, &b, &c);
  song_init(&song);
  song.tempo = (uint16_t)a, song.beats_per_bar = (uint8_t)b, song.bars = (uint8_t)c;
}

int main(void) {
  static char line[40000];
  static slot_t tmp[MAX_SLOTS * 2], tmp2[MAX_SLOTS * 2];
  FILE *f = fopen("scenarios2.txt", "r");
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\n")] = 0;
    char w[16];
    sscanf(line, "%15s", w);
    if (!strcmp(w, "VOICE")) {
      char a[200], p[200];
      int d, x;
      unsigned mask;
      sscanf(line + 6, "%199s %d %d %199s %u", a, &d, &x, p, &mask);
      chord_t c, pv, out;
      parse_chord(a, &c), parse_chord(p, &pv);
      render_voice_one(&c, d, x, pv.n ? &pv : 0, mask, &out);
      printf("VOICE "), put_chord(&out), printf("\n");
    } else if (!strcmp(w, "LIMIT")) {
      char a[200];
      int n;
      sscanf(line + 6, "%199s %d", a, &n);
      chord_t c;
      parse_chord(a, &c);
      voices_limit(&c, n);
      printf("LIMIT "), put_chord(&c), printf("\n");
    } else if (!strcmp(w, "RENDER")) {
      int t, mi;
      header(line + 7);
      sscanf(line + 7, "%*d %*d %*d %d %d", &t, &mi);
      song.nslots = (uint16_t)parse_slots(after_bar(line), song.slots);
      song.key_tonic = (uint8_t)t, song.key_minor = (uint8_t)mi;
      render_song(&song);
      printf("RENDER");
      for (int i = 0; i < song.nslots; i++) {
        printf(" ");
        if (song.slots[i].chord.n) put_chord(&song.rendered[i].voiced); else printf("-");
      }
      printf("\n");
    } else if (!strcmp(w, "PROG")) {
      int t, p, level, tail;
      char tg[2000];
      header(line + 5);
      sscanf(line + 5, "%*d %*d %*d %d %d %d %1999s %d", &t, &p, &level, tg, &tail);
      song.nslots = (uint16_t)parse_slots(after_bar(line), song.slots);
      uint8_t targets[MAX_SLOTS] = {0};
      int use = strcmp(tg, "-") != 0;
      if (use && strcmp(tg, "x")) {
        char *q;
        for (char *x = strtok_r(tg, ",", &q); x; x = strtok_r(0, ",", &q)) targets[atoi(x)] = 1;
      }
      int n = prog_apply(&song, t, p, level, 0, use ? targets : 0, tail);
      printf("PROG %d %d | ", n, song.bars), put_slots(song.slots, song.nslots), printf("\n");
    } else if (!strcmp(w, "LEN")) {
      int lo, hi, d;
      header(line + 4);
      sscanf(line + 4, "%*d %*d %*d %d %d %d", &lo, &hi, &d);
      song.nslots = (uint16_t)parse_slots(after_bar(line), song.slots);
      edit_set_length(&song, lo, hi, d);
      printf("LEN %d | ", song.bars), put_slots(song.slots, song.nslots), printf("\n");
    } else if (!strcmp(w, "PASTE")) {
      int at, first;
      header(line + 6);
      sscanf(line + 6, "%*d %*d %*d %d", &at);
      char *p1 = after_bar(line), *p2 = strchr(p1, '|');
      p2[-1] = 0;
      song.nslots = (uint16_t)parse_slots(p1, song.slots);
      int nc = parse_slots(p2 + 2, tmp);
      int n = edit_paste(&song, at, tmp, nc, &first);
      printf("PASTE %d %d %d | ", first, n, song.bars), put_slots(song.slots, song.nslots), printf("\n");
    } else if (!strcmp(w, "VAR")) {
      char kind[16], pv[200];
      int k;
      sscanf(line + 4, "%15s %d %199s", kind, &k, pv);
      int n = parse_slots(after_bar(line), tmp), m;
      chord_t prev;
      parse_chord(pv, &prev);
      if (!strcmp(kind, "nudge")) m = var_nudge(tmp, n, k, tmp2);
      else if (!strcmp(kind, "mix")) m = var_mix(tmp, n, k, tmp2);
      else m = var_revoice(tmp, n, k, prev.n ? &prev : 0, tmp2);
      printf("VAR "), put_slots(tmp2, m), printf("\n");
    } else if (!strcmp(w, "ENG")) {
      int a[13];
      header(line + 4);
      sscanf(line + 4, "%*d %*d %*d %d %d %d %d %d %d %d %d %d %d %d %d", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7], &a[8], &a[9], &a[10], &a[11]);
      song.nslots = (uint16_t)parse_slots(after_bar(line), song.slots);
      song.key_tonic = (uint8_t)a[0], song.key_minor = (uint8_t)a[1];
      song.voices[0] = (uint8_t)a[2], song.voices[1] = (uint8_t)a[3], song.voices[2] = (uint8_t)a[4];
      song.euclid.steps = (uint8_t)a[5], song.euclid.hits = (uint8_t)a[6], song.euclid.resolution = (uint8_t)a[7];
      eu_clamp(&song.euclid);
      song.arp.on = (uint8_t)a[8], song.arp.bass = (uint8_t)a[9];
      song.metronome = 0;
      render_song(&song);
      engine_init(&en, &song);
      en.tonic = (uint8_t)a[0], en.minor = (uint8_t)a[1];
      static char buf[400000];
      int len = 0, count = 0;
      buf[0] = 0;
      static const char *TY[] = {"click", "chord", "arp", "bass"};
      event_t ev[MAX_EVENTS];
      for (int t = 0; t < a[10]; t++) {
        int n = engine_events_at(&en, (uint32_t)t, ev);
        for (int k = 0; k < n; k++, count++) {
          chord_t c = ev[k].notes;
          ch_sort(&c);
          len += sprintf(buf + len, "%d %s %d %d", t, TY[ev[k].type], ev[k].vel, ev[k].dur);
          for (int i = 0; i < c.n; i++) len += sprintf(buf + len, " %d", c.notes[i]);
          len += sprintf(buf + len, "\n");
        }
      }
      printf("ENG %d\n%s", count, buf);
    }
  }
  return 0;
}
