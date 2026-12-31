/*
 * neogeo_hw.h — Self-contained SNK Neo Geo CD / CDZ 68000 Hardware, LSPC2 & System ROM Definitions
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

#ifndef HUNTER_NEOGEO_HW_H
#define HUNTER_NEOGEO_HW_H

#include <stdint.h>

typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef int32_t  s32;

typedef volatile uint8_t  vu8;
typedef volatile int8_t   vs8;
typedef volatile uint16_t vu16;
typedef volatile int16_t  vs16;
typedef volatile uint32_t vu32;
typedef volatile int32_t  vs32;

/* LSPC2-A2 Video & VRAM Registers */
#define REG_VRAMADDR            ((vu16 *)0x3C0000u)
#define REG_VRAMRW              ((vu16 *)0x3C0002u)
#define REG_VRAMMOD             ((vu16 *)0x3C0004u)
#define REG_LSPCMODE            ((vu16 *)0x3C0006u)
#define REG_IRQACK              ((vu16 *)0x3C000Cu)

/* LSPC2 VRAM Address Map */
#define ADDR_SCB1               0x0000u
#define ADDR_FIXMAP             0x7000u
#define ADDR_SCB2               0x8000u
#define ADDR_SCB3               0x8200u
#define ADDR_SCB4               0x8400u

/* Watchdog, Joypad & Z80 Command Latch */
#define REG_P1CNT               ((vu8 *)0x300000u)
#define REG_WATCHDOGW           ((vu8 *)0x300001u)
#define REG_SOUND               ((vu8 *)0x320000u)
#define REG_STATUS_B            ((vu8 *)0x380000u)

/* Active Palette Bank Memory Window (256 palettes x 16 words = 8 KiB) */
#define MMAP_PALBANK1           ((vu16 *)0x400000u)

/* Hardware Controller Bitmasks (Active-Low inverted to Active-High) */
#define CNT_UP                  (1u << 0)
#define CNT_DOWN                (1u << 1)
#define CNT_LEFT                (1u << 2)
#define CNT_RIGHT               (1u << 3)
#define CNT_A                   (1u << 4)
#define CNT_B                   (1u << 5)
#define CNT_C                   (1u << 6)
#define CNT_D                   (1u << 7)

/* SNK Neo Geo CD System ROM Work RAM Variables (0x10FD80..0x10FFFF) */
#define bios_system_mode        (*(vu8  *)0x10FD80u)
#define bios_p1current          (*(vu8  *)0x10FD96u)
#define bios_statcurnt          (*(vu8  *)0x10FDACu)
#define bios_user_request       (*(vu8  *)0x10FDAEu)
#define bios_user_mode          (*(vu8  *)0x10FDAFu)

/* SNK Neo Geo CD Backup RAM / Memory Card BIOS Parameters */
#define bios_card_command       (*(vu8  *)0x10FDC4u)
#define bios_card_answer        (*(vu8  *)0x10FDC6u)
#define bios_card_start         (*(vu32 *)0x10FDC8u)
#define bios_card_size          (*(vu16 *)0x10FDCCu)
#define bios_card_fcb           (*(vu16 *)0x10FDCEu)
#define bios_card_sub           (*(vu16 *)0x10FDD0u)

#define MC_CMD_FORMAT           0x00u
#define MC_CMD_LOAD_DATA        0x02u
#define MC_CMD_SAVE_DATA        0x03u

#define MC_ERR_OK               0x00u
#define MC_ERR_NOT_FORMATTED    0x81u
#define MC_ERR_DATA_DOES_NOT_EXIST 0x82u

/* Official SNK Software DIP Table Structure (pointed by 0x116/0x11A/0x11E) */
typedef struct __attribute__((packed)) {
    char game_name[16];
    u16  time_special[3];
    u8   count_special[2];
    u8   enum_special[10];
    char opt_strings[10][12];
} soft_dip_table_t;

/* Hardware MC68000 16x16->32-bit muls.w / mulu.w helpers (prevents GCC 32-bit folding into __mulsi3) */
static inline s32 muls16(s16 a, s16 b) {
    if (__builtin_constant_p(a) && __builtin_constant_p(b)) return (s32)a * (s32)b;
    { s32 r = a; __asm__ ("muls.w %1, %0" : "+d"(r) : "dmi"(b)); return r; }
}
static inline u32 mulu16(u16 a, u16 b) {
    if (__builtin_constant_p(a) && __builtin_constant_p(b)) return (u32)a * (u32)b;
    { u32 r = a; __asm__ ("mulu.w %1, %0" : "+d"(r) : "dmi"(b)); return r; }
}

/* Assembly BIOS wrappers defined in src/neocd_crt0.s */
void neocd_bios_card(void);
void neocd_bios_cddacmd(u32 cmd_word);

#endif /* HUNTER_NEOGEO_HW_H */
