/* dx7glue : la reserve de memoire du moteur DX7 (calloc sans bibliotheque C). Ajoute pour le Compodin. */
#include "dx7compat.h"
#include "fm1.h"

#define DX7_ARENA 12288
static uint8_t arena[DX7_ARENA] POOL;
static uint32_t used;

void *calloc(size_t n, size_t sz) {
  uint32_t b = (uint32_t)(n * sz + 7u) & ~7u;
  if (used + b > DX7_ARENA) return 0;
  void *p = arena + used;
  used += b;
  memset(p, 0, b);
  return p;
}
void free(void *p) { (void)p; } /* les instances vivent tout le temps */
unsigned dx7_used_bytes(void) { return used; }
