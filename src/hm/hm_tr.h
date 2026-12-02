/* Harmodin v0.38 : les textes en anglais. L'interface est ecrite en francais ; quand la langue est l'anglais
 * (hm_lang == 0, le defaut), chaque texte qui passe par l'ecran (hm_text, hm_small, leurs largeurs) ou par cp_strcpy /
 * cp_strcat dans main.c est cherche dans la table (tools_cp/gen_tr_en.py -> hm_tr_table.h, cle = le texte francais
 * exact, hachage FNV-1a + recherche dichotomique) ; absent, il reste tel quel (noms de sons, d'accords, nombres...).
 * Inclus par main.c seul, avant hm_gfx.h. */
#pragma once
#include <stdint.h>
#include "hm_tr_table.h"

static uint8_t hm_lang; /* 0 anglais, 1 francais */
static const char *tr(const char *s) {
  uint32_t h = 2166136261u, lo = 0, hi = TR_N;
  const char *p;
  if (hm_lang || !s || !*s) return s;
  for (p = s; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  while (lo < hi) {
    uint32_t m = (lo + hi) / 2;
    if (TR_H[m] < h) lo = m + 1;
    else hi = m;
  }
  for (; lo < TR_N && TR_H[lo] == h; lo++) {
    const char *a = TR_FR[lo], *b = s;
    while (*a && *a == *b) a++, b++;
    if (!*a && !*b) return TR_EN[lo];
  }
  return s;
}
static void cp_strcpy_tr(char *d, const char *s, int n) { (cp_strcpy)(d, tr(s), n); }
static void cp_strcat_tr(char *d, const char *s, int n) { (cp_strcat)(d, tr(s), n); }
#define cp_strcpy(d, s, n) cp_strcpy_tr(d, s, n)
#define cp_strcat(d, s, n) cp_strcat_tr(d, s, n)
