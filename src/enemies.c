/*
 * enemies.c — Horde Thermique, Patrouille LFSR, Camouflage Predator & Animateur Multi-Frames
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#include "enemies_priv.h"
#include "director.h"
#include "player.h"
#include "squad.h"
#include "map_poi.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "video.h"
#include "crom_assets.h"

typedef struct {
    s32 x_fp, y_fp, vx_fp, vy_fp;
    u8  ttl, dmg, is_plasma, active;
} enemy_bullet_t;

enemy_slot_t          g_enemy_pool[MAX_ENEMIES];
static enemy_bullet_t enemy_bullets[MAX_ENEMY_BULLETS];

u8 g_enemy_slowmo_timer;
u8 g_enemy_slowmo_sub;
u8 g_enemy_frame_tick;

static u8 g_spawn_timer;
static u8 g_active_enemies;
static u8 g_laser_locking;
static u8 g_laser_urgent;

static void spawn_enemy_at(u8 kind, s16 wx, s16 wy, u8 is_elite) {
    u8 i;
    u8 loop = rpg_get_run()->current_loop;
    u8 bonus_hp = (loop > 2u) ? (u8)((loop - 2u) << 1) : 0u;
    if (bonus_hp > 8u) bonus_hp = 8u;
    if (is_elite == 0u && map_get_attr_px(wx, wy) == TILE_SOLID) return;

    for (i = 0u; i < MAX_ENEMIES; i++) {
        if (g_enemy_pool[i].active == 0u) {
            enemy_slot_t *e = &g_enemy_pool[i];
            e->x_fp = PX_TO_FP(wx);
            e->y_fp = PX_TO_FP(wy);
            e->kind = kind;
            e->state = STATE_CHASE;
            e->is_elite = is_elite;
            e->hp = (is_elite != 0u) ? (u8)(22u + bonus_hp) :
                    ((kind == ENEMY_PREDATOR_SCOUT) ? (u8)(10u + bonus_hp) :
                     ((kind == ENEMY_GUERRILLA) ? (u8)(4u + (bonus_hp >> 1)) : 3u));
            e->attack_cd = (u8)(30u + (rng_u8() & 31u));
            e->lock_timer = 0u;
            e->hit_flash = 0u;
            e->stun_timer = 0u;
            e->shoot_flash = 0u;
            e->anim_phase = (u8)(i << 2);
            e->facing_x = 1;
            e->decloak_timer = (is_elite != 0u) ? 150u : 0u;
            e->wander_dx = 0;
            e->wander_dy = 1;
            e->wander_timer = 1u;
            e->active = 1u;
            if (kind == ENEMY_PREDATOR_SCOUT) sound_play_sfx(SND_SFX_PREDATOR_CLICK);
            return;
        }
    }
}

void enemies_spawn_elite_predator(s16 wx, s16 wy) {
    if (wx < 48) wx = 48; else if (wx > 976) wx = 976;
    if (wy < 48) wy = 48; else if (wy > 976) wy = 976;
    if (map_get_attr_px(wx, wy) == TILE_SOLID) wy = (s16)(wy + 32);
    spawn_enemy_at(ENEMY_PREDATOR_SCOUT, wx, wy, 1u);
}

void enemies_spawn_enemy_shot(s16 sx, s16 sy, s16 dx, s16 dy, u8 is_plasma) {
    u8 i;
    s32 ux, uy;
    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) {
        if (enemy_bullets[i].active == 0u) {
            math_unit_vec_fp(dx, dy, &ux, &uy);
            enemy_bullets[i].x_fp = PX_TO_FP(sx);
            enemy_bullets[i].y_fp = PX_TO_FP(sy);
            enemy_bullets[i].vx_fp = (is_plasma != 0u) ? ((ux * 19) >> 2) : ((ux * 5) >> 1);
            enemy_bullets[i].vy_fp = (is_plasma != 0u) ? ((uy * 19) >> 2) : ((uy * 5) >> 1);
            enemy_bullets[i].ttl = (is_plasma != 0u) ? 72u : 80u;
            enemy_bullets[i].dmg = (is_plasma != 0u) ? 2u : 1u;
            enemy_bullets[i].is_plasma = is_plasma;
            enemy_bullets[i].active = 1u;
            return;
        }
    }
}

void enemies_init(s16 start_px, s16 start_py) {
    u8 i;
    for (i = 0u; i < MAX_ENEMIES; i++) g_enemy_pool[i].active = 0u;
    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) enemy_bullets[i].active = 0u;

    g_spawn_timer = 35u;
    g_enemy_slowmo_timer = 0u;
    g_enemy_slowmo_sub = 0u;
    g_enemy_frame_tick = 0u;
    g_active_enemies = 0u;
    g_laser_locking = 0u;
    g_laser_urgent = 0u;

    spawn_enemy_at(ENEMY_GUERRILLA,      (s16)(start_px - 96), (s16)(start_py + 68), 0u);
    spawn_enemy_at(ENEMY_GUERRILLA,      (s16)(start_px + 92), (s16)(start_py + 64), 0u);
    spawn_enemy_at(ENEMY_HOUND,          (s16)(start_px - 96), (s16)(start_py - 68), 0u);
    spawn_enemy_at(ENEMY_PREDATOR_SCOUT, (s16)(start_px + 96), (s16)(start_py - 64), 0u);
}

static void director_try_heat_spawn(const player_t *pl, u8 phase) {
    u8 r = rng_u8();
    u8 side = (u8)(r & 3u), kind, roll;
    s16 jit = (s16)((r >> 2) << 2), sx, sy;

    if (side == 0u)      { sx = (s16)(pl->cam_x + jit); sy = (s16)(pl->cam_y - 18); }
    else if (side == 1u) { sx = (s16)(pl->cam_x + jit); sy = (s16)(pl->cam_y + SCREEN_H + 18); }
    else if (side == 2u) { sx = (s16)(pl->cam_x - 18);  sy = (s16)(pl->cam_y + jit); }
    else                 { sx = (s16)(pl->cam_x + SCREEN_W + 18); sy = (s16)(pl->cam_y + jit); }

    if (sx < 24) sx = 24; else if (sx > 1000) sx = 1000;
    if (sy < 24) sy = 24; else if (sy > 1000) sy = 1000;

    roll = rng_u8();
    if (phase == DIR_PHASE_CAMP) {
        kind = (roll > 225u && pl->heat >= 45u) ? ENEMY_PREDATOR_SCOUT :
               ((roll < 52u) ? ENEMY_HOUND : ENEMY_GUERRILLA);
    } else if (phase == DIR_PHASE_CONTACT) {
        kind = (roll > 175u) ? ENEMY_PREDATOR_SCOUT : ((roll < 75u) ? ENEMY_HOUND : ENEMY_GUERRILLA);
    } else if (phase == DIR_PHASE_NIGHTFALL) {
        kind = (roll < 120u) ? ENEMY_HOUND : ((roll > 175u) ? ENEMY_PREDATOR_SCOUT : ENEMY_GUERRILLA);
    } else {
        kind = (roll > 145u || (pl->heat >= 60u && (roll & 1u) != 0u)) ? ENEMY_PREDATOR_SCOUT :
               ((roll < 105u) ? ENEMY_HOUND : ENEMY_GUERRILLA);
    }
    spawn_enemy_at(kind, sx, sy, 0u);
}

static void pick_lfsr_wander_dir(enemy_slot_t *e) {
    static const s8 dirs_x[8] = {  0,  1,  1,  1,  0, -1, -1, -1 };
    static const s8 dirs_y[8] = { -1, -1,  0,  1,  1,  1,  0, -1 };
    u8 r = rng_u8(), d = (u8)(r & 7u);
    e->wander_dx = dirs_x[d];
    e->wander_dy = dirs_y[d];
    e->wander_timer = (u8)(28u + ((r >> 3) & 31u));
}

void enemies_update(void) {
    const player_t *pl = player_get();
    u8 loop = rpg_get_run()->current_loop;
    u8 phase = director_get_phase();
    u8 max_locks = (phase >= DIR_PHASE_MAX_HUNT || loop >= 3u) ? 2u : 1u;
    u8 max_cap = (phase == DIR_PHASE_BOSS_CRATER) ? 14u : (u8)(MAX_ENEMIES - 2u);
    u8 i, live = 0u, lock_cnt = 0u, urgent = 0u, freeze_step = 0u;
    u8 base_period = (phase >= DIR_PHASE_MAX_HUNT) ? 68u : ((phase >= DIR_PHASE_CONTACT) ? 78u : 90u);
    u8 loop_cut = (loop >= 2u) ? (u8)((loop - 1u) * 10u) : 0u;
    u8 total_cut = (u8)((pl->heat >> 1) + ((loop_cut > 28u) ? 28u : loop_cut));
    u8 spawn_period = (base_period > (u8)(total_cut + 18u)) ? (u8)(base_period - total_cut) : 18u;

    g_enemy_frame_tick++;
    if (squad_get()->alive_count == 0u || director_is_run_ended() != 0u) return;

    if (g_enemy_slowmo_timer > 0u) {
        g_enemy_slowmo_timer--;
        g_enemy_slowmo_sub++;
        if (g_enemy_slowmo_sub >= 3u) g_enemy_slowmo_sub = 0u;
        else freeze_step = 1u;
    }

    if (g_spawn_timer > 0u) {
        g_spawn_timer--;
    } else {
        g_spawn_timer = spawn_period;
        if (g_active_enemies < max_cap) director_try_heat_spawn(pl, phase);
    }

    for (i = 0u; i < MAX_ENEMIES; i++) {
        enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex, ey, dx, dy, dist_m;
        s32 vx_fp = 0, vy_fp = 0, spd;

        if (e->active == 0u) continue;
        live++;

        if (e->hit_flash > 0u)     e->hit_flash--;
        if (e->shoot_flash > 0u)   e->shoot_flash--;
        if (e->decloak_timer > 0u) e->decloak_timer--;
        if (freeze_step != 0u) {
            if (e->state == STATE_LASER_LOCK) {
                lock_cnt++;
                if (e->lock_timer <= PRED_PERFECT_WINDOW_F) urgent = 1u;
            }
            continue;
        }
        if (e->stun_timer > 0u) { e->stun_timer--; continue; }
        if (e->attack_cd > 0u)  e->attack_cd--;
        e->anim_phase++;

        ex = FP_TO_PX(e->x_fp); ey = FP_TO_PX(e->y_fp);
        dx = (s16)(pl->px - ex); dy = (s16)(pl->py - ey);
        dist_m = manhattan16(dx, dy);

        if (pl->is_muddy != 0u && dist_m >= 24) {
            e->state = STATE_WANDER;
            e->lock_timer = 0u;
        } else if (e->state == STATE_WANDER && pl->is_muddy == 0u) {
            e->state = STATE_CHASE;
        }

        if (e->state == STATE_LASER_LOCK) {
            lock_cnt++;
            e->facing_x = (dx < 0) ? -1 : 1;
            if (e->lock_timer <= PRED_PERFECT_WINDOW_F) {
                urgent = 1u;
                if (e->lock_timer == PRED_PERFECT_WINDOW_F) sound_play_sfx(SND_SFX_LASER_LOCK);
            }
            if (e->lock_timer > 0u) {
                e->lock_timer--;
            } else {
                enemies_spawn_enemy_shot(ex, ey, dx, dy, 1u);
                e->shoot_flash = 12u;
                e->state = STATE_CHASE;
                e->attack_cd = (e->is_elite != 0u) ? 75u : 110u;
            }
        } else if (e->state == STATE_WANDER) {
            if (e->wander_timer <= 1u) pick_lfsr_wander_dir(e);
            else e->wander_timer--;
            vx_fp = (s32)e->wander_dx * 160;
            vy_fp = (s32)e->wander_dy * 160;
        } else {
            s32 ux, uy;
            math_unit_vec_fp(dx, dy, &ux, &uy);
            if (e->kind == ENEMY_HOUND) {
                spd = 350 + ((s32)pl->heat << 1);
            } else if (e->kind == ENEMY_PREDATOR_SCOUT) {
                spd = (dist_m > 110) ? (240 + (s32)pl->heat) : 96;
                if (pl->is_muddy == 0u && dist_m <= 215 && e->attack_cd == 0u && lock_cnt < max_locks) {
                    e->state = STATE_LASER_LOCK;
                    e->lock_timer = rpg_get_laser_lock_frames();
                    sound_play_sfx(SND_SFX_LASER_LOCK);
                    lock_cnt++;
                }
            } else {
                spd = 205 + (s32)pl->heat;
                if (pl->is_muddy == 0u && dist_m <= 185 && e->attack_cd == 0u) {
                    enemies_spawn_enemy_shot(ex, ey, dx, dy, 0u);
                    e->shoot_flash = 12u;
                    e->attack_cd = 115u;
                }
            }
            if (loop == 2u)      spd += (spd >> 2);
            else if (loop >= 3u) spd += (spd >> 2) + (spd >> 3);
            vx_fp = (ux * spd) >> 8;
            vy_fp = (uy * spd) >> 8;
        }

        if (vx_fp < -24)      e->facing_x = -1;
        else if (vx_fp > 24)  e->facing_x = 1;

        if (vx_fp != 0) {
            s16 nx = FP_TO_PX(e->x_fp + vx_fp);
            if (map_get_attr_px(nx, ey) != TILE_SOLID) e->x_fp += vx_fp;
            else e->wander_timer = 1u;
        }
        if (vy_fp != 0) {
            s16 ny = FP_TO_PX(e->y_fp + vy_fp);
            if (map_get_attr_px(FP_TO_PX(e->x_fp), ny) != TILE_SOLID) e->y_fp += vy_fp;
            else e->wander_timer = 1u;
        }
        if (dist_m <= 16) player_try_damage(1u);
    }

    if (freeze_step == 0u) {
        for (i = 0u; i < MAX_ENEMY_BULLETS; i++) {
            enemy_bullet_t *b = &enemy_bullets[i];
            s16 bx, by;
            if (b->active == 0u) continue;
            b->x_fp += b->vx_fp;
            b->y_fp += b->vy_fp;
            bx = FP_TO_PX(b->x_fp);
            by = FP_TO_PX(b->y_fp);
            if (b->ttl == 0u || map_get_attr_px(bx, by) == TILE_SOLID) {
                b->active = 0u;
                continue;
            }
            b->ttl--;
            if (manhattan16((s16)(bx - pl->px), (s16)(by - pl->py)) <= 14) {
                b->active = 0u;
                player_try_damage(b->dmg);
            }
        }
    }

    g_active_enemies = live;
    g_laser_locking = (u8)(lock_cnt > 0u);
    g_laser_urgent = urgent;
}

void enemies_render(s16 cam_x, s16 cam_y) {
    u8 i;
    u8 cloak_lvl = rpg_get_cloak_level();
    for (i = 0u; i < MAX_ENEMIES; i++) {
        const enemy_slot_t *e = &g_enemy_pool[i];
        s16 ex, ey, sx, sy;
        u16 sprite_id;
        u8 pal = 0u, hflip;
        u8 step;

        if (e->active == 0u) continue;
        ex = FP_TO_PX(e->x_fp);
        ey = FP_TO_PX(e->y_fp);
        sx = (s16)(ex - cam_x - 16);
        sy = (s16)(ey - cam_y - 16);
        step = (u8)((e->anim_phase >> 3) & 3u);
        hflip = (u8)(e->facing_x < 0);

        if (e->kind == ENEMY_PREDATOR_SCOUT) {
            if (e->decloak_timer == 0u && e->shoot_flash == 0u) {
                if (e->hit_flash == 0u) {
                    if (cloak_lvl == 0u) {
                        if ((g_enemy_frame_tick & 3u) == 0u) continue;
                    } else if (cloak_lvl == 1u) {
                        if ((g_enemy_frame_tick & 1u) != 0u) continue;
                    } else {
                        u8 terr = map_get_attr_px(ex, ey);
                        u8 rustle = (u8)(((g_enemy_frame_tick + (i << 3)) & 31u) < 2u);
                        if (terr != TILE_WATER && terr != TILE_MUD && rustle == 0u) continue;
                    }
                }
                sprite_id = ((step & 1u) != 0u) ? CROM_ID_PREDATOR_CLOAK1 : CROM_ID_PREDATOR_CLOAK0;
            } else {
                if (e->shoot_flash > 0u) {
                    sprite_id = CROM_ID_PREDATOR_SHOOT1;
                } else if (e->state == STATE_LASER_LOCK && e->lock_timer <= 28u) {
                    sprite_id = CROM_ID_PREDATOR_SHOOT0;
                } else {
                    sprite_id = (step == 1u) ? CROM_ID_PREDATOR_SIDE :
                                ((step == 3u) ? CROM_ID_PREDATOR_1 : CROM_ID_PREDATOR_0);
                }
                if (e->is_elite != 0u) pal = 38u;
            }
        } else if (e->kind == ENEMY_HOUND) {
            sprite_id = (step == 0u) ? CROM_ID_HOUND_0 :
                        (((step & 1u) != 0u) ? CROM_ID_HOUND_1 : CROM_ID_HOUND_2);
            /* Hound side sprites face right in sheet; hound_1 faces left -> invert hflip */
            if (sprite_id == CROM_ID_HOUND_1) hflip ^= 1u;
        } else {
            sprite_id = (e->shoot_flash > 0u) ? CROM_ID_GUERRILLA_SHOOT :
                        (((step & 1u) != 0u) ? CROM_ID_GUERRILLA_1 : CROM_ID_GUERRILLA_0);
        }

        if (e->hit_flash > 0u) pal = 34u;
        (void)video_draw_asset_ex(sprite_id, sx, sy, pal, hflip);

        if (e->state == STATE_LASER_LOCK) {
            laser_fx_draw_predator_triangle(e->lock_timer, cam_x, cam_y);
        }
    }

    for (i = 0u; i < MAX_ENEMY_BULLETS; i++) {
        if (enemy_bullets[i].active != 0u) {
            const enemy_bullet_t *b = &enemy_bullets[i];
            s16 sx = (s16)(FP_TO_PX(b->x_fp) - cam_x - 8);
            s16 sy = (s16)(FP_TO_PX(b->y_fp) - cam_y - 8);
            u16 spr = (b->is_plasma != 0u)
                      ? (((b->ttl & 2u) != 0u) ? CROM_ID_FX_PLASMA_1 : CROM_ID_FX_PLASMA)
                      : CROM_ID_FX_LASER_DOT;
            (void)video_draw_asset_ex(spr, sx, sy, 0u, (u8)(b->vx_fp > 0));
        }
    }
}

u8 enemies_is_laser_locking(u8 *out_urgent) {
    if (out_urgent != (u8 *)0) *out_urgent = g_laser_urgent;
    return g_laser_locking;
}

u8 enemies_get_slowmo(void)       { return g_enemy_slowmo_timer; }
u8 enemies_get_active_count(void) { return g_active_enemies; }
