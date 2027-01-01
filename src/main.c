/*
 * main.c — Boucle 60.0 Hz (Deck-Builder 4+4, Draft Médailles, Têtes Predator, Carryover Save 16B & FPS:60)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "neogeo_hw.h"
#include "video.h"
#include "fix_hud.h"
#include "input.h"
#include "math_rng.h"
#include "sound.h"
#include "rpg_save.h"
#include "deck.h"
#include "deck_ui.h"
#include "roulette.h"
#include "save_carryover.h"
#include "ui_screens.h"
#include "ui_pause_upg.h"
#include "proc_map.h"
#include "tilemap_bg.h"
#include "biomes.h"
#include "cutscene.h"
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
#include "gore_fx.h"
#include "camera.h"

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

static void enter_campaign_zone(u8 zone_0_2, u8 fresh_run) {
    const dungeon_info_t *di;
    proc_map_load_zone(zone_0_2, (u16)(video_get_stats()->vblank_frames ^ 0xA53Cu));
    di = proc_map_get_info();
    destructibles_init();
    gore_fx_init();
    if (fresh_run != 0u) {
        squad_init();
        /* Initialise le Deck du commando + injecte dès 00:00 les <= 3 cartes sauvegardées le cas échéant ! */
        save_carryover_apply_to_new_deployment();
        player_init(di->spawn_x, di->spawn_y);
        director_init();
    } else {
        /* Conserve PV, Score, Plaques/Médailles, Têtes Predator et Deck acquis lors du changement de Zone ! */
        player_redeploy_next_loop(di->spawn_x, di->spawn_y);
    }
    hostages_init(squad_get()->active_idx);
    villagers_init();
    weapons_init();
    timed_bombs_init();
    enemies_init(di->spawn_x, di->spawn_y);
    video_set_bg_enabled(1u);
    video_scroll_bg(player_get()->cam_x, player_get()->cam_y);
    video_set_thermal_flash((zone_0_2 == BIOME_ZONE3_SANCTUARY) ? PAL_MODE_NIGHTFALL : PAL_MODE_DAY);
    video_purge_all_sprites_and_cache();
    fix_hud_init_gameplay();
    squad_set_banner((zone_0_2 == BIOME_ZONE1_CANYON) ? 0u : ((zone_0_2 == BIOME_ZONE3_SANCTUARY) ? 5u : 7u), 95u);
    if (zone_0_2 == BIOME_ZONE2_VILLAGE)        sound_play_bgm(BGM_JUNGLE);
    else if (zone_0_2 == BIOME_ZONE3_SANCTUARY) sound_play_bgm(BGM_HUNT);
}

static void start_fresh_deployment(void) {
    hunt_xp_init_run();
    ui_pause_init();
    deck_ui_init();
    roulette_init();
    enter_campaign_zone(BIOME_ZONE1_CANYON, 1u);
}

