/* cp_dx7bank : les sons DX7 du Compodin (voir tools_cp/gen_dx7bank.py) */
#ifndef CP_DX7BANK_H
#define CP_DX7BANK_H
#include <stdint.h>
/* Harmodin v0.38 : les 128 sons d'usine du FM-1 (M-VAVE) seulement ; le pack 8-bit (16 sons) est retire mais garde
 * sa place dans la numerotation (128-143 : plus valides), pour que les sons retouches U1-U16 restent 144-159 */
#define DX7_FACT_N 128
#define DX7_BANK_N 144
extern const uint8_t DX7_BANK[DX7_FACT_N][155];
#endif
