/*
 * math_rng.c — 16-bit Galois LFSR & Zero-Division 32-Angle Fixed-Point LUT
 * HUNTER PREDATOR v1.0.0 — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#include "math_rng.h"

static u16 g_lfsr_state = 0xACE1u;

/* 32-step cosine & sine tables scaled by 256 (0..31 => 0..360 deg) */
const s16 g_cos32[32] = {
     256,  251,  237,  213,  181,  142,   98,   50,
       0,  -50,  -98, -142, -181, -213, -237, -251,
    -256, -251, -237, -213, -181, -142,  -98,  -50,
       0,   50,   98,  142,  181,  213,  237,  251
};

const s16 g_sin32[32] = {
       0,   50,   98,  142,  181,  213,  237,  251,
     256,  251,  237,  213,  181,  142,   98,   50,
       0,  -50,  -98, -142, -181, -213, -237, -251,
    -256, -251, -237, -213, -181, -142,  -98,  -50
};

void rng_seed(u16 seed) {
    g_lfsr_state = (seed != 0u) ? seed : 0xACE1u;
}

u16 rng_u16(void) {
    u16 lsb = (u16)(g_lfsr_state & 1u);
    g_lfsr_state >>= 1;
    if (lsb != 0u) {
        g_lfsr_state ^= 0xB400u;
    }
    return g_lfsr_state;
}

u8 rng_u8(void) {
    return (u8)(rng_u16() & 0xFFu);
}

void math_unit_vec_fp(s16 dx, s16 dy, s32 *out_ux, s32 *out_uy) {
    s16 ax = iabs16(dx), ay = iabs16(dy), major, minor;
    u8 swap = 0u;
    s32 minor8, major2, u, v;

    if (ax == 0 && ay == 0) {
        *out_ux = 0;
        *out_uy = -256;
        return;
    }
    if (ay > ax) {
        major = ay; minor = ax; swap = 1u;
    } else {
        major = ax; minor = ay;
    }

    minor8 = (s32)minor << 3;
    major2 = (s32)major << 1;

    if (minor8 < (s32)major) {
        u = 256; v = 0;
    } else if (minor8 < (major2 + (s32)major)) {
        u = 248; v = 62;
    } else if (minor8 < ((major2 << 1) + (s32)major)) {
        u = 228; v = 116;
    } else if (minor8 < (((s32)major << 3) - (s32)major)) {
        u = 201; v = 158;
    } else {
        u = 181; v = 181;
    }

    if (swap != 0u) {
        s32 tmp = u; u = v; v = tmp;
    }
    *out_ux = (dx < 0) ? -u : u;
    *out_uy = (dy < 0) ? -v : v;
}
