/* dx7compat : ce qui manque au moteur DX7 de M-VAVE (FM1 Open, web/synth) sur foma, sans bibliotheque C :
 * memset/memcpy (fournis par la plateforme), une reserve pour calloc, les bornes des entiers et une division
 * 64 bits faite a la main (la puce n'en a pas). Ajoute pour le Compodin. */
#ifndef DX7COMPAT_H
#define DX7COMPAT_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
void *memset(void *d, int c, unsigned n);
void *memcpy(void *d, const void *s, unsigned n);
void *calloc(size_t n, size_t sz); /* reserve fixe (dx7glue.c), jamais rendue */
void free(void *p);
#ifndef INT_MAX
#define INT_MAX 2147483647
#define INT_MIN (-INT_MAX - 1)
#endif
#ifndef SIZE_MAX
#define SIZE_MAX 0xFFFFFFFFu
#endif
/* division 64 bits par soustractions successives (reglages et debuts de notes seulement, jamais par echantillon) */
static inline uint64_t dx_udiv64(uint64_t n, uint64_t d) {
  if (!d) return 0;
  uint64_t q = 0, r = 0;
  for (int i = 63; i >= 0; i--) {
    r = (r << 1) | ((n >> i) & 1u);
    if (r >= d) r -= d, q |= (uint64_t)1 << i;
  }
  return q;
}
static inline int abs(int x) { return x < 0 ? -x : x; }
static inline int64_t dx_sdiv64(int64_t n, int64_t d) {
  int neg = (n < 0) != (d < 0);
  uint64_t q = dx_udiv64(n < 0 ? (uint64_t)(-n) : (uint64_t)n, d < 0 ? (uint64_t)(-d) : (uint64_t)d);
  return neg ? -(int64_t)q : (int64_t)q;
}
#endif
