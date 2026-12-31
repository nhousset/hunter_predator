/*
 * save_carryover.h — Passage Difficulté Suivante (Max 3 Bonus) & Sauvegarde 16B Neo Geo CD ('HUNTER_P')
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224, 100% Français)
 */

#ifndef HUNTER_SAVE_CARRYOVER_H
#define HUNTER_SAVE_CARRYOVER_H

#include "neogeo_hw.h"
#include "input.h"

#define CARRY_MAX_KEPT          3u
#define CARRY_ACT_NONE          0u
#define CARRY_ACT_LAUNCH_NEXT   1u

/* Structure de sauvegarde persistante compacte exacte de 16 octets */
typedef struct __attribute__((packed)) {
    u8 magic[4];            /* 0..3  : 'H','P','S','V' */
    u8 target_difficulty;   /* 4     : 0=FACILE(Blain), 1=NORMAL(Billy), 2=DIFFICILE(Dillon), 3=EXTREME(Dutch) */
    u8 loop_rank;           /* 5     : 0=Standard, 1+=Boucle Prestige EXTREME+ */
    u8 kept_card_id[3];     /* 6..8  : ID carte 0..9 (0xFF = vide) */
    u8 kept_card_lvl[3];    /* 9..11 : Niveau acquis 1..5 (0 = vide) */
    u8 best_score24[3];     /* 12..14: Meilleur score (score >> 3 sur 24 bits Big-Endian) */
    u8 crc8;                /* 15    : CRC-8 (polynôme 0x07) sur les octets 0..14 */
} carryover_save16_t;

typedef char assert_carryover_save_16b[(sizeof(carryover_save16_t) == 16u) ? 1 : -1];

void save_carryover_init(void);
u8   save_carryover_has_valid(void);
u8   save_carryover_count_kept(void);
const carryover_save16_t *save_carryover_get(void);
void save_carryover_format_code(char out_code7[7]);
const char *save_carryover_diff_label(u8 diff_0_3, u8 loop_rank);

/* Gestion de la session active (nouvelle run vierge vs reprise / passage difficulté suivante) */
void save_carryover_prepare_fresh_run(u8 diff_0_3);
void save_carryover_prepare_from_saved(void);
void save_carryover_apply_to_new_deployment(void);
u8   save_carryover_get_active_diff(void);
u8   save_carryover_get_active_loop_rank(void);

/* Écran inter-runs DIFFICULTE SUIVANTE (STATE_CARRYOVER_SELECT) */
void save_carryover_open_screen(void);
u8   save_carryover_update_and_render(const arcade_input_t *in);

#endif /* HUNTER_SAVE_CARRYOVER_H */
