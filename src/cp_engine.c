/* Compodin FM1 - le moteur (engine.py) et les calculs de l'arpege et de la basse (arp.py). */
#include "cp_engine.h"
#include "cp_render.h"

static const uint8_t MAJ[7] = {0, 2, 4, 5, 7, 9, 11}, MIN[7] = {0, 2, 3, 5, 7, 8, 10};
static const uint8_t BASS_ORDER[8] = {0, 4, 2, 6, 1, 5, 3, 7};
#define TOP_NOTE 108
#define BOTTOM_NOTE 24
#define BASS_FLOOR 28
#define SCAN_STRIDE 4
#define POOL_MAX 40
#define SEQ_MAX 128

/* humanisation : (velocite +-, duree +- en pour mille, retard maximal en tics) */
static const struct {
  uint8_t vel;
  uint16_t len;
  uint8_t delay;
} HUMAN[NB_HUMAN] = {{0, 0, 0}, {5, 40, 1}, {9, 80, 2}, {14, 120, 3}, {20, 180, 5}};

/* hasard reproductible (xorshift) */
static uint32_t rnd(uint32_t *s) {
  uint32_t x = *s ? *s : 0x9E3779B9u;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return *s = x;
}
static int rnd_range(uint32_t *s, int lo, int hi) { /* lo..hi compris */
  return lo + (int)(rnd(s) % (uint32_t)(hi - lo + 1));
}

/* arrondi comme Python (a egalite, vers le pair) de num / den, num >= 0 */
static int round_half_even(uint32_t num, uint32_t den) {
  uint32_t q = num / den, r = num % den;
  if (2u * r > den || (2u * r == den && (q & 1u))) q++;
  return (int)q;
}

static int pmod(int a, int n) { return ((a % n) + n) % n; }

/* ======================================================================== preparation */
void engine_set_song(engine_t *en, const song_t *s) {
  layout_t lay[MAX_SLOTS];
  en->song = s;
  en->cached = s;
  int grid = song_grid_beats(s), n = song_layout(s, lay);
  for (int b = 0; b < grid; b++) en->beat_slot[b] = -1, en->beat_start[b] = 0, en->beat_empty[b] = 1;
  for (int k = 0; k < n; k++)
    for (int b = lay[k].start; b < lay[k].start + lay[k].length; b++) {
      en->beat_slot[b] = (int16_t)lay[k].index;
      en->beat_start[b] = lay[k].start;
      en->beat_empty[b] = s->slots[lay[k].index].chord.n == 0;
    }
  eu_levels(&s->euclid, en->levels);
}

void engine_reset(engine_t *en) {
  en->arp_pos = 0;
  en->has_last = 0;
  en->arp_rng = 7;
}

void engine_init(engine_t *en, const song_t *s) {
  en->tonic = 0, en->minor = 0;
  en->free_notes.n = 0;
  engine_reset(en);
  engine_set_song(en, s);
}

int engine_grid_ticks(engine_t *en) { return song_grid_beats(en->song) * PPQN; }

/* case qui sonne au tic t (dans la boucle) ; any = 1 : les cases vides comptent aussi */
static int slot_at(engine_t *en, int t, int any, int *start_tick) {
  int b = t / PPQN;
  if (b >= song_grid_beats(en->song) || en->beat_slot[b] < 0) return -1;
  if (!any && en->beat_empty[b]) return -1;
  if (start_tick) *start_tick = en->beat_start[b] * PPQN;
  return en->beat_slot[b];
}

int engine_slot_at(engine_t *en, uint32_t t_abs) {
  return slot_at(en, (int)(t_abs % (uint32_t)engine_grid_ticks(en)), 1, 0);
}

/* tics ecoules depuis le dernier redemarrage du motif ; -1 = pas de motif ici */
static int32_t phase(engine_t *en, uint32_t t_abs) {
  const song_t *s = en->song;
  int t = (int)(t_abs % (uint32_t)engine_grid_ticks(en)), st;
  switch (s->euclid.reset) {
    case RESET_GRID:
      return t;
    case RESET_BAR:
      return t % (s->beats_per_bar * PPQN);
    case RESET_CHORD:
      return slot_at(en, t, 1, &st) < 0 ? -1 : t - st;
    default:
      return (int32_t)t_abs; /* libre : ne redemarre jamais */
  }
}

int engine_current_step(engine_t *en, uint32_t t_abs) {
  int32_t ph = phase(en, t_abs);
  const euclid_t *e = &en->song->euclid;
  return ph < 0 ? -1 : (int)((ph / eu_step_ticks(e)) % e->steps);
}

