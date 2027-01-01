/*
 * cutscene.c — Cut-Scene In-Engine : Sortie du Tunnel Nord vers le Village Fortifié (~4.5s, Skippable)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "cutscene.h"
#include "tilemap_bg.h"
#include "biomes.h"
#include "anim.h"
#include "squad.h"
#include "video.h"
#include "fix_hud.h"
#include "sound.h"
#include "crom_assets.h"

#define CUTSCENE_TOTAL_FRAMES   270u    /* 4.5 s @ 60 Hz */

static u8  g_cut_active;
static u8  g_cut_run_f;
static u16 g_cut_tick;

static void draw_cinema_bars_and_text(u16 tick) {
    fix_hud_fill_rect(0u,  0u, FIX_COLS, 3u, HUD_PAL_WHITE, HUD_GLYPH_BLACK_BG);
    fix_hud_fill_rect(0u, 24u, FIX_COLS, 4u, HUD_PAL_WHITE, HUD_GLYPH_BLACK_BG);

    fix_hud_puts(4u, 1u, HUD_PAL_GOLD, "ZONE 2 : VILLAGE FORTIFIE");
    fix_hud_puts(31u, 1u, HUD_PAL_DIM, "[START]");

    if (tick < 115u) {
        fix_hud_puts(4u, 25u, HUD_PAL_WHITE, "SORTIE DU TUNNEL DU CANYON...");
        if (tick >= 36u) {
            fix_hud_puts(4u, 26u, HUD_PAL_GREEN, "ALERTE : SILHOUETTE CAMOUFLEE !");
        }
    } else {
        fix_hud_puts(4u, 25u, HUD_PAL_CYAN, "OBJECTIF : LIBEREZ TOUS LES OTAGES !");
        fix_hud_puts(4u, 26u, HUD_PAL_GOLD, "DETRUISEZ LES CAGES SOS -> PONT NORD");
    }
}

void cutscene_village_start(void) {
    dungeon_info_t dummy_di;
    g_cut_active = 1u;
    g_cut_run_f  = 0u;
    g_cut_tick   = 0u;

    /* Charge immédiatement le vrai décor tuilé du Village (Zone 2) après purge VRAM atomique ! */
    biomes_build_zone(BIOME_ZONE2_VILLAGE, biomes_get_preset(), &dummy_di);
    video_set_bg_enabled(1u);
    video_set_thermal_flash(PAL_MODE_DAY);
    video_purge_all_sprites_and_cache();
    fix_hud_clear();
    draw_cinema_bars_and_text(0u);
    sound_play_bgm(BGM_HUNT);
    sound_play_sfx(SND_SFX_PREDATOR_CLICK);
}

u8 cutscene_village_is_active(void) { return g_cut_active; }

