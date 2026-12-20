/*
 * math_rng.h — 16-bit Galois LFSR & Zero-Division 32-Angle Fixed-Point LUT
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#ifndef HUNTER_MATH_RNG_H
#define HUNTER_MATH_RNG_H

#include <ngdevkit/types.h>

/* 32-angle unit circle LUT (norm = 256 in .8 fixed-point, angle_idx in 0..31) */
extern const s16 g_cos32[32];
extern const s16 g_sin32[32];

void rng_seed(u16 seed);
u16  rng_u16(void);
u8   rng_u8(void);

static inline s16 iabs16(s16 v) {
    return (v < 0) ? (s16)(-v) : v;
}

static inline s16 manhattan16(s16 dx, s16 dy) {
    return (s16)(iabs16(dx) + iabs16(dy));
}

/* Zero-division 32-sector unit vector (norm ~256 in .8 fixed-point) */
void math_unit_vec_fp(s16 dx, s16 dy, s32 *out_ux, s32 *out_uy);

#endif /* HUNTER_MATH_RNG_H */
