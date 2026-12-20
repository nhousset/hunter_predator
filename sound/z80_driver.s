;;; ============================================================================
;;; z80_driver.s — Custom Neo Geo CD Z80 / YM2610 Sound Driver (FM + SSG + ADPCM-A)
;;; HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
;;; ============================================================================

        .module hunter_z80
        .include "nullsound/ports.inc"
        .include "nullsound/ym2610.inc"
        .include "vrom_sfx.inc"

        .equ    FIFO_BUF,       0xF800  ; 16-byte ring buffer
        .equ    FIFO_WR,        0xF810
        .equ    FIFO_RD,        0xF811
        .equ    BGM_MODE,       0xF812  ; 0:stop, 1:title, 2:jungle, 3:boss, 4:victory
        .equ    BGM_TICK,       0xF813
        .equ    BGM_STEP,       0xF814
        .equ    BGM_TEMPO,      0xF815
        .equ    RAM_WAIT_STUB,  0xFFFE  ; `jr .` (0xFE18) Z80 soft-reset wait stub

        .area   HEADER (ABS)
        .org    0x0000
        di
        jp      z80_cold_boot
        .org    0x0038
        reti

        .org    0x0066
        push    af
        push    bc
        push    hl
        in      a, (PORT_FROM_68K)
        or      a
        jr      z, nmi_done
        cp      #0x01
        jp      z, cmd_01_slot_switch
        cp      #0x03
        jp      z, cmd_03_soft_reset

        ld      c, a
        ld      a, (FIFO_WR)
        and     #0x0F
        ld      l, a
        ld      h, #0xF8
        ld      (hl), c
        inc     a
        and     #0x0F
        ld      (FIFO_WR), a
        ld      a, c
        or      #0x80
        out     (PORT_TO_68K), a
        xor     a
        out     (PORT_FROM_68K), a
nmi_done:
        pop     hl
        pop     bc
        pop     af
        retn

        .area   CODE

z80_cold_boot:
        im      1
        ld      sp, #0xFFFC
        ld      hl, #0xFE18
        ld      (RAM_WAIT_STUB), hl
        jp      driver_main

cmd_01_slot_switch:
        di
        xor     a
        out     (PORT_TO_68K), a
        out     (PORT_FROM_68K), a
        call    ym_silence_all
        ld      hl, #0xFE18
        ld      (RAM_WAIT_STUB), hl
        ld      hl, #RAM_WAIT_STUB
        ld      sp, hl
        push    hl
        ld      a, #0x01
        out     (PORT_TO_68K), a
        retn

cmd_03_soft_reset:
        di
        xor     a
        out     (PORT_FROM_68K), a
        ld      sp, #0xFFFC
        ld      hl, #driver_main
        push    hl
        retn

ym_write_a:
        ld      a, b
        out     (PORT_YM2610_A_ADDR), a
        nop
        nop
        ld      a, c
        out     (PORT_YM2610_A_VALUE), a
        push    bc
        ld      b, #10
1$:     djnz    1$
        pop     bc
        ret

ym_write_b:
        ld      a, b
        out     (PORT_YM2610_B_ADDR), a
        nop
        nop
        ld      a, c
        out     (PORT_YM2610_B_VALUE), a
        push    bc
        ld      b, #10
1$:     djnz    1$
        pop     bc
        ret

ym_silence_all:
        ld      bc, #0x00BF
        call    ym_write_b
        ld      bc, #0x1001
        call    ym_write_a
        ld      bc, #0x2801
        call    ym_write_a
        ld      bc, #0x2802
        call    ym_write_a
        ld      bc, #0x2805
        call    ym_write_a
        ld      bc, #0x2806
        call    ym_write_a
        ld      bc, #0x0800
        call    ym_write_a
        ld      bc, #0x0900
        call    ym_write_a
        ld      bc, #0x0A00
        call    ym_write_a
        ld      bc, #0x073F
        jp      ym_write_a

ym_init_instruments:
        call    ym_silence_all
        ld      bc, #0x013F             ; ADPCM-A master vol max
        call    ym_write_b
        ld      bc, #0x071C             ; SSG Tone A+B, Noise C
        call    ym_write_a
        ld      bc, #0x060E             ; SSG Noise period
        call    ym_write_a
        ld      hl, #fm1_bass_patch
        ld      d, #22
1$:     ld      b, (hl)
        inc     hl
        ld      c, (hl)
        inc     hl
        call    ym_write_a
        dec     d
        jr      nz, 1$
        ld      bc, #0x26C4             ; Timer B ~60 Hz
        call    ym_write_a
        ld      bc, #0x272A
        jp      ym_write_a

fm1_bass_patch:
        .db 0x31,0x02, 0x35,0x01, 0x39,0x02, 0x3D,0x01, 0x41,0x1C, 0x45,0x22, 0x49,0x18, 0x4D,0x0A
        .db 0x51,0x1F, 0x55,0x1F, 0x59,0x1F, 0x5D,0x1F, 0x61,0x0E, 0x65,0x0C, 0x69,0x0E, 0x6D,0x0A
        .db 0x71,0x04, 0x75,0x04, 0x79,0x04, 0x7D,0x03, 0x81,0x4A, 0x85,0x4A, 0x89,0x4A, 0x8D,0x2B
        .db 0xB1,0x32, 0xB5,0xC0