/* un accord est-il declenche au tic t_abs ? (coup du motif sur une case non vide) */
static int triggers(engine_t *en, uint32_t t_abs) {
  const euclid_t *e = &en->song->euclid;
  int32_t ph = phase(en, t_abs);
  int st = eu_step_ticks(e);
  if (ph < 0 || ph % st) return 0;
  if (slot_at(en, (int)(t_abs % (uint32_t)engine_grid_ticks(en)), 0, 0) < 0) return 0;
  return en->levels[(ph / st) % e->steps] >= 1;
}

static int ticks_to_next_trigger(engine_t *en, uint32_t t_abs) {
  int limit = 2 * engine_grid_ticks(en);
  for (int d = SCAN_STRIDE; d <= limit; d += SCAN_STRIDE)
    if (triggers(en, t_abs + (uint32_t)d)) return d;
  return engine_grid_ticks(en);
}

/* ======================================================================== accords */
static int chord_events(engine_t *en, uint32_t t_abs, int slot, event_t *out) {
  const song_t *s = en->song;
  const euclid_t *e = &s->euclid;
  int32_t ph = phase(en, t_abs);
  int st = eu_step_ticks(e);
  if (ph < 0 || slot < 0 || ph % st) return 0;
  int lvl = en->levels[(ph / st) % e->steps];
  if (!lvl) return 0;
  static const uint8_t VEL[3] = {GHOST_VELOCITY, 80, 115};
  int vel = VEL[lvl - 1], dur, delay = 0;
  if (e->legato)
    dur = ticks_to_next_trigger(en, t_abs);
  else
    dur = round_half_even((uint32_t)e->gate_cs * s->tempo * PPQN, 6000u); /* secondes -> tics */
  if (dur < 1) dur = 1;
  if (e->humanize) { /* meme tic = meme variation (reproductible) */
    uint32_t r = t_abs * 7u + 13u;
    int hv = HUMAN[e->humanize].vel, hl = HUMAN[e->humanize].len;
    rnd(&r);
    vel += rnd_range(&r, -hv, hv);
    vel = vel < 20 ? 20 : vel > 127 ? 127 : vel;
    dur = dur * (1000 + rnd_range(&r, -hl, hl)) / 1000;
    if (dur < 1) dur = 1;
    delay = rnd_range(&r, 0, HUMAN[e->humanize].delay);
    dur -= delay;
    if (dur < 1) dur = 1;
  }
  out->type = EV_CHORD, out->vel = (uint8_t)vel, out->dur = (uint16_t)dur, out->delay = (uint8_t)delay;
  out->notes = *render_voicing(s, slot, t_abs); /* densite, couleurs, Variation */
  voices_limit(&out->notes, s->voices[0]);
  return 1;
}

/* ======================================================================== arpege */
/* numero du pas joue exactement a ce tic (swing compris), -1 sinon */
static int step_at(const arp_t *a, int t) {
  int st = ARES_TICKS[a->resolution], s = t / st;
  int sw = round_half_even((uint32_t)a->swing_pct * (uint32_t)st, 100u);
  return t == s * st + (s % 2 ? sw : 0) ? s : -1;
}

static void sort_notes(uint8_t *v, int n) {
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && v[j - 1] > v[j]; j--) {
      uint8_t x = v[j];
      v[j] = v[j - 1], v[j - 1] = x;
    }
}

/* notes disponibles selon la source ; renvoie leur nombre (0 = rien a jouer) */
static int build_pool(engine_t *en, const arp_t *a, const chord_t *ch, uint8_t *pool) {
  int n = 0, octs = a->octaves;
  if (a->source == SRC_FREE || a->source == SRC_CHORD) {
    chord_t base;
    if (a->source == SRC_FREE) {
      if (!en->free_notes.n) return 0;
      base = en->free_notes; /* dans l'ordre joue */
    } else {
      if (!ch || !ch->n) return 0;
      base = *ch;
      ch_sort(&base);
    }
    for (int k = 0; k < octs; k++)
      for (int i = 0; i < base.n && n < POOL_MAX; i++) pool[n++] = (uint8_t)(base.notes[i] + 12 * k);
  } else {
    const uint8_t *sc = en->minor ? MIN : MAJ;
    int root, low, q;
    if (ch && ch->n) {
      ch_recognize(ch, &root, &q);
      low = ch_min(ch);
    } else {
      root = en->tonic, low = 60;
    }
    int start = low - pmod(low - root, 12);
    for (int x = start; x < start + 12 * octs && n < POOL_MAX; x++) {
      int rel = pmod(x - en->tonic, 12);
      for (int k = 0; k < 7; k++)
        if (sc[k] == rel) pool[n++] = (uint8_t)x;
    }
    if (!n) pool[n++] = (uint8_t)start;
  }
  int m = 0;
  for (int i = 0; i < n; i++)
    if (pool[i] <= TOP_NOTE) pool[m++] = pool[i];
  return m;
}

