/*
 * hunt_xp.c — Pont Unifié Deck-Builder : Médailles -> Draft 4 Cartes & Predators -> Tête Xéno (12s)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#include "hunt_xp.h"
#include "deck.h"
#include "roulette.h"
#include "weapons.h"
#include "player.h"
#include "squad.h"
#include "rpg_save.h"
#include "sound.h"
#include "math_rng.h"
#include "crom_assets.h"
#include "video.h"

#define MAX_MED_DROPS   10u

typedef struct {
    s16 wx, wy;
    u16 ttl;
    u8  active;
} med_drop_t;

static hunt_state_t g_hunt;
static med_drop_t   g_meds[MAX_MED_DROPS];

static const char *const k_upg_titles[UPG_COUNT] = {
    "MINIGUN COMMANDO", "MACHETTE JUNGLE ", "LASER PLASMA    ", "MORTIER AUTO    ",
    "BOTTES VITESSE  ", "ROULADE ESQUIVE ", "KEVLAR BLINDE   ", "RATION MEDICALE ",
    "AIMANT MEDAILLES", "COUTEAUX ORBIT. ", "BOULES DE FEU   ", "MUNITIONS CHOC  "
};

static const char *const k_upg_descs[UPG_COUNT] = {
    "RAFALE AUTO +CADENCE & EVENTAIL",
    "TAILLADE G/D CORPS-A-CORPS +DEG",
    "RAYON CYAN RICOCHET SUR ECRAN  ",
    "SALVE D'OBUS LOURDS EN CLOCHE  ",
    "VITESSE COURSE +10% & ROULADE  ",
    "ROULADE 18F + INVINCIBILITE    ",
    "PV MAX +20, SOIN +20 & BLINDAGE",
    "SOIGNE +30 PV IMMEDIATEMENT    ",
    "RAYON AIMANT +44PX & +MEDAILLES",
    "LAMES TOURNANTES ANTI-HORDE    ",
    "CONE DE BOULES DE FEU EXPLOSIF ",
    "CADENCE DE TIR +15% & +PUISS.  "
};

static void sync_hunt_from_deck(void) {
    const deck_state_t *dk = deck_get();
    u8 tier = dk->draft_tier;
    g_hunt.levels[UPG_SALVO]      = deck_get_weapon_level(CARD_WPN_RIFLE);
    g_hunt.levels[UPG_MACHETE]    = deck_get_weapon_level(CARD_WPN_MACHETE);
    g_hunt.levels[UPG_FIREBALL]   = deck_get_weapon_level(CARD_WPN_FIREBALL);
    g_hunt.levels[UPG_PLASMA]     = deck_get_weapon_level(CARD_WPN_PLASMA);
    g_hunt.levels[UPG_KNIVES]     = deck_get_weapon_level(CARD_WPN_KNIVES);
    g_hunt.levels[UPG_MORTAR]     = deck_get_weapon_level(CARD_WPN_MORTAR);
    g_hunt.levels[UPG_MAGNET]     = deck_get_passive_level(CARD_PAS_MAGNET);
    g_hunt.levels[UPG_TAG_MAGNET] = deck_get_passive_level(CARD_PAS_MAGNET);
    g_hunt.levels[UPG_BOOTS]      = deck_get_passive_level(CARD_PAS_BOOTS);
    g_hunt.levels[UPG_ROLL]       = deck_get_passive_level(CARD_PAS_BOOTS);
    g_hunt.levels[UPG_MUD_ARMOR]  = deck_get_passive_level(CARD_PAS_KEVLAR);
    g_hunt.levels[UPG_MEDKIT]     = deck_get_passive_level(CARD_PAS_AMMO);
    g_hunt.active_upg_count       = (u8)(dk->wpn_count + dk->pas_count);
    g_hunt.xp_cur                 = dk->medal_cur;
    g_hunt.xp_next                = dk->medal_next;
    g_hunt.tier_num               = tier;
    g_hunt.threat_skulls          = (u8)((tier >= 4u) ? 5u : (1u + tier));
}

void hunt_xp_reset_map_caches(void) {
    u8 i;
    for (i = 0u; i < MAX_MED_DROPS; i++) g_meds[i].active = 0u;
    g_hunt.gold_spawned = 0u;
    g_hunt.modal_mode = MODAL_NONE;
    roulette_reset_drops();
}

void hunt_xp_init_run(void) {
    u8 i;
    for (i = 0u; i < UPG_COUNT; i++) g_hunt.levels[i] = 0u;
    g_hunt.active_upg_count = 1u;
    g_hunt.threat_skulls = 1u;
    g_hunt.predator_kills = 0u;
    g_hunt.xp_cur = 0u;
    g_hunt.xp_next = 100u;
    g_hunt.tier_num = 0u;
    g_hunt.modal_mode = MODAL_NONE;
    hunt_xp_reset_map_caches();
}

void hunt_xp_spawn_trophy(u8 kind, s16 wx, s16 wy) {
    /* Les caisses / soldats ne lâchent que des Médailles, jamais de Tête de Predator ! */
    (void)kind;
    weapons_drop_dog_tag_ex(wx, wy, 0u);
}