driver_main:
        in      a, (PORT_BANK_WINDOW_0)
        in      a, (PORT_BANK_WINDOW_1)
        in      a, (PORT_BANK_WINDOW_2)
        in      a, (PORT_BANK_WINDOW_3)
        xor     a
        ld      (FIFO_WR), a
        ld      (FIFO_RD), a
        ld      (BGM_MODE), a
        ld      (BGM_TICK), a
        ld      (BGM_STEP), a
        ld      a, #7
        ld      (BGM_TEMPO), a
        call    ym_init_instruments
        xor     a
        out     (PORT_ENABLE_NMI), a
        ld      a, #0x03
        out     (PORT_TO_68K), a

main_loop:
        ld      a, (FIFO_RD)
        ld      b, a
        ld      a, (FIFO_WR)
        cp      b
        jr      z, check_timer
        ld      l, b
        ld      h, #0xF8
        ld      e, (hl)
        ld      a, b
        inc     a
        and     #0x0F
        ld      (FIFO_RD), a
        call    dispatch_cmd
        jr      main_loop

check_timer:
        in      a, (PORT_YM2610_STATUS)
        and     #0x02
        jr      z, main_loop
        ld      bc, #0x272A
        call    ym_write_a
        call    bgm_tick_60hz
        jr      main_loop

dispatch_cmd:
        ld      a, e
        cp      #0x10
        ret     c
        cp      #0x15
        jr      c, set_bgm_cmd
        cp      #0x20
        ret     c
        cp      #0x28
        ret     nc
        sub     #0x20
        ld      l, a
        ld      h, #0
        ld      d, h
        ld      e, l
        add     hl, hl
        add     hl, de
        add     hl, hl
        ld      de, #sfx_table
        add     hl, de
        jp      play_adpcm_a

set_bgm_cmd:
        sub     #0x10
        ld      (BGM_MODE), a
        ld      e, a
        xor     a
        ld      (BGM_TICK), a
        ld      (BGM_STEP), a
        ld      a, e
        or      a
        jp      z, ym_init_instruments
        ld      b, #9
        cp      #1
        jr      z, 1$
        ld      b, #7
        cp      #2
        jr      z, 1$
        ld      b, #5
        cp      #3
        jr      z, 1$
        ld      b, #6
1$:     ld      a, b
        ld      (BGM_TEMPO), a
        ret

play_adpcm_a:
        ld      e, (hl)
        inc     hl
        ld      d, (hl)
        inc     hl
        ld      a, #0x08
        add     a, e
        ld      b, a
        ld      c, #0xDD
        call    ym_write_b
        ld      a, #0x10
        add     a, e
        ld      b, a
        ld      c, (hl)
        inc     hl
        call    ym_write_b
        ld      a, #0x18
        add     a, e
        ld      b, a
        ld      c, (hl)
        inc     hl
        call    ym_write_b
        ld      a, #0x20
        add     a, e
        ld      b, a
        ld      c, (hl)
        inc     hl
        call    ym_write_b
        ld      a, #0x28
        add     a, e
        ld      b, a
        ld      c, (hl)
        call    ym_write_b
        ld      b, #0x00
        ld      c, d
        jp      ym_write_b

sfx_table:
        .db SFX_SHOT_M16_CH,       SFX_SHOT_M16_BIT,       SFX_SHOT_M16_START_LSB,       SFX_SHOT_M16_START_MSB,       SFX_SHOT_M16_STOP_LSB,       SFX_SHOT_M16_STOP_MSB
        .db SFX_SHOT_HEAVY_CH,     SFX_SHOT_HEAVY_BIT,     SFX_SHOT_HEAVY_START_LSB,     SFX_SHOT_HEAVY_START_MSB,     SFX_SHOT_HEAVY_STOP_LSB,     SFX_SHOT_HEAVY_STOP_MSB
        .db SFX_PREDATOR_CLICK_CH, SFX_PREDATOR_CLICK_BIT, SFX_PREDATOR_CLICK_START_LSB, SFX_PREDATOR_CLICK_START_MSB, SFX_PREDATOR_CLICK_STOP_LSB, SFX_PREDATOR_CLICK_STOP_MSB
        .db SFX_LASER_LOCK_CH,     SFX_LASER_LOCK_BIT,     SFX_LASER_LOCK_START_LSB,     SFX_LASER_LOCK_START_MSB,     SFX_LASER_LOCK_STOP_LSB,     SFX_LASER_LOCK_STOP_MSB
        .db SFX_MUD_SWITCH_CH,     SFX_MUD_SWITCH_BIT,     SFX_MUD_SWITCH_START_LSB,     SFX_MUD_SWITCH_START_MSB,     SFX_MUD_SWITCH_STOP_LSB,     SFX_MUD_SWITCH_STOP_MSB
        .db SFX_LOG_EXPLODE_CH,    SFX_LOG_EXPLODE_BIT,    SFX_LOG_EXPLODE_START_LSB,    SFX_LOG_EXPLODE_START_MSB,    SFX_LOG_EXPLODE_STOP_LSB,    SFX_LOG_EXPLODE_STOP_MSB
        .db SFX_CHOPPER_SIREN_CH,  SFX_CHOPPER_SIREN_BIT,  SFX_CHOPPER_SIREN_START_LSB,  SFX_CHOPPER_SIREN_START_MSB,  SFX_CHOPPER_SIREN_STOP_LSB,  SFX_CHOPPER_SIREN_STOP_MSB
        .db SFX_UI_BLIP_CH,        SFX_UI_BLIP_BIT,        SFX_UI_BLIP_START_LSB,        SFX_UI_BLIP_START_MSB,        SFX_UI_BLIP_STOP_LSB,        SFX_UI_BLIP_STOP_MSB

