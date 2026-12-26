/*
 * main.c — Boucle Principale 60 Hz (Donjon 4096x2048, Palmiers, Pause 07_pause, Roulette 08_roulette)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "neogeo_hw.h"
#include "video.h"
#include "fix_hud.h"
#include "input.h"
#include "math_rng.h"
#include "sound.h"
#include "rpg_save.h"
#include "ui_screens.h"
#include "ui_pause_upg.h"
#include "proc_map.h"
#include "palm_grid.h"
#include "destructibles.h"
#include "hunt_xp.h"
#include "heli_extract.h"
#include "director.h"
#include "squad.h"
#include "player.h"
#include "weapons.h"
#include "timed_bombs.h"
#include "enemies.h"
#include "hostages.h"
#include "villagers.h"
#include "camera.h"
#include "render_sort.h"

/* Official SNK Neo Geo CD Software DIP tables (JP / US / EU) in French (4:3 320x224) */
typedef struct __attribute__((packed)) {
    char game_name[16];
    u16  time_special[2];
    u8   count_special[2];
    u8   enum_special[10];
    char opt_strings[7][12];
} hunter_soft_dip_t;

#define HUNTER_DIP_INIT { \
    "HUNTER PREDATOR ", \
    { 0xFFFFu, 0xFFFFu }, \
    { 0xFFu, 0xFFu }, \
    { 0x03u, 0x02u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u }, \
    { \
        "DIFFICULTE  ", "RECRUE B1   ", "COMMANDO B2 ", "PREDATEUR B3", \
        "AUDIO CD-DA ", "ACTIF       ", "MUET        " \
    } \
}

const hunter_soft_dip_t __attribute__((section(".text.softdip"), used)) dip_jp_rom = HUNTER_DIP_INIT;
const hunter_soft_dip_t __attribute__((section(".text.softdip"), used)) dip_us_rom = HUNTER_DIP_INIT;
const hunter_soft_dip_t __attribute__((section(".text.softdip"), used)) dip_eu_rom = HUNTER_DIP_INIT;

static void start_fresh_deployment(void) {
    const dungeon_info_t *di;
    hunt_xp_init_run();
    ui_pause_init();
    proc_map_generate((u16)(video_get_stats()->vblank_frames ^ 0xA53Cu));
    di = proc_map_get_info();
    palm_grid_generate();
    destructibles_init();
    squad_init();
    hostages_init(squad_get()->active_idx);
    villagers_init();
    player_init(di->spawn_x, di->spawn_y);
    director_init();
    weapons_init();
    timed_bombs_init();
    enemies_init(di->spawn_x, di->spawn_y);
    fix_hud_init_gameplay();
}

static void start_endless_next_loop(void) {
    const dungeon_info_t *di;
    hunt_xp_reset_map_caches();
    ui_pause_init();
    proc_map_generate((u16)(video_get_stats()->vblank_frames ^ 0x5CA3u));
    di = proc_map_get_info();
    palm_grid_generate();
    destructibles_init();
    squad_prepare_next_loop();
    hostages_init(squad_get()->active_idx);
    villagers_init();
    player_redeploy_next_loop(di->spawn_x, di->spawn_y);
    director_init();
    weapons_init();
    timed_bombs_init();
    enemies_init(di->spawn_x, di->spawn_y);
    fix_hud_init_gameplay();
}

