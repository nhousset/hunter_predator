/*
 * main.c — v1.0.0 Main Loop (Title/Attract, Neo Geo CD 8K BRAM, Endless Loops, Z80 YM2610 Audio)
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 */

#include <ngdevkit/neogeo.h>

#define DIP_TIME_OPTS_jp(opt)
#define DIP_INT_OPTS_jp(opt)
#define DIP_ENUM_OPTS_jp(opt) \
    opt(0, "DIFFICULTY", ("RECRUIT L1", "COMMANDO L2", "PREDATOR L3"), 0) \
    opt(1, "TATE MODE",  ("90 CCW CAB", "90 CW CAB"), 0)

#define DIP_TIME_OPTS_us(opt) DIP_TIME_OPTS_jp(opt)
#define DIP_INT_OPTS_us(opt)  DIP_INT_OPTS_jp(opt)
#define DIP_ENUM_OPTS_us(opt) DIP_ENUM_OPTS_jp(opt)

#define DIP_TIME_OPTS_eu(opt) DIP_TIME_OPTS_jp(opt)
#define DIP_INT_OPTS_eu(opt)  DIP_INT_OPTS_jp(opt)
#define DIP_ENUM_OPTS_eu(opt) DIP_ENUM_OPTS_jp(opt)

#include <ngdevkit/soft-dip.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Woverride-init"
GENERATE_DIP(jp, "HUNTER PREDATOR");
GENERATE_DIP(us, "HUNTER PREDATOR");
GENERATE_DIP(eu, "HUNTER PREDATOR");
#pragma GCC diagnostic pop

#include "tate_video.h"
#include "fix_hud.h"
#include "input.h"
#include "math_rng.h"
#include "sound.h"
#include "rpg_save.h"
#include "ui_screens.h"
#include "map_poi.h"
#include "traps.h"
#include "director.h"
#include "squad.h"
#include "player.h"
#include "weapons.h"
#include "enemies.h"

#define SPAWN_WORLD_X   464
#define SPAWN_WORLD_Y   640

static void compute_render_cam(const player_t *pl, s16 *out_rx, s16 *out_ry) {
    s16 shx = 0, shy = 0, rx, ry;
    traps_get_camera_shake(&shx, &shy);
    rx = (s16)(pl->cam_x + shx);
    ry = (s16)(pl->cam_y + shy);
    if (rx < 0) rx = 0; else if (rx > CAM_MAX_X) rx = CAM_MAX_X;
    if (ry < 0) ry = 0; else if (ry > CAM_MAX_Y) ry = CAM_MAX_Y;
    *out_rx = rx;
    *out_ry = ry;
}

static void start_fresh_deployment(void) {
    squad_init();
    player_init(SPAWN_WORLD_X, SPAWN_WORLD_Y);
    map_poi_init();
    traps_init();
    director_init();
    weapons_init();
    enemies_init(SPAWN_WORLD_X, SPAWN_WORLD_Y);
    fix_hud_init_gameplay();
}

static void start_endless_next_loop(void) {
    /* Preserve cumulative score, Dog Tags, surviving Squad & all Drop Card buffs! */
    squad_prepare_next_loop();
    player_redeploy_next_loop(SPAWN_WORLD_X, SPAWN_WORLD_Y);
    map_poi_init();
    traps_init();
    director_init();
    weapons_init();
    enemies_init(SPAWN_WORLD_X, SPAWN_WORLD_Y);
    fix_hud_init_gameplay();
}

int main(void) {
    u8  fps_display = 60u;
    u8  sec_tick = 0u;
    u32 last_vb_sample;

    bios_user_mode = 2u;
    rng_seed(0x5A3Cu);
    sound_init();
    input_init();
    fix_hud_init();
    tate_video_init();
    rpg_save_init();
    ui_screens_init();

    last_vb_sample = tate_video_get_stats()->vblank_frames;

    for (;;) {
        const arcade_input_t *in;
        u8 scr;

        tate_video_begin_frame();
        input_update();
        in = input_get();
        if (in->pressed != 0u) (void)rng_u16();

        scr = ui_screens_get_state();
        if (scr != SCR_GAMEPLAY && scr != SCR_ATTRACT_DEMO) {
            u8 req = ui_screens_update_and_render(in);
            if (req == UI_REQ_NEW_RUN)        start_fresh_deployment();
            else if (req == UI_REQ_NEXT_LOOP) start_endless_next_loop();
        } else {
            arcade_input_t demo_in;
            const arcade_input_t *act_in = in;
            u8 aborted = 0u;

            if (scr == SCR_ATTRACT_DEMO) {
                aborted = ui_screens_tick_attract_demo(in, &demo_in);
                act_in = &demo_in;
            }

            if (aborted == 0u) {
                const player_t *pl;
                const squad_state_t *sq = squad_get();
                u8 phase = director_get_phase();

                if (scr == SCR_GAMEPLAY && phase == DIR_PHASE_VICTORY) {
                    ui_screens_on_loop_victory();
                } else if (scr == SCR_GAMEPLAY && (sq->alive_count == 0u || phase == DIR_PHASE_FAILED)) {
                    ui_screens_on_game_over();
                } else {
                    s16 rcam_x, rcam_y;
                    u8 paused = (scr == SCR_GAMEPLAY) ? rpg_has_pending_draft() : 0u;

                    if (paused == 0u && traps_consume_hitstop() == 0u) {
                        u8 chopper_extracted = 0u;
                        player_update(act_in);
                        pl = player_get();
                        traps_update();
                        (void)map_poi_update(pl->px, pl->py, &chopper_extracted);
                        director_update(chopper_extracted);
                        enemies_update();
                        weapons_update();
                    }

                    pl = player_get();
                    sq = squad_get();
                    compute_render_cam(pl, &rcam_x, &rcam_y);

                    tate_video_set_thermal_flash(
                        director_get_bg_pal_mode((u8)(sq->thermal_flash_timer > 0u)));
                    tate_video_scroll_bg(rcam_x, rcam_y);

                    map_poi_render(rcam_x, rcam_y);
                    traps_render(rcam_x, rcam_y);
                    weapons_render(rcam_x, rcam_y);
                    enemies_render(rcam_x, rcam_y);
                    director_render(rcam_x, rcam_y);
                    player_render(rcam_x, rcam_y);

                    fix_hud_update_gameplay(pl, tate_video_get_stats(), fps_display);
                    if (scr == SCR_ATTRACT_DEMO) {
                        ui_screens_draw_attract_overlay();
                    } else if (paused != 0u) {
                        (void)ui_screens_handle_draft_modal(in);
                    }
                }
            }
        }

        sound_update_frame();
        tate_video_present();

        sec_tick++;
        if (sec_tick >= 60u) {
            u32 cur_vb = tate_video_get_stats()->vblank_frames;
            u32 delta_vb = cur_vb - last_vb_sample;
            last_vb_sample = cur_vb;
            if (delta_vb <= 60u)      fps_display = 60u;
            else if (delta_vb < 120u) fps_display = (u8)(120u - (u8)delta_vb);
            else                      fps_display = 1u;
            sec_tick = 0u;
        }
    }

    return 0;
}