u8 cutscene_village_update_and_render(const arcade_input_t *in) {
    u8 skip = (u8)(((in->sys_pressed & SYS_BTN_START) != 0u) ||
                   ((in->pressed & INPUT_BTN_A) != 0u));
    u8 hero = (squad_get()->active_idx < 4u) ? squad_get()->active_idx : 3u;
    s16 cam_x, cam_y, hero_wx, hero_wy, sx, sy;
    u16 h_spr;

    if (g_cut_active == 0u) return 0u;
    g_cut_tick++;
    if ((g_cut_tick & 3u) == 0u) {
        g_cut_run_f++;
        if (g_cut_run_f >= 6u) g_cut_run_f = 0u;
    }

    if ((g_cut_tick > 12u && skip != 0u) || g_cut_tick >= CUTSCENE_TOTAL_FRAMES) {
        g_cut_active = 0u;
        sound_play_sfx(SND_SFX_UI_BLIP);
        return 1u; /* Signale à main.c de lancer proprement le gameplay Zone 2 ! */
    }

    if (g_cut_tick == 44u || g_cut_tick == 120u) {
        sound_play_sfx(SND_SFX_PREDATOR_CLICK);
    }

    /* Plan 1 (0..115) : Le commando émerge sur la route pavée vers l'arche bambou + Predator camouflé */
    if (g_cut_tick < 115u) {
        cam_x   = 704;
        cam_y   = (s16)(1500 - (s16)(g_cut_tick >> 1));
        hero_wx = 864;
        hero_wy = (s16)(1692 - (s16)g_cut_tick);
    } else {
        /* Plan 2 (115..270) : Travelling vers les cabanes sur pilotis, la rivière, le pont & une cage SOS */
        u16 dt = (u16)(g_cut_tick - 115u);
        cam_x   = (s16)(704 - (s16)(dt << 1));
        if (cam_x < 352) cam_x = 352;
        cam_y   = (s16)(1442 - (s16)(dt * 4u));
        if (cam_y < 824) cam_y = 824;
        hero_wx = 864;
        hero_wy = 1576;
    }

    tilemap_bg_render(cam_x, cam_y);

    /* Commando en marche tactique sur la route pavée */
    h_spr = anim_get_hero_frame(hero, HERO_ANIM_RUN, g_cut_run_f);
    (void)video_draw_shadow((s16)(hero_wx - cam_x - 8), (s16)(hero_wy - cam_y - 8));
    anim_calc_foot_xy(h_spr, (s16)(hero_wx - cam_x), (s16)(hero_wy - cam_y), &sx, &sy);
    (void)video_draw_asset_ex(h_spr, sx, sy, 0u, 0u);

    /* Predator en camouflage optique traversant les palmiers au-dessus de l'arche */
    if (g_cut_tick >= 24u && g_cut_tick <= 112u) {
        s16 px_w = (s16)(744 + (s16)((g_cut_tick - 24u) * 3u));
        s16 py_w = 1546;
        u8  clk  = (u8)((g_cut_tick >> 3) & 3u);
        u16 pspr = anim_get_predator_frame(0u, PRED_ANIM_CLOAK, clk);
        anim_calc_foot_xy(pspr, (s16)(px_w - cam_x), (s16)(py_w - cam_y), &sx, &sy);
        (void)video_draw_asset_ex(pspr, sx, sy, 0u, 0u);
    }

    /* Cage d'otage SOS + Officier béret rouge montrés pendant le travelling sur le village & la rivière */
    {
        s16 csx = (s16)(480 - cam_x), csy = (s16)(988 - cam_y);
        if (csx > -32 && csx < (SCREEN_W + 32) && csy > -32 && csy < (SCREEN_H + 32)) {
            u16 tied = ((g_cut_tick & 16u) != 0u) ? CROM_ID_HOSTAGE_TIED_1 : CROM_ID_HOSTAGE_TIED_0;
            u16 sos  = ((g_cut_tick & 8u) != 0u)  ? CROM_ID_SOS_BEACON_1   : CROM_ID_SOS_BEACON_0;
            u16 ospr = anim_get_human_enemy_frame(EN_CLASS_OFFICER, EN_ANIM_RUN, (u8)((g_cut_tick >> 3) & 3u));
            (void)video_draw_prop(tied, (s16)(csx - 16), (s16)(csy - 30), 0u, 0u);
            (void)video_draw_prop(CROM_ID_CAGE_INTACT, (s16)(csx - 16), (s16)(csy - 30), 0u, 0u);
            (void)video_draw_prop(sos, (s16)(csx - 8), (s16)(csy - 45), 0u, 0u);
            (void)video_draw_shadow((s16)(csx + 28), (s16)(csy - 4));
            anim_calc_foot_xy(ospr, (s16)(csx + 36), (s16)(csy + 4), &sx, &sy);
            (void)video_draw_prop(ospr, sx, sy, 0u, 1u);
        }
    }

    draw_cinema_bars_and_text(g_cut_tick);
    return 0u;
}