int main(void) {
    u8  fps_display = 60u;
    u16 logic_frames = 0u;

    bios_user_mode = 1u;
    rng_seed(0x5A3Cu);
    sound_init();
    input_init();
    fix_hud_init();
    proc_map_init_tables();
    video_init();
    rpg_save_init();
    save_carryover_init();
    deck_ui_init();
    roulette_init();
    ui_pause_init();
    ui_screens_init();

    g_vbl_ticks = 0u;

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
            if (req == UI_REQ_NEW_RUN || req == UI_REQ_NEXT_LOOP) start_fresh_deployment();
        } else if (scr == SCR_GAMEPLAY && cutscene_village_is_active() != 0u) {
            /* STATE_CUTSCENE_VILLAGE (~4.5 s, skippable START/A) : Sortie du Tunnel vers Zone 2 Village */
            if (cutscene_village_update_and_render(in) != 0u) {
                enter_campaign_zone(BIOME_ZONE2_VILLAGE, 0u);
            }
        } else {
            u8 modal_drawn = 0u;
            u8 just_resumed = 0u;

            if (scr == SCR_GAMEPLAY) {
                if (ui_pause_is_open() != 0u) {
                    if (ui_pause_update_and_render(in) != 0u) modal_drawn = 1u;
                    else just_resumed = 1u;
                } else if (deck_ui_is_open() != 0u) {
                    if (deck_ui_update_and_render(in) != 0u) modal_drawn = 1u;
                    else just_resumed = 1u;
                } else if (roulette_is_open() != 0u) {
                    if (roulette_update_and_render(in) != 0u) modal_drawn = 1u;
                    else just_resumed = 1u;
                }
            }

            if (modal_drawn == 0u) {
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
                    u8 z_exit = 0u;

                    if (scr == SCR_GAMEPLAY && phase == DIR_PHASE_VICTORY) {
                        ui_screens_on_loop_victory();
                    } else if (scr == SCR_GAMEPLAY && (sq->alive_count == 0u || phase == DIR_PHASE_FAILED)) {
                        ui_screens_on_game_over();
                    } else if (just_resumed == 0u && scr == SCR_GAMEPLAY &&
                               (in->sys_pressed & SYS_BTN_START) != 0u) {
                        ui_pause_open();
                        (void)ui_pause_update_and_render(in);
                    } else {
                        s16 rcam_x, rcam_y;
                        if (scr == SCR_GAMEPLAY && (in->sys_pressed & SYS_BTN_SELECT) != 0u) {
                            fix_hud_toggle_perf();
                        }

                        if (just_resumed == 0u && traps_consume_hitstop() == 0u) {
                            deck_tick_frame();
                            player_update(act_in);
                            destructibles_update();
                            hostages_update();
                            villagers_update();
                            director_update(0u);
                            enemies_update();
                            weapons_update();
                            timed_bombs_update();
                            gore_fx_update();
                        }

                        pl = player_get();
                        if (scr == SCR_GAMEPLAY) z_exit = biomes_check_zone_exit(pl->px, pl->py);

                        if (z_exit == 1u) {
                            cutscene_village_start();
                        } else if (z_exit == 2u) {
                            enter_campaign_zone(BIOME_ZONE3_SANCTUARY, 0u);
                        } else if (scr == SCR_GAMEPLAY && roulette_is_open() != 0u) {
                            (void)roulette_update_and_render(in);
                        } else if (scr == SCR_GAMEPLAY && deck_has_pending_draft() != 0u) {
                            deck_ui_open();
                            (void)deck_ui_update_and_render(in);
                        } else {
                            camera_get_render_px(&rcam_x, &rcam_y);

                            video_set_thermal_flash(director_get_bg_pal_mode(0u));
                            video_scroll_bg(rcam_x, rcam_y);

                            /* Slots Fixes [1..80] : Fenêtre Décor Tuilé LSPC2 | [81..96] : 16 Mares 16x16 */
                            proc_map_render_walls(rcam_x, rcam_y);
                            gore_fx_render_puddles(rcam_x, rcam_y);

                            /* Slots Dynamiques [97..299] : Sol, Plaques, Ombres, Troupes/Predators, Joueur & FX */
                            proc_map_render_ground(rcam_x, rcam_y);
                            destructibles_render_ground(rcam_x, rcam_y);
                            heli_extract_render_ground(rcam_x, rcam_y);

                            weapons_render_ground(rcam_x, rcam_y);
                            weapons_render(rcam_x, rcam_y);
                            enemies_render_shadows(rcam_x, rcam_y);
                            player_render_shadow(rcam_x, rcam_y);
                            timed_bombs_render(rcam_x, rcam_y);

                            destructibles_render(rcam_x, rcam_y);
                            hostages_render(rcam_x, rcam_y);
                            villagers_render(rcam_x, rcam_y);
                            enemies_render(rcam_x, rcam_y);

                            director_render(rcam_x, rcam_y);
                            player_render(rcam_x, rcam_y);

                            gore_fx_render_bursts(rcam_x, rcam_y);
                            weapons_render_fx(rcam_x, rcam_y);
                            destructibles_render_fx(rcam_x, rcam_y);
                            timed_bombs_render_fx(rcam_x, rcam_y);
                            heli_extract_render(rcam_x, rcam_y);

                            /* Slots HUD [300..360] : Deck 4+4, Mini-Carte Radar & Indicateur Cyan/Vert 16x16 */
                            fix_hud_render_tactical_sprites(pl);
                            fix_hud_update_gameplay(pl, video_get_stats(), fps_display);

                            if (scr == SCR_ATTRACT_DEMO) {
                                ui_screens_draw_attract_overlay();
                            }
                        }
                    }
                }
            }
        }

        sound_update_frame();
        logic_frames++;
        video_present();

        /* Mesure matérielle exacte des FPS réels sur 60 ticks VBlank (0 float, 0 division /) */
        if (g_vbl_ticks >= 60u) {
            fps_display = (logic_frames > 60u) ? 60u : (u8)logic_frames;
            logic_frames = 0u;
            g_vbl_ticks = (u16)(g_vbl_ticks - 60u);
        }
    }

    return 0;
}
