;;; ============================================================================
;;; z80_driver.s — Pilote Audio Neo Geo CD Z80 / YM2610 (NMI FIFO + SFX + BGM)
;;; HUNTER PREDATOR — SNK Neo Geo CD / CDZ (7 Thèmes YM2610 + 8 SFX ADPCM-A)
;;; ============================================================================

        .module hunter_z80
        .include "neogeo_z80.inc"
        .include "vrom_sfx.inc"

        .equ    FIFO_BUF,       0xF800  ; Anneau FIFO 16 octets (68000 -> Z80)
        .equ    FIFO_WR,        0xF810
        .equ    FIFO_RD,        0xF811
        .equ    BGM_ID,         0xF812  ; 0=stop, 1..7=thèmes YM2610
        .equ    SUB_TICK,       0xF813  ; 0..5 (6 sous-ticks Timer B / double-croche)
        .equ    STAC_MSK,       0xF814  ; Masque Key-Off staccato FM1..FM4
        .equ    SSG_VOL,        0xF815  ; Enveloppe arpège SSG A/B
        .equ    SSG_N1,         0xF816  ; Note arpège 1 SSG A
        .equ    SSG_N2,         0xF817  ; Note arpège 2 SSG A / harmonie SSG B
        .equ    CUR_STEP,       0xF818  ; u16 pas courant
        .equ    SONG_LEN,       0xF81A  ; u16 nombre total de pas
        .equ    SONG_BASE,      0xF81C  ; u16 adresse début partition
        .equ    STEP_PTR,       0xF81E  ; u16 pointeur courant (7 octets/pas)
        .equ    SAVED_STEP,     0xF820  ; 8 * u16 pas sauvegardés (reprise Pause/Roulette)
        .equ    TMP_PORT,       0xF830  ; 0=Port A, 1=Port B
        .equ    TMP_KEYID,      0xF831  ; Canal $28 (1, 2, 5, 6)
        .equ    TMP_CHOFF,      0xF832  ; Offset canal FM (1 ou 2)
        .equ    TMP_STBIT,      0xF833  ; Bit staccato (1, 2, 4, 8)
        .equ    RAM_WAIT_STUB,  0xFFFE  ; Stub BIOS `jr .` (0xFE18)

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

ym_write_p:
        ld      a, (TMP_PORT)
        or      a
        jr      nz, ym_write_b
ym_write_a:
        ld      a, b
        out     (PORT_YM2610_A_ADDR), a
        nop
        nop
        nop
        ld      a, c
        out     (PORT_YM2610_A_VALUE), a
        push    bc
        ld      b, #9
1$:     djnz    1$
        pop     bc
        ret

ym_write_b:
        ld      a, b
        out     (PORT_YM2610_B_ADDR), a
        nop
        nop
        nop
        ld      a, c
        out     (PORT_YM2610_B_VALUE), a
        push    bc
        ld      b, #9
1$:     djnz    1$
        pop     bc
        ret

ym_silence_bgm:
        ld      bc, #0x00B0             ; Coupe uniquement ADPCM-A Ch 4 & 5 (préserve SFX Ch 0..3)
        call    ym_write_b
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
        jp      ym_write_a

ym_silence_all:
        call    ym_silence_bgm
        ld      bc, #0x00BF             ; Coupe tous les canaux ADPCM-A 0..5
        call    ym_write_b
        ld      bc, #0x1001             ; Reset ADPCM-B
        call    ym_write_a
        ld      bc, #0x0738             ; SSG Tone A+B+C activés, Noise coupé
        jp      ym_write_a

ym_hw_init:
        call    ym_silence_all
        ld      bc, #0x013F             ; Volume maître ADPCM-A max (0x3F)
        call    ym_write_b
        ld      bc, #0x2209             ; LFO FM activé (~4 Hz vibrato arcade)
        call    ym_write_a
        ld      bc, #0x0738             ; SSG Tone A+B+C
        call    ym_write_a
        ld      bc, #0x26BE             ; Timer B par défaut
        call    ym_write_a
        ld      bc, #0x272A             ; Load + Enable + Reset Timer B
        jp      ym_write_a

driver_main:
        in      a, (PORT_BANK_WINDOW_0)
        in      a, (PORT_BANK_WINDOW_1)
        in      a, (PORT_BANK_WINDOW_2)
        in      a, (PORT_BANK_WINDOW_3)
        ld      hl, #FIFO_WR
        ld      b, #0x24
        xor     a
1$:     ld      (hl), a
        inc     hl
        djnz    1$
        call    ym_hw_init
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
        call    bgm_on_timer_b
        jr      main_loop

dispatch_cmd:
        ld      a, e
        cp      #0x10
        ret     c
        jr      nz, 1$
        xor     a
        ld      (BGM_ID), a
        jp      ym_silence_bgm
1$:     cp      #0x18
        jr      nc, 2$
        sub     #0x10                   ; 0x11..0x17 => Démarrage thème 1..7 au pas 0
        ld      d, #0
        jp      bgm_load_song