/* ordre de parcours des notes selon le sens */
static int ordered(const uint8_t *pool, int n, int dir, uint8_t *seq) {
  uint8_t up[POOL_MAX];
  int m = 0;
  for (int i = 0; i < n; i++) up[i] = pool[i];
  sort_notes(up, n);
  switch (dir) {
    case DIR_DOWN:
      for (int i = n - 1; i >= 0; i--) seq[m++] = up[i];
      return m;
    case DIR_UPDOWN:
      for (int i = 0; i < n; i++) seq[m++] = up[i];
      for (int i = n - 2; i >= 1; i--) seq[m++] = up[i];
      return m;
    case DIR_DOWNUP:
      for (int i = n - 1; i >= 0; i--) seq[m++] = up[i];
      for (int i = 1; i <= n - 2; i++) seq[m++] = up[i];
      return m;
    case DIR_PLAYED:
      for (int i = 0; i < n; i++) seq[m++] = pool[i];
      return m;
    default:
      break;
  }
  if (n < 2) {
    for (int i = 0; i < n; i++) seq[m++] = up[i];
    return m;
  }
  switch (dir) {
    case DIR_GROUPS3:
      for (int g = 0; g < n; g++)
        for (int j = 0; j < 3; j++) seq[m++] = up[(g + j) % n];
      return m;
    case DIR_SKIP:
      for (int g = 0; g < n; g++) seq[m++] = up[g], seq[m++] = up[(g + 2) % n];
      return m;
    case DIR_THUMB:
      for (int i = 1; i < n; i++) seq[m++] = up[0], seq[m++] = up[i];
      return m;
    case DIR_CONVERGE:
    case DIR_DIVERGE: {
      uint8_t tmp[POOL_MAX];
      int k = 0, lo = 0, hi = n - 1;
      while (lo <= hi) {
        tmp[k++] = up[lo];
        if (hi != lo) tmp[k++] = up[hi];
        lo++, hi--;
      }
      for (int i = 0; i < k; i++) seq[m++] = dir == DIR_CONVERGE ? tmp[i] : tmp[k - 1 - i];
      return m;
    }
    default:
      for (int i = 0; i < n; i++) seq[m++] = up[i];
      return m;
  }
}

/* note `steps` degres de gamme au-dessus (2 = tierce, 3 = quarte, 4 = quinte) */
static int diatonic_above(engine_t *en, int note, int steps) {
  static const uint8_t CHROM[5] = {0, 0, 4, 5, 7};
  const uint8_t *sc = en->minor ? MIN : MAJ;
  int rel = pmod(note - en->tonic, 12), idx = -1;
  for (int k = 0; k < 7; k++)
    if (sc[k] == rel) idx = k;
  if (idx < 0) return note + CHROM[steps];
  int i = idx + steps;
  return note + (sc[i % 7] + 12 * (i / 7) - rel);
}

static int arp_events(engine_t *en, int t, const chord_t *ch, event_t *out) {
  const arp_t *a = &en->song->arp;
  int s = step_at(a, t);
  if (s < 0) return 0;
  int same = en->has_last == (ch != 0) && (!ch || ch_equal(ch, &en->last_chord));
  if (a->retrig && !same) en->arp_pos = 0;
  en->has_last = ch != 0;
  if (ch) en->last_chord = *ch;
  const char *motif = MOTIFS[a->motif % NB_MOTIFS][1];
  int m = cp_strlen(motif);
  if (motif[s % m] != 'x') return 0;
  uint8_t pool[POOL_MAX], seq[SEQ_MAX];
  int n = build_pool(en, a, ch, pool), note;
  if (!n) return 0;
  if (a->direction == DIR_RANDOM) {
    note = pool[rnd(&en->arp_rng) % (uint32_t)n];
  } else {
    int k = ordered(pool, n, a->direction, seq);
    note = seq[en->arp_pos % k];
  }
  en->arp_pos++;
  int st = ARES_TICKS[a->resolution], ties = 0;
  while (ties < m - 1 && motif[(s + 1 + ties) % m] == '-') ties++;
  int g = st * a->gate_pct / 100;
  int dur = ties * st + (g < 1 ? 1 : g);
  out->type = EV_ARP, out->vel = 90, out->dur = (uint16_t)dur, out->delay = 0;
  out->notes.n = 1, out->notes.notes[0] = (uint8_t)note;
  int prob = a->interval_prob < 0 ? -a->interval_prob : a->interval_prob;
  if (prob > 0 && (int)(rnd(&en->arp_rng) % 100u) < prob) {
    static const uint8_t ITV_STEPS[4] = {0, 2, 3, 4};
    int steps = a->interval_type == ITV_MIX ? rnd_range(&en->arp_rng, 2, 4) : ITV_STEPS[a->interval_type];
    int n2 = diatonic_above(en, note, steps);
    if (n2 <= TOP_NOTE) {
      if (a->interval_prob < 0)
        out->notes.notes[0] = (uint8_t)n2;
      else
        out->notes.notes[1] = (uint8_t)n2, out->notes.n = 2, ch_sort(&out->notes);
    }
  }
  return 1;
}

