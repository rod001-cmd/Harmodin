/* cp_store : les morceaux gardes a l'extinction (voir cp_store.h). */
#include "cp_store.h"
#include "cp_dx7bank.h"
#include "fm1.h"

#ifndef POOL
#define POOL
#endif

/* image : "CPD1", derniere memoire, 0, reglages (32), longueurs des 8 memoires (2 octets chacune), donnees */
#define O_LAST 4
#define O_PREFS 6
#define O_DIR (O_PREFS + STORE_PREFS)
#define O_DATA (O_DIR + 2 * STORE_SLOTS)
#define SIZE SETTINGS_MAX
/* a la fin de l'image : les sons DX7 retouches (STORE_USER x 156 octets : 1 = occupe, puis le son VCED 155) */
#define USER_AT ((int)SIZE - STORE_USER * 156)

static uint8_t img[SIZE] POOL;

static void copy(uint8_t *d, const uint8_t *s, int n) {
  for (int i = 0; i < n; i++) d[i] = s[i];
}
static int get16(const uint8_t *p) { return p[0] | p[1] << 8; }
static void put16(uint8_t *p, int v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8); }

static void blank(void) {
  for (uint32_t i = 0; i < SIZE; i++) img[i] = 0;
  img[0] = 'C', img[1] = 'P', img[2] = 'D', img[3] = '1', img[O_LAST] = 0xFF;
}

int store_init(void) {
  if (settings_load(img, SIZE) == 0 && img[0] == 'C' && img[1] == 'P' && img[2] == 'D' && img[3] == '1') return 0;
  blank();
  return -1;
}

int store_used(int k) { return (unsigned)k < STORE_SLOTS ? get16(img + O_DIR + 2 * k) : 0; }
static int offset_of(int k) {
  int o = O_DATA;
  for (int i = 0; i < k; i++) o += store_used(i);
  return o;
}
int store_free(void) { return USER_AT - offset_of(STORE_SLOTS); }

const uint8_t *store_user(int k) {
  if ((unsigned)k >= STORE_USER || offset_of(STORE_SLOTS) > USER_AT) return 0;
  const uint8_t *p = img + USER_AT + 156 * k;
  return p[0] == 1 ? p + 1 : 0;
}
void store_user_put(int k, const uint8_t *vced) {
  if ((unsigned)k >= STORE_USER) return;
  uint8_t *p = img + USER_AT + 156 * k;
  if (!vced) {
    for (int i = 0; i < 156; i++) p[i] = 0;
    return;
  }
  p[0] = 1;
  copy(p + 1, vced, 155);
}
int store_last(void) { return img[O_LAST] < STORE_SLOTS ? img[O_LAST] : -1; }
void store_set_last(int k) { img[O_LAST] = (uint8_t)((unsigned)k < STORE_SLOTS ? k : 0xFF); }
uint8_t *store_prefs(void) { return img + O_PREFS; }
int store_commit(void) { return settings_save(img, SIZE); }

/* ---- un morceau en blocs */
enum { B_BASE = 1, B_EUCLID, B_ARP, B_SOUND, B_GPT, B_SLOTS, B_PUNCH }; /* B_PUNCH : v0.31 */

/* ecriture : out == 0 compte seulement les octets (pour faire la place avant d'ecrire) */
static uint8_t *w_out;
static int w_pos;
static void w_byte(int v) {
  if (w_out) w_out[w_pos] = (uint8_t)v;
  w_pos++;
}
static void w_bytes(const void *d, int n) {
  for (int i = 0; i < n; i++) w_byte(((const uint8_t *)d)[i]);
}
static void block(int tag, const void *data, int n) {
  w_byte(tag), w_byte(n & 255), w_byte(n >> 8);
  w_bytes(data, n);
}