int main(void) {
    u8  fps_display = 60u;
    u8  sec_tick = 0u;
    u32 last_vb_sample;

    bios_user_mode = 1u;
    rng_seed(0x5A3Cu);
    sound_init();
    input_init();
    fix_hud_init();
    proc_map_init_tables();
    video_init();
    rpg_save_init();
    ui_pause_init();
    ui_screens_init();

    last_vb_sample = video_get_stats()->vblank_frames;

    for (;;) {
        const arcade_input_t *in;
        u8 scr;

        video_begin_frame();
        input_update();
        in = input_get();
        if (in->pressed != 0u) (void)rng_u16();

        scr = ui_screens_get_state();
        if (scr != SCR_GAMEPLAY && scr != SCR_ATTRACT_DEMO) {
            u8 req = ui_screens_update_and_render(in);
            if (req == UI_REQ_NEW_RUN)        start_fresh_deployment();
            else if (req == UI_REQ_NEXT_LOOP) start_endless_next_loop();
        } else {
            u8 paused_drawn = 0u;
            u8 just_unpaused = 0u;
            if (scr == SCR_GAMEPLAY && ui_pause_is_open() != 0u) {
                if (ui_pause_update_and_render(in) != 0u) paused_drawn = 1u;
                else just_unpaused = 1u;
            }
            if (paused_drawn == 0u) {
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
                    } else if (just_unpaused == 0u && scr == SCR_GAMEPLAY &&
                               hunt_xp_is_modal_active() == 0u && (in->sys_pressed & SYS_BTN_START) != 0u) {
                        ui_pause_open();
                        (void)ui_pause_update_and_render(in);
                    } else {
                    s16 rcam_x, rcam_y;
                    u8 modal = (scr == SCR_GAMEPLAY) ? hunt_xp_is_modal_active() : 0u;
                    if (scr == SCR_GAMEPLAY && (in->sys_pressed & SYS_BTN_SELECT) != 0u) {
                        fix_hud_toggle_perf();
                    }

                    if (modal != 0u) {
                        (void)hunt_xp_update_modal(in);
                        modal = hunt_xp_is_modal_active();
                    }

                        if (modal == 0u && just_unpaused == 0u && traps_consume_hitstop() == 0u) {
                            player_update(act_in);
                            palm_grid_update();
                            destructibles_update();
                            hostages_update();
                            villagers_update();
                            director_update(0u);
                            enemies_update();
                            weapons_update();
                            timed_bombs_update();
                        }

                        pl = player_get();
                        sq = squad_get();
                        camera_get_render_px(&rcam_x, &rcam_y);

                        if (hunt_xp_get()->modal_mode != MODAL_CAPSULE_3) {
                            video_set_thermal_flash(
                                director_get_bg_pal_mode((u8)(sq->thermal_flash_timer > 0u)));
                            video_scroll_bg(rcam_x, rcam_y);

                            /* 1. Couche Sol / Relief + Ombres Ovales 18x7 px ancrées aux bottes */
                            proc_map_render_landmarks(rcam_x, rcam_y);
                            destructibles_render_ground(rcam_x, rcam_y);
                            weapons_render_ground(rcam_x, rcam_y);
                            heli_extract_render_ground(rcam_x, rcam_y);
                            enemies_render_shadows(rcam_x, rcam_y);
                            player_render_shadow(rcam_x, rcam_y);

                            /* 2. Couche 3D Triée en O(N) par y_feet (zéro clip de superposition !) */
                            render_sort_begin();
                            destructibles_render(rcam_x, rcam_y);
                            hostages_render(rcam_x, rcam_y);
                            villagers_render(rcam_x, rcam_y);
                            weapons_render(rcam_x, rcam_y);
                            timed_bombs_render(rcam_x, rcam_y);
                            enemies_render(rcam_x, rcam_y);
                            player_render(rcam_x, rcam_y);
                            palm_grid_render(rcam_x, rcam_y, pl->px, pl->py);
                            director_render(rcam_x, rcam_y);
                            render_sort_flush();

                            /* 3. Couche Aérienne & FX (tirs, lasers, méga-explosions C4, Huey UH-1) */
                            weapons_render_fx(rcam_x, rcam_y);
                            enemies_render_fx(rcam_x, rcam_y);
                            destructibles_render_fx(rcam_x, rcam_y);
                            timed_bombs_render_fx(rcam_x, rcam_y);
                            heli_extract_render(rcam_x, rcam_y);
                        }

                        if (modal == 0u) {
                            fix_hud_render_tactical_sprites(pl);
                            fix_hud_update_gameplay(pl, video_get_stats(), fps_display);
                        }
                        ui_render_hunt_modal();

                        if (scr == SCR_ATTRACT_DEMO) {
                            ui_screens_draw_attract_overlay();
                        }
                    }
                }
            }
        }

        sound_update_frame();
        video_present();

        sec_tick++;
        if (sec_tick >= 60u) {
            u32 cur_vb = video_get_stats()->vblank_frames;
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
