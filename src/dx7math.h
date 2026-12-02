/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#ifndef _DX7MATH_H_
#define _DX7MATH_H_

#include <stddef.h>

int k_sin_q24(int x);
int k_pow2_q24(int x);
int freq_lut_acquire(int sample_rate);
void freq_lut_release(void);
int freqlut_qx(int logfreq);
int k_log2_q24(unsigned int x);
/* Compodin : mk_sin en ligne (6 appels par voix et par echantillon), ses tables en RAM */
#include <stdint.h>
#include <stdbool.h>
extern unsigned short dx7_sin_exp_table[1024];
extern unsigned short dx7_sin_log_table[1024];
static inline __attribute__((always_inline)) int mk_sin(int phase,unsigned short gain)
{
    const unsigned short phi = (unsigned short)((uint32_t)phase >> 12);
    unsigned short index = phi & 0x3ffU;
    /* Quadrants 1/3 mirror the table index; quadrants 2/3 set the sign.
     * Express both as masks so the operator hot path has no switch branches. */
    index ^= (unsigned short)(0U - ((phi >> 10) & 1U)) & 0x3ffU;
    unsigned short expVal = (unsigned short)(
        dx7_sin_log_table[index] | ((phi & 0x800U) << 4));
    expVal = (unsigned short)(expVal + gain);
    const bool isSigned = (expVal & 0x8000U) != 0U;
    expVal &= 0x7fffU;

    unsigned int result = 4096U +
        dx7_sin_exp_table[(expVal & 0x3ffU) ^ 0x3ffU];
    result >>= expVal >> 10;
    /* Multiplication avoids the undefined left shift of a negative value. */
    return isSigned ? -((int)result + 1) * 8192 : (int)result * 8192;
}

#endif
