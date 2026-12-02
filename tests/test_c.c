/* Tests croises, cote C : lit scenarios.txt, ecrit ce que le moteur C produit (meme format que attendu.txt). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/cp_engine.h"

static song_t song;
static engine_t en;

static void put_chord(const chord_t *c) {
  for (int i = 0; i < c->n; i++) printf(" %d", c->notes[i]);
}

static void parse_slots(char *p) { /* "4:60,64,67 2:- ..." */
  song.nslots = 0;
  for (char *tok = strtok(p, " "); tok; tok = strtok(0, " ")) {
    if (!strcmp(tok, "-")) continue;
    slot_t *x = &song.slots[song.nslots++];
    x->beats = (uint8_t)atoi(tok);
    x->chord.n = 0;
    char *q = strchr(tok, ':') + 1;
    if (*q != '-')
      for (char *n = strtok_r(q, ",", &q); n; n = strtok_r(0, ",", &q)) x->chord.notes[x->chord.n++] = (uint8_t)atoi(n);
  }
}

static void slots_text(char *out) {
  out[0] = 0;
  for (int i = 0; i < song.nslots; i++) {
    char b[64];
    sprintf(b, "%s%d:", i ? " " : "", song.slots[i].beats);
    strcat(out, b);
    if (!song.slots[i].chord.n) strcat(out, "-");
    for (int k = 0; k < song.slots[i].chord.n; k++) sprintf(b, "%s%d", k ? "," : "", song.slots[i].chord.notes[k]), strcat(out, b);
  }
}

int main(void) {
  static char line[20000];
  FILE *f = fopen("scenarios.txt", "r");
  while (fgets(line, sizeof line, f)) {
    line[strcspn(line, "\n")] = 0;
    if (!strncmp(line, "CHORD", 5)) {
      int tonic, minor, n, r, q, root, color;
      chord_t c;
      char *p = line + 6;
      tonic = (int)strtol(p, &p, 10), minor = (int)strtol(p, &p, 10), n = (int)strtol(p, &p, 10);
      c.n = (uint8_t)n;
      for (int i = 0; i < n; i++) c.notes[i] = (uint8_t)strtol(p, &p, 10);
      char name[32], txt[64], lab[32];
      ch_name(&c, name, 32);
      ch_recognize(&c, &r, &q);
      ch_notes_text(&c, txt, 64);
      dg_analyse(tonic, minor, &c, &root, &color);
      dg_label(tonic, minor, &c, lab, 32);
      printf("CHORD %s|%d %s|%s|%d %d|%s\n", name, r, QUALITIES[q].suffix, txt, root, color, lab);
    } else if (!strncmp(line, "DEG", 3)) {
      int tonic, minor, root, color, d, chrom;
      chord_t c;
      sscanf(line + 4, "%d %d %d %d %d %d", &tonic, &minor, &root, &color, &d, &chrom);
      dg_build(tonic, minor, root, color, &c);
      printf("DEG");
      put_chord(&c);
      printf(" %d\n", dg_step(tonic, minor, root, d, chrom));
    } else if (!strncmp(line, "SONG", 4)) {
      char *part[8];
      int np = 0;
      for (char *t = strtok(line + 5, "|"); t && np < 8; t = strtok(0, "|")) part[np++] = t;
      int a[16], ticks;
      song_init(&song);
      sscanf(part[0], "%d %d %d %d", &a[0], &a[1], &a[2], &a[3]);
      song.tempo = (uint16_t)a[0], song.beats_per_bar = (uint8_t)a[1], song.bars = (uint8_t)a[2], song.metronome = (uint8_t)a[3];
      char slots_in[8000];
      strcpy(slots_in, part[1]);
      euclid_t *e = &song.euclid;
      sscanf(part[2], "%d %d %d %d %d %d %d %d %d", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7], &a[8]);
      e->steps = a[0], e->hits = a[1], e->rotation = a[2], e->accents = a[3], e->resolution = a[4], e->reset = a[5];
      e->gate_cs = a[6], e->legato = a[7], e->ghosts = a[8], e->humanize = 0;
      for (int i = 0; i < EU_MAX_STEPS; i++) e->edits[i] = -1;
      char edits[200];
      strcpy(edits, part[3]);
      arp_t *ar = &song.arp;
      sscanf(part[4], "%d %d %d %d %d %d %d %d %d %d", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6], &a[7], &a[8], &a[9]);
      ar->on = a[0], ar->motif = a[1], ar->source = a[2], ar->direction = a[3], ar->resolution = a[4];
      ar->octaves = a[5], ar->bass = a[6], ar->gate_pct = a[7], ar->swing_pct = a[8], ar->retrig = a[9];
      ar->interval_prob = 0;
      int tonic, minor;
      sscanf(part[5], "%d %d", &tonic, &minor);
      char freen[200];
      sscanf(part[6], " %199s", freen);
      ticks = atoi(part[7]);
      parse_slots(slots_in);
      { /* retouches */
        char *q;
        for (char *t = strtok_r(edits, " ", &q); t; t = strtok_r(0, " ", &q))
          if (strcmp(t, "-")) e->edits[atoi(t)] = (int8_t)atoi(strchr(t, ':') + 1);
      }
      eu_clamp(e);
      arp_clamp(ar);
      song_fit(&song);
      engine_init(&en, &song);
      int dt, dm;
      song_detect_key(&song, &dt, &dm);
      en.tonic = (uint8_t)tonic, en.minor = (uint8_t)minor;
      en.free_notes.n = 0;
      if (strcmp(freen, "-")) {
        char *q;
        for (char *t = strtok_r(freen, ",", &q); t; t = strtok_r(0, ",", &q)) en.free_notes.notes[en.free_notes.n++] = (uint8_t)atoi(t);
      }
      engine_reset(&en);
      /* on compte d'abord les evenements */
      static char buf[400000];
      int count = 0, len = 0;
      buf[0] = 0;
      static const char *TY[] = {"click", "chord", "arp", "bass"};
      event_t ev[MAX_EVENTS];
      for (int t = 0; t < ticks; t++) {
        int n = engine_events_at(&en, (uint32_t)t, ev);
        for (int k = 0; k < n; k++, count++) {
          if (ev[k].type == EV_CLICK) {
            len += sprintf(buf + len, "%d click %d\n", t, ev[k].vel);
            continue;
          }
          len += sprintf(buf + len, "%d %s %d %d %d", t, TY[ev[k].type], ev[k].vel, ev[k].dur, ev[k].delay);
          chord_t c = ev[k].notes;
          ch_sort(&c);
          for (int i = 0; i < c.n; i++) len += sprintf(buf + len, " %d", c.notes[i]);
          len += sprintf(buf + len, "\n");
        }
      }
      char sl[8000];
      slots_text(sl);
      printf("SONG %d | %s | %d %d\n%s", count, sl, dt, dm, buf);
    }
  }
  return 0;
}