2$:     cp      #0x19
        jr      c, 3$
        cp      #0x20
        jr      nc, 3$
        sub     #0x18                   ; 0x19..0x1F => Reprise thème 1..7 (Pause/Roulette)
        ld      d, #1
        jp      bgm_load_song
3$:     cp      #0x20
        ret     c
        cp      #0x28
        ret     nc
        sub     #0x20                   ; 0x20..0x27 => 8 SFX gameplay sur ADPCM-A Ch 0..3
        ld      hl, #sfx_table
        jp      play_adpcm_indexed

;;; Charge un patch FM 4-opérateurs (26 octets) : A = patch_id, TMP_PORT, TMP_CHOFF
ym_load_patch:
        ld      l, a
        ld      h, #0
        add     hl, hl
        ld      e, l
        ld      d, h
        add     hl, hl
        add     hl, hl
        ld      c, l
        ld      b, h
        add     hl, hl
        add     hl, bc
        add     hl, de
        ld      de, #fm_patch_table
        add     hl, de
        ld      a, (TMP_CHOFF)
        add     a, #0x30
        ld      b, a
        ld      d, #24
1$:     ld      c, (hl)
        inc     hl
        call    ym_write_p
        ld      a, b
        add     a, #4
        ld      b, a
        dec     d
        jr      nz, 1$
        ld      c, #0x00
        ld      d, #4
2$:     call    ym_write_p
        ld      a, b
        add     a, #4
        ld      b, a
        dec     d
        jr      nz, 2$
        ld      a, b
        add     a, #0x10
        ld      b, a
        ld      c, (hl)
        inc     hl
        call    ym_write_p
        ld      a, b
        add     a, #4
        ld      b, a
        ld      c, (hl)
        jp      ym_write_p

;;; Déclenche un échantillon ADPCM-A (table de 7 octets : ch, bit, vol, s_lo, s_hi, e_lo, e_hi)
play_adpcm_indexed:
        ld      c, a
        ld      b, #0
        push    hl
        ld      l, c
        ld      h, b
        add     hl, hl
        add     hl, hl
        add     hl, hl
        or      a
        sbc     hl, bc                  ; * 7
        pop     de
        add     hl, de
        ld      e, (hl)                 ; canal 0..5
        inc     hl
        ld      d, (hl)                 ; masque bit (1 << ch)
        inc     hl
        ld      a, #0x08
        add     a, e
        ld      b, a
        ld      c, (hl)                 ; pan L+R | volume
        inc     hl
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
        .db SFX_SHOT_M16_CH,       SFX_SHOT_M16_BIT,       0xDF, SFX_SHOT_M16_START_LSB,       SFX_SHOT_M16_START_MSB,       SFX_SHOT_M16_STOP_LSB,       SFX_SHOT_M16_STOP_MSB
        .db SFX_SHOT_HEAVY_CH,     SFX_SHOT_HEAVY_BIT,     0xDF, SFX_SHOT_HEAVY_START_LSB,     SFX_SHOT_HEAVY_START_MSB,     SFX_SHOT_HEAVY_STOP_LSB,     SFX_SHOT_HEAVY_STOP_MSB
        .db SFX_PREDATOR_CLICK_CH, SFX_PREDATOR_CLICK_BIT, 0xDF, SFX_PREDATOR_CLICK_START_LSB, SFX_PREDATOR_CLICK_START_MSB, SFX_PREDATOR_CLICK_STOP_LSB, SFX_PREDATOR_CLICK_STOP_MSB
        .db SFX_LASER_LOCK_CH,     SFX_LASER_LOCK_BIT,     0xDF, SFX_LASER_LOCK_START_LSB,     SFX_LASER_LOCK_START_MSB,     SFX_LASER_LOCK_STOP_LSB,     SFX_LASER_LOCK_STOP_MSB
        .db SFX_MUD_SWITCH_CH,     SFX_MUD_SWITCH_BIT,     0xDF, SFX_MUD_SWITCH_START_LSB,     SFX_MUD_SWITCH_START_MSB,     SFX_MUD_SWITCH_STOP_LSB,     SFX_MUD_SWITCH_STOP_MSB
        .db SFX_LOG_EXPLODE_CH,    SFX_LOG_EXPLODE_BIT,    0xDF, SFX_LOG_EXPLODE_START_LSB,    SFX_LOG_EXPLODE_START_MSB,    SFX_LOG_EXPLODE_STOP_LSB,    SFX_LOG_EXPLODE_STOP_MSB
        .db SFX_CHOPPER_SIREN_CH,  SFX_CHOPPER_SIREN_BIT,  0xDF, SFX_CHOPPER_SIREN_START_LSB,  SFX_CHOPPER_SIREN_START_MSB,  SFX_CHOPPER_SIREN_STOP_LSB,  SFX_CHOPPER_SIREN_STOP_MSB
        .db SFX_UI_BLIP_CH,        SFX_UI_BLIP_BIT,        0xDF, SFX_UI_BLIP_START_LSB,        SFX_UI_BLIP_START_MSB,        SFX_UI_BLIP_STOP_LSB,        SFX_UI_BLIP_STOP_MSB

        .include "z80_bgm_seq.inc"
        .include "ym2610_bgm_data.inc"