/* ecrit le morceau dans out (0 : compte) ; renvoie sa taille */
static int encode(uint8_t *out, const song_t *s, const gpt_t *g, int key_index) {
  uint8_t base[20];
  w_out = out, w_pos = 0;
  put16(base, s->tempo);
  base[2] = s->beats_per_bar, base[3] = s->bars;
  put16(base + 4, s->nslots);
  base[6] = s->metronome, base[7] = s->voices[0], base[8] = s->voices[1], base[9] = s->voices[2];
  base[10] = (uint8_t)key_index, base[11] = s->chord_volume, base[12] = s->bass_volume, base[13] = s->volume;
  base[14] = (uint8_t)s->oct_chord, base[15] = (uint8_t)s->oct_arp, base[16] = (uint8_t)s->oct_bass;
  block(B_BASE, base, 17);
  block(B_EUCLID, &s->euclid, sizeof s->euclid);
  block(B_ARP, &s->arp, sizeof s->arp);
  block(B_SOUND, &s->sound, sizeof s->sound);
  block(B_GPT, g, sizeof *g);
  {
    uint8_t pk[2 * PK_N];
    for (int k = 0; k < PK_N; k++) pk[k] = s->pk_type[k], pk[PK_N + k] = (uint8_t)s->pk_val[k];
    block(B_PUNCH, pk, sizeof pk);
  }
  /* les cases : duree, densite, Variation, nombre de notes, notes */
  int len = 0, ns = s->nslots < MAX_SLOTS ? s->nslots : MAX_SLOTS;
  for (int i = 0; i < ns; i++) len += 4 + (s->slots[i].chord.n > CH_MAX ? CH_MAX : s->slots[i].chord.n);
  w_byte(B_SLOTS), w_byte(len & 255), w_byte(len >> 8);
  for (int i = 0; i < ns; i++) {
    const slot_t *x = &s->slots[i];
    int n = x->chord.n > CH_MAX ? CH_MAX : x->chord.n;
    w_byte(x->beats), w_byte(x->dens), w_byte(x->var), w_byte(n);
    w_bytes(x->chord.notes, n);
  }
  return w_pos;
}

static void take(void *dst, int size, const uint8_t *src, int n) { copy((uint8_t *)dst, src, n < size ? n : size); }

static int decode(const uint8_t *in, int len, song_t *s, gpt_t *g, int *key_index) {
  const uint8_t *p = in, *end = in + len;
  song_init(s);
  gpt_default(g);
  int got = 0;
  while (p + 3 <= end) {
    int tag = p[0], n = get16(p + 1);
    const uint8_t *d = p + 3;
    if (d + n > end) return -1;
    switch (tag) {
      case B_BASE:
        if (n < 17) return -1;
        s->tempo = (uint16_t)get16(d), s->beats_per_bar = d[2], s->bars = d[3];
        s->metronome = d[6], s->voices[0] = d[7], s->voices[1] = d[8], s->voices[2] = d[9];
        *key_index = d[10] <= 24 ? d[10] : 0;
        s->chord_volume = d[11], s->bass_volume = d[12], s->volume = d[13];
        s->oct_chord = (int8_t)d[14], s->oct_arp = (int8_t)d[15], s->oct_bass = (int8_t)d[16];
        got |= 1;
        break;
      case B_EUCLID: take(&s->euclid, sizeof s->euclid, d, n); break;
      case B_PUNCH:
        if (n >= 2 * PK_N)
          for (int k = 0; k < PK_N; k++) s->pk_type[k] = d[k] < 25 ? d[k] : 0, s->pk_val[k] = (int8_t)d[PK_N + k];
        break;
      case B_ARP: take(&s->arp, sizeof s->arp, d, n); break;
      case B_SOUND: {
        take(&s->sound, sizeof s->sound, d, n);
        /* sauvegarde d'avant le moteur DX7 : on garde le son d'alors */
        int at = (int)((uint8_t *)s->sound.engine - (uint8_t *)&s->sound);
        if (n <= at) s->sound.engine[0] = s->sound.engine[1] = s->sound.engine[2] = ENG_OWN;
        for (int k = 0; k < 3; k++)
          if (s->sound.engine[k] > ENG_DX7) s->sound.engine[k] = ENG_OWN;
        { /* v0.38 : un son du pack 8-bit retire -> le son de depart de l'instrument */
          static const uint8_t DEF[3] = {0, 2, 35};
          for (int k = 0; k < 3; k++)
            if (s->sound.patch[k] >= DX7_FACT_N && s->sound.patch[k] < DX7_BANK_N) s->sound.patch[k] = DEF[k];
        }
        /* sauvegarde d'avant la table de mixage : l'echo suivait "Sur" (echo_on) et il n'y avait pas de reverbe */
        int at2 = (int)((uint8_t *)s->sound.f_type - (uint8_t *)&s->sound);
        int at3 = (int)((uint8_t *)&s->sound.dx_wheel - (uint8_t *)&s->sound);
        if (n <= at3) s->sound.dx_wheel = 1; /* avant le LFO : KNOB3 = molette des sons DX7 */
        if (n <= at2) {
          for (int k = 0; k < 3; k++) s->sound.s_echo[k] = (uint8_t)(s->sound.echo_on >> k & 1 ? 100 : 0);
          s->sound.rev_mix = 0;
        }
        break;
      }
      case B_GPT: take(g, sizeof *g, d, n); break;
      case B_SLOTS: {
        const uint8_t *q = d, *qe = d + n;
        int i = 0;
        while (q + 4 <= qe && i < MAX_SLOTS) {
          slot_t *x = &s->slots[i++];
          int c = q[3] > CH_MAX ? CH_MAX : q[3];
          x->beats = q[0] ? q[0] : 1, x->dens = q[1], x->var = (int8_t)q[2], x->chord.n = (uint8_t)c;
          copy(x->chord.notes, q + 4, c);
          q += 4 + q[3];
        }
        s->nslots = (uint16_t)(i ? i : 1);
        got |= 2;
        break;
      }
      default: break; /* bloc inconnu (version plus recente) : ignore */
    }
    p = d + n;
  }
  if (got != 3) return -1;
  /* bornes : une memoire abimee ne doit rien casser */
  if (s->tempo < 30 || s->tempo > 300) s->tempo = 120;
  if (s->beats_per_bar < 1 || s->beats_per_bar > 12) s->beats_per_bar = 4;
  if (s->bars < 1) s->bars = 1;
  eu_clamp(&s->euclid);
  arp_clamp(&s->arp);
  if (g->style >= GPT_STYLES) g->style = 0;
  song_fit(s);
  return 0;
}

