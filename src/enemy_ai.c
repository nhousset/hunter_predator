/*
 * enemy_ai.c — Chorégraphie Tactique 60 FPS (Flancs, Roulades Ghillie, Pas d'Ombre, Bonds & Ralliement)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français, Zéro Boulette Rouge)
 */

#include "enemies_priv.h"
#include "player.h"
#include "anim.h"
#include "math_rng.h"

static void rally_nearby_troops(s16 ox, s16 oy) {
    u8 k;
    for (k = 0u; k < g_active_enemies; k++) {
        enemy_slot_t *a = &g_enemy_pool[active_enemy_ids[k]];
        if (iabs16((s16)(FP_TO_PX(a->x_fp) - ox)) <= 96 &&
            iabs16((s16)(FP_TO_PX(a->y_fp) - oy)) <= 96) {
            a->flags |= EF_RALLIED;
        }
    }
}

void enemy_steer_tactical_ai(u8 idx, enemy_slot_t *e, u8 kind, s16 ex, s16 ey,
                             s16 dx, s16 dy, s16 dist_m, u8 loop) {
    s32 ux32, uy32;
    s16 ux, uy, sx, sy, spd = 430;
    u8 mode = e->wander_dir, sc = e->sub_class;

    math_unit_vec_fp(dx, dy, &ux32, &uy32);
    ux = (s16)ux32;
    uy = (s16)uy32;

    if (e->wander_timer > 0u) {
        e->wander_timer--;
    } else if (mode == EMOVE_BRACE_WINDUP && kind == ENEMY_HOUND) {
        mode = EMOVE_LEAP_LUNGE;
        e->wander_timer = 16u;
        e->attack_cd = 44u;
    } else {
        mode = (dist_m > 64 && ((idx + g_enemy_frame_tick) & 3u) != 0u)
             ? (((idx & 1u) != 0u) ? EMOVE_FLANK_L : EMOVE_FLANK_R)
             : EMOVE_CHASE;
        e->wander_timer = (u8)(20u + (rng_u8() & 15u));
    }

    /* Déclenchement des manœuvres spéciales par archétype (zéro projectile, 100% mouvement & mêlée) */
    if (e->attack_cd == 0u && mode <= EMOVE_FLANK_R) {
        if (kind == ENEMY_HOUND && dist_m >= 48 && dist_m <= 116) {
            mode = EMOVE_BRACE_WINDUP; e->wander_timer = 9u; e->attack_cd = 48u;
        } else if (kind == ENEMY_PREDATOR_SCOUT) {
            if (sc == PR_CASTE_SHADOW && dist_m >= 52 && dist_m <= 132) {
                mode = EMOVE_ROLL_DODGE; e->wander_timer = 15u; e->attack_cd = 42u; e->decloak2 = 16u;
            } else if (sc == PR_CASTE_SPEAR && dist_m >= 56 && dist_m <= 136) {
                mode = EMOVE_LEAP_LUNGE; e->wander_timer = 18u; e->attack_cd = 46u;
            } else if (dist_m >= 50 && dist_m <= 108) {
                mode = EMOVE_LEAP_LUNGE; e->wander_timer = 14u; e->attack_cd = 36u; e->decloak2 = 36u;
            }
        } else if (kind == ENEMY_GUERRILLA) {
            if (sc == EN_CLASS_COMMANDO && dist_m >= 48 && dist_m <= 122) {
                mode = EMOVE_ROLL_DODGE; e->wander_timer = 16u; e->attack_cd = 48u;
            } else if (sc == EN_CLASS_OFFICER && dist_m >= 58 && dist_m <= 164) {
                mode = EMOVE_RALLY_CMD; e->wander_timer = 22u; e->attack_cd = 110u;
                rally_nearby_troops(ex, ey);
            } else if (sc == EN_CLASS_HEAVY && dist_m >= 44 && dist_m <= 108) {
                mode = EMOVE_BRACE_WINDUP; e->wander_timer = 22u; e->attack_cd = 76u;
            } else if (sc == EN_CLASS_FLAMER && dist_m >= 38 && dist_m <= 86) {
                mode = EMOVE_BRACE_WINDUP; e->wander_timer = 10u; e->attack_cd = 64u;
            }
        }
    }
    e->wander_dir = mode;

    /* Vitesse par type & par manœuvre active */
    if (kind == ENEMY_HOUND) {
        spd = (mode == EMOVE_BRACE_WINDUP) ? 140
            : ((mode == EMOVE_LEAP_LUNGE) ? 830 : ((sc != 0u) ? 620 : 570));
    } else if (kind == ENEMY_PREDATOR_SCOUT) {
        if (mode == EMOVE_LEAP_LUNGE)      spd = (sc == PR_CASTE_SPEAR) ? 810 : 770;
        else if (mode == EMOVE_ROLL_DODGE) spd = 820;
        else spd = (sc == PR_CASTE_SHADOW) ? 585
                 : ((sc == PR_CASTE_BERSERKER) ? 560 : ((sc == PR_CASTE_SPEAR) ? 520 : 495));
        if (dist_m <= 74 && e->decloak2 < 20u) e->decloak2 = 20u;
    } else {
        static const s16 k_hspd[EN_HUMAN_CLASS_COUNT] = { 430, 530, 445, 455, 365, 545, 390 };
        spd = (sc < EN_HUMAN_CLASS_COUNT) ? k_hspd[sc] : 430;
        if (mode == EMOVE_ROLL_DODGE)        spd = 700;
        else if (mode == EMOVE_BRACE_WINDUP) spd = 80;
        else if (mode == EMOVE_RALLY_CMD)    spd = 0;
    }
    if (enemy_is_rallied(e) && spd > 0) spd = (s16)(spd + (spd >> 3));
    if (loop >= 2u)                     spd = (s16)(spd + (spd >> 2));

    /* Vecteur directionnel : direct, flanc gauche/droit ±30°, ou esquive oblique ±60° */
    sx = ux;
    sy = uy;
    if (mode == EMOVE_ROLL_DODGE) {
        s16 px_v = ((idx & 1u) != 0u) ? (s16)-uy : uy;
        s16 py_v = ((idx & 1u) != 0u) ? ux : (s16)-ux;
        sx = (s16)((ux >> 1) + px_v);
        sy = (s16)((uy >> 1) + py_v);
    } else if (mode == EMOVE_FLANK_L && dist_m > 42) {
        sx = (s16)(ux - (uy >> 1));
        sy = (s16)(uy + (ux >> 1));
    } else if (mode == EMOVE_FLANK_R && dist_m > 42) {
        sx = (s16)(ux + (uy >> 1));
        sy = (s16)(uy - (ux >> 1));
    }
    e->vx_fp = (s16)(muls16(sx, spd) >> 8);
    e->vy_fp = (s16)(muls16(sy, spd) >> 8);
}