void hunt_xp_spawn_golden_capsule(s16 wx, s16 wy) {
    /* Remplace l'ancienne capsule dorée par 2 Médailles d'Or + 1 Trousse Médicale */
    weapons_drop_dog_tag_ex((s16)(wx - 6), wy, 1u);
    weapons_drop_dog_tag_ex((s16)(wx + 6), wy, 1u);
    hunt_xp_spawn_med_capsule(wx, (s16)(wy + 6));
}

void hunt_xp_spawn_med_capsule(s16 wx, s16 wy) {
    u8 i;
    for (i = 0u; i < MAX_MED_DROPS; i++) {
        if (g_meds[i].active == 0u) {
            g_meds[i].wx = wx; g_meds[i].wy = wy;
            g_meds[i].ttl = 1800u; g_meds[i].active = 1u;
            return;
        }
    }
}

void hunt_xp_on_predator_killed(u8 is_elite, u8 is_boss, s16 wx, s16 wy) {
    (void)is_elite;
    if (g_hunt.predator_kills < 9999u) g_hunt.predator_kills++;
    /* SEULS les Predators éliminés lâchent une TÊTE DE PREDATOR luminescente (12s) ! */
    roulette_spawn_predator_head(wx, wy, is_boss);
}

void hunt_xp_grant_dogtag(void) {
    /* Chaque Médaille / Plaque remplit la jauge d'ARSENAL TACTIQUE (100, 180, 280, 400...) */
    deck_add_medal_points(20u);
    sync_hunt_from_deck();
}

void hunt_xp_update_drops(s16 pl_x, s16 pl_y, u8 magnet_held) {
    u8 i;
    (void)magnet_held;
    sync_hunt_from_deck();
    for (i = 0u; i < MAX_MED_DROPS; i++) {
        med_drop_t *m = &g_meds[i];
        if (m->active == 0u) continue;
        if (m->ttl == 0u) { m->active = 0u; continue; }
        m->ttl--;
        if (manhattan16((s16)(pl_x - m->wx), (s16)(pl_y - m->wy)) <= 26) {
            m->active = 0u;
            sound_play_sfx(SND_SFX_UI_BLIP);
            squad_heal_all_living(3u);
            squad_set_banner(6u, 60u);
        }
    }
    roulette_update_drops(pl_x, pl_y);
}

void hunt_xp_render_drops(s16 cam_x, s16 cam_y) {
    u8 i;
    for (i = 0u; i < MAX_MED_DROPS; i++) {
        const med_drop_t *m = &g_meds[i];
        s16 sx, sy;
        if (m->active == 0u) continue;
        sx = (s16)(m->wx - cam_x - 8);
        sy = (s16)(m->wy - cam_y - 8);
        if (sx > -16 && sx < SCREEN_W && sy > -16 && sy < SCREEN_H) {
            (void)video_draw_asset(CROM_ID_LOOT_CAP_MED, sx, sy, 0u);
        }
    }
    roulette_render_drops(cam_x, cam_y);
}

u8 hunt_xp_is_modal_active(void) { return 0u; }
u8 hunt_xp_update_modal(const arcade_input_t *in) { (void)in; return 0u; }

u8 hunt_xp_get_level(u8 upg_id) {
    sync_hunt_from_deck();
    return (upg_id < UPG_COUNT) ? g_hunt.levels[upg_id] : 0u;
}

u8 hunt_xp_get_threat_skulls(void) {
    sync_hunt_from_deck();
    return g_hunt.threat_skulls;
}

u8 hunt_xp_get_gauge_pct(void) {
    return deck_get_medal_gauge_pct();
}

u8 hunt_xp_find_nearest_loot(s16 px, s16 py, s16 *out_wx, s16 *out_wy) {
    return roulette_find_nearest_head(px, py, out_wx, out_wy);
}

const hunt_state_t *hunt_xp_get(void) {
    sync_hunt_from_deck();
    return &g_hunt;
}

const char *hunt_xp_get_title(u8 upg_id) { return (upg_id < UPG_COUNT) ? k_upg_titles[upg_id] : ""; }
const char *hunt_xp_get_desc(u8 upg_id)  { return (upg_id < UPG_COUNT) ? k_upg_descs[upg_id]  : ""; }