int store_peek(int k, int *nslots, int *tempo) {
  int n = store_used(k);
  if (!n) return -1;
  const uint8_t *p = img + offset_of(k);
  if (p[0] != B_BASE || n < 20) return -1;
  *tempo = get16(p + 3), *nslots = get16(p + 3 + 4);
  return 0;
}

int store_load(int k, song_t *s, gpt_t *g, int *key_index) {
  int n = store_used(k);
  if (!n) return -1;
  return decode(img + offset_of(k), n, s, g, key_index);
}

/* fait la place de n octets pour la memoire k (n = 0 : efface) ; renvoie son debut, -1 s'il n'y a pas la place */
static int make_room(int k, int n) {
  int old = store_used(k), total = offset_of(STORE_SLOTS);
  if (total - old + n > USER_AT) return -1;
  int a = offset_of(k), from = a + old, to = a + n, after = total - from;
  if (to < from) /* la suite recule : copier du debut vers la fin */
    for (int i = 0; i < after; i++) img[to + i] = img[from + i];
  else if (to > from) /* elle avance : de la fin vers le debut */
    for (int i = after - 1; i >= 0; i--) img[to + i] = img[from + i];
  put16(img + O_DIR + 2 * k, n);
  for (int i = to + after; i < USER_AT; i++) img[i] = 0;
  return a;
}

int store_put(int k, const song_t *s, const gpt_t *g, int key_index) {
  if ((unsigned)k >= STORE_SLOTS) return -1;
  int n = encode(0, s, g, key_index), a = make_room(k, n);
  if (a < 0) return -1;
  encode(img + a, s, g, key_index);
  return 0;
}

void store_erase(int k) {
  if ((unsigned)k >= STORE_SLOTS) return;
  make_room(k, 0);
  if (store_last() == k) store_set_last(-1);
}

/* ---- v0.37 : l'export / l'import des sauvegardes (page web, SysEx) : une memoire telle quelle (ses blocs) */
const uint8_t *store_raw(int k, int *n) {
  *n = store_used(k);
  return *n ? img + offset_of(k) : 0;
}
int store_raw_begin(int k, int total) { /* la place pour total octets ; 0 ok */
  if ((unsigned)k >= STORE_SLOTS || total < 0 || total > 0xFFFF) return -1;
  return make_room(k, total) < 0 ? -1 : 0;
}
int store_raw_write(int k, int off, const uint8_t *d, int n) {
  int u = store_used(k);
  if ((unsigned)k >= STORE_SLOTS || off < 0 || off + n > u) return -1;
  copy(img + offset_of(k) + off, d, n);
  return 0;
}
int store_raw_check(int k) { /* le debut est un bloc de base : sinon la memoire est videe */
  int n = store_used(k);
  const uint8_t *p = img + offset_of(k);
  if (n && (n < 20 || p[0] != B_BASE)) {
    store_erase(k);
    return -1;
  }
  return 0;
}