/* ======================================================================== basse */
/* motif de basse : 8 pas pour les temps forts, 16 pour les motifs ; renvoie la longueur */
static int bass_pattern(int value, char *pat) {
  if (value <= BASS_COUNT_MAX) {
    for (int i = 0; i < 8; i++) pat[i] = '.';
    for (int k = 0; k < value; k++) pat[BASS_ORDER[k]] = 'x';
    pat[8] = 0;
    return 8;
  }
  cp_strcpy(pat, BASS_MOTIFS[value - BASS_COUNT_MAX - 1][1], 17);
  return 16;
}

/* la fondamentale, une octave sous la note la plus grave de l'accord ; -1 = pas de basse */
static int bass_root_note(engine_t *en, const chord_t *ch, int source) {
  int root, low, q;
  if (ch && ch->n) {
    ch_recognize(ch, &root, &q);
    low = ch_min(ch);
  } else if (source == SRC_FREE && en->free_notes.n) {
    low = ch_min(&en->free_notes);
    root = low % 12;
  } else {
    return -1;
  }
  int b = low - 12;
  b -= pmod(b - root, 12);
  while (b < BASS_FLOOR) b += 12;
  return b;
}

static int bass_events(engine_t *en, int t, const chord_t *ch, event_t *out) {
  const arp_t *a = &en->song->arp;
  if (a->bass <= 0) return 0;
  int s = step_at(a, t);
  if (s < 0) return 0;
  char pat[17];
  int n = bass_pattern(a->bass, pat), i = s % n;
  if (pat[i] != 'x') return 0;
  int note = bass_root_note(en, ch, a->source);
  if (note < 0) return 0;
  int st = ARES_TICKS[a->resolution], dur;
  if (a->bass <= BASS_COUNT_MAX) { /* temps forts : jusqu'a la prochaine note de basse */
    int gap = 1;
    while (gap < n && pat[(i + gap) % n] != 'x') gap++;
    dur = gap * st * 9 / 10;
  } else {
    int ties = 0;
    while (ties < n - 1 && pat[(i + 1 + ties) % n] == '-') ties++;
    dur = (1 + ties) * st * 9 / 10;
  }
  out->type = EV_BASS, out->vel = 100, out->dur = (uint16_t)(dur < 1 ? 1 : dur), out->delay = 0;
  out->notes.n = 1, out->notes.notes[0] = (uint8_t)note;
  return 1;
}

int engine_bass_pattern(int value, char *pat) {
  if (value <= 0) return pat[0] = 0, 0;
  return bass_pattern(value, pat);
}
/* le pas de la resolution de l'arpege en cours (sans le swing : c'est pour l'affichage) */
int engine_arp_step(engine_t *en, uint32_t t_abs) {
  const arp_t *a = &en->song->arp;
  return (int)((t_abs % (uint32_t)engine_grid_ticks(en)) / ARES_TICKS[a->resolution]);
}

/* ======================================================================== un tic */
int engine_events_at(engine_t *en, uint32_t t_abs, event_t *out) {
  const song_t *s = en->song;
  int n = 0, t = (int)(t_abs % (uint32_t)engine_grid_ticks(en));
  if (en->cached != s) engine_set_song(en, s);
  if (s->metronome && t % PPQN == 0) {
    int beat = t / PPQN;
    out[n].type = EV_CLICK, out[n].vel = beat % s->beats_per_bar == 0, out[n].dur = 0, out[n].delay = 0;
    out[n].notes.n = 0;
    n++;
  }
  int slot = slot_at(en, t, 0, 0);
  n += chord_events(en, t_abs, slot, &out[n]);
  const chord_t *ch = slot >= 0 ? &s->slots[slot].chord : 0;
  if (s->arp.on && arp_events(en, t, ch, &out[n])) voices_limit(&out[n].notes, s->voices[1]), n++;
  if (s->arp.bass > 0 && bass_events(en, t, ch, &out[n])) voices_limit(&out[n].notes, s->voices[2]), n++;
  return n;
}