bgm_tick_60hz:
        ld      a, (BGM_MODE)
        or      a
        ret     z
        ld      a, (BGM_TICK)
        inc     a
        ld      (BGM_TICK), a
        ld      hl, #BGM_TEMPO
        cp      (hl)
        jr      nc, bgm_advance_step
        cp      #3
        ret     nz
        ld      bc, #0x2801
        call    ym_write_a
        ld      bc, #0x0A02
        jp      ym_write_a

bgm_advance_step:
        xor     a
        ld      (BGM_TICK), a
        ld      a, (BGM_STEP)
        and     #0x0F
        ld      e, a
        inc     a
        and     #0x0F
        ld      (BGM_STEP), a
        ld      a, (BGM_MODE)
        dec     a
        and     #0x03
        rlca
        rlca
        rlca
        rlca
        add     a, e
        ld      c, a
        ld      b, #0
        ld      hl, #bgm_bass_lsb
        add     hl, bc
        ld      d, (hl)
        ld      hl, #bgm_bass_msb
        add     hl, bc
        ld      a, (hl)
        or      a
        jr      z, skip_fm_bass
        push    bc
        ld      b, #0xA5
        ld      c, a
        call    ym_write_a
        ld      b, #0xA1
        ld      c, d
        call    ym_write_a
        ld      bc, #0x28F1
        call    ym_write_a
        pop     bc
skip_fm_bass:
        ld      hl, #bgm_arp_fine
        add     hl, bc
        ld      a, (hl)
        push    bc
        ld      b, #0x00
        ld      c, a
        call    ym_write_a
        ld      bc, #0x0101
        call    ym_write_a
        ld      bc, #0x080A
        call    ym_write_a
        pop     bc
        ld      a, e
        and     #0x03
        ld      c, #0x0B
        jr      z, 2$
        ld      c, #0x05
2$:     ld      b, #0x0A
        jp      ym_write_a

bgm_bass_msb:
        .db 0x12,0x00,0x12,0x12, 0x13,0x00,0x12,0x00, 0x11,0x00,0x11,0x12, 0x12,0x00,0x13,0x12
        .db 0x12,0x12,0x00,0x12, 0x13,0x12,0x00,0x14, 0x12,0x12,0x00,0x12, 0x14,0x13,0x12,0x00
        .db 0x13,0x13,0x13,0x14, 0x13,0x13,0x14,0x15, 0x13,0x13,0x13,0x14, 0x15,0x14,0x13,0x14
        .db 0x13,0x00,0x14,0x00, 0x15,0x00,0x16,0x16, 0x15,0x00,0x16,0x00, 0x1A,0x1A,0x00,0x00
bgm_bass_lsb:
        .db 0x84,0x00,0x84,0x84, 0x08,0x00,0x84,0x00, 0xE2,0x00,0xE2,0x84, 0x84,0x00,0x08,0x60
        .db 0x84,0x84,0x00,0x9C, 0x08,0x84,0x00,0x44, 0x84,0x84,0x00,0x9C, 0x44,0x20,0x84,0x00
        .db 0x20,0x20,0x20,0x38, 0x20,0x20,0x58,0x84, 0x20,0x20,0x20,0x38, 0x84,0x58,0x38,0x20
        .db 0x20,0x00,0x44,0x00, 0x84,0x00,0xD6,0xD6, 0x84,0x00,0xD6,0x00, 0x40,0x40,0x00,0x00
bgm_arp_fine:
        .db 0xAE,0x92,0x74,0x92, 0xAE,0x82,0x6E,0x82, 0xB8,0x9A,0x7C,0x9A, 0xAE,0x92,0x6E,0x74
        .db 0x92,0x74,0x6E,0x92, 0x82,0x6E,0x5C,0x74, 0x92,0x74,0x6E,0x92, 0x5C,0x68,0x74,0x82
        .db 0x68,0x62,0x58,0x62, 0x68,0x58,0x4E,0x58, 0x68,0x62,0x58,0x4E, 0x46,0x4E,0x58,0x62
        .db 0x82,0x68,0x58,0x41, 0x68,0x58,0x41,0x34, 0x58,0x41,0x34,0x2C, 0x41,0x34,0x41,0x34
