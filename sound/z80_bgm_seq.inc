;;; ============================================================================
;;; z80_bgm_seq.inc — Moteur de Séquence Musicale YM2610 8 Voies (4 FM + 2 SSG + 2 Batterie)
;;; HUNTER PREDATOR — SNK Neo Geo CD / CDZ (Inclus par sound/z80_driver.s)
;;; ============================================================================

;;; Charge et lance le thème A (1..7), D = 0 (début) ou 1 (reprise SAVED_STEP)
bgm_load_song:
        push    af
        push    de
        call    ym_silence_bgm
        ld      bc, #0x0738
        call    ym_write_a
        ld      bc, #0x2209
        call    ym_write_a
        pop     de
        pop     af
        ld      (BGM_ID), a
        ld      c, a
        xor     a
        ld      (SUB_TICK), a
        ld      (STAC_MSK), a
        ld      (SSG_VOL), a
        ld      a, c
        dec     a
        ld      l, a
        ld      h, #0
        add     hl, hl                  ; * 2
        ld      c, l
        ld      b, h
        add     hl, hl                  ; * 4
        add     hl, hl                  ; * 8
        add     hl, bc                  ; * 10
        push    de
        ld      de, #bgm_song_table
        add     hl, de
        ld      c, (hl)                 ; CLKB Timer B
        inc     hl
        ld      b, #0x26
        call    ym_write_a
        ld      bc, #0x272A
        call    ym_write_a
        ld      a, (hl)
        inc     hl
        ld      (SONG_LEN), a
        ld      a, (hl)
        inc     hl
        ld      (SONG_LEN + 1), a
        ; Patch FM1 (Port A, ch 1), FM2 (Port A, ch 2), FM3 (Port B, ch 1), FM4 (Port B, ch 2)
        xor     a
        ld      (TMP_PORT), a
        inc     a
        ld      (TMP_CHOFF), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    ym_load_patch
        pop     hl
        ld      a, #2
        ld      (TMP_CHOFF), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    ym_load_patch
        pop     hl
        ld      a, #1
        ld      (TMP_PORT), a
        ld      (TMP_CHOFF), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    ym_load_patch
        pop     hl
        ld      a, #2
        ld      (TMP_CHOFF), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    ym_load_patch
        pop     hl
        inc     hl                      ; octet alignement
        ld      e, (hl)
        inc     hl
        ld      d, (hl)
        ld      (SONG_BASE), de
        pop     bc                      ; B = resume_flag
        ld      a, (BGM_ID)
        add     a, a
        ld      l, a
        ld      h, #0
        ld      de, #SAVED_STEP
        add     hl, de
        ld      a, b
        or      a
        jr      nz, 1$
        xor     a
        ld      (hl), a
        inc     hl
        ld      (hl), a
        ld      hl, #0
        jr      2$
1$:     ld      e, (hl)
        inc     hl
        ld      d, (hl)
        ld      hl, (SONG_LEN)
        or      a
        sbc     hl, de
        jr      z, 3$
        jr      nc, 4$
3$:     ld      de, #0
4$:     ex      de, hl
2$:     ld      (CUR_STEP), hl
        ld      e, l
        ld      d, h
        add     hl, hl
        add     hl, hl
        add     hl, hl
        or      a
        sbc     hl, de                  ; HL = CUR_STEP * 7
        ld      de, (SONG_BASE)
        add     hl, de
        ld      (STEP_PTR), hl
        jp      bgm_trigger_step

drum_low_table:
        .db SFX_DRM_KICK_CH,  SFX_DRM_KICK_BIT,  0xDA, SFX_DRM_KICK_START_LSB,  SFX_DRM_KICK_START_MSB,  SFX_DRM_KICK_STOP_LSB,  SFX_DRM_KICK_STOP_MSB
        .db SFX_DRM_TOM_CH,   SFX_DRM_TOM_BIT,   0xD8, SFX_DRM_TOM_START_LSB,   SFX_DRM_TOM_START_MSB,   SFX_DRM_TOM_STOP_LSB,   SFX_DRM_TOM_STOP_MSB

drum_high_table:
        .db SFX_DRM_SNARE_CH, SFX_DRM_SNARE_BIT, 0xD8, SFX_DRM_SNARE_START_LSB, SFX_DRM_SNARE_START_MSB, SFX_DRM_SNARE_STOP_LSB, SFX_DRM_SNARE_STOP_MSB
        .db SFX_DRM_CHH_CH,   SFX_DRM_CHH_BIT,   0xD1, SFX_DRM_CHH_START_LSB,   SFX_DRM_CHH_START_MSB,   SFX_DRM_CHH_STOP_LSB,   SFX_DRM_CHH_STOP_MSB
        .db SFX_DRM_OHH_CH,   SFX_DRM_OHH_BIT,   0xD4, SFX_DRM_OHH_START_LSB,   SFX_DRM_OHH_START_MSB,   SFX_DRM_OHH_STOP_LSB,   SFX_DRM_OHH_STOP_MSB
        .db SFX_DRM_CRASH_CH, SFX_DRM_CRASH_BIT, 0xD9, SFX_DRM_CRASH_START_LSB, SFX_DRM_CRASH_START_MSB, SFX_DRM_CRASH_STOP_LSB, SFX_DRM_CRASH_STOP_MSB

ssg_set_tone_a:
        ld      e, a
        ld      d, #0
        ld      hl, #ssg_per_lsb
        add     hl, de
        ld      b, #0x00
        ld      c, (hl)
        call    ym_write_a
        ld      hl, #ssg_per_msb
        add     hl, de
        ld      b, #0x01
        ld      c, (hl)
        jp      ym_write_a

fm_trigger_note:
        or      a
        jr      nz, 1$
        ld      b, #0x28
        ld      a, (TMP_KEYID)
        ld      c, a
        jp      ym_write_a
1$:     cp      #0x7F
        ret     z
        jp      p, 2$
        and     #0x7F
        ld      e, a
        ld      a, (STAC_MSK)
        ld      hl, #TMP_STBIT
        or      (hl)
        ld      (STAC_MSK), a
        ld      a, e
2$:     cp      #73
        ret     nc
        ld      e, a
        ld      d, #0
        ld      b, #0x28
        ld      a, (TMP_KEYID)
        ld      c, a
        call    ym_write_a
        ld      hl, #fm_fnum_msb
        add     hl, de
        ld      c, (hl)
        ld      a, (TMP_CHOFF)
        add     a, #0xA4
        ld      b, a
        call    ym_write_p
        ld      hl, #fm_fnum_lsb
        add     hl, de
        ld      c, (hl)
        ld      a, (TMP_CHOFF)
        add     a, #0xA0
        ld      b, a
        call    ym_write_p
        ld      b, #0x28
        ld      a, (TMP_KEYID)
        or      #0xF0
        ld      c, a
        jp      ym_write_a

bgm_on_timer_b:
        ld      a, (BGM_ID)
        or      a
        ret     z
        ld      a, (SUB_TICK)
        inc     a
        cp      #6
        jr      c, bgm_subtick_fx
        xor     a
        ld      (SUB_TICK), a
        jp      bgm_trigger_step

bgm_subtick_fx:
        ld      (SUB_TICK), a
        ld      e, a
        ld      a, (SSG_VOL)
        or      a
        jr      z, 3$
        bit     0, e
        jr      z, 1$
        cp      #3
        jr      c, 1$
        dec     a
        ld      (SSG_VOL), a
        ld      b, #0x08
        ld      c, a
        call    ym_write_a
1$:     ld      a, (SSG_N2)
        or      a
        jr      z, 3$
        bit     0, e
        jr      nz, 2$
        ld      a, (SSG_N1)
2$:     push    de
        call    ssg_set_tone_a
        pop     de
3$:     ld      a, e
        cp      #4
        ret     nz
        ld      a, (STAC_MSK)
        or      a
        ret     z
        ld      e, a
        xor     a
        ld      (STAC_MSK), a
        bit     0, e
        jr      z, 4$
        ld      bc, #0x2801
        call    ym_write_a
4$:     bit     1, e
        jr      z, 5$
        ld      bc, #0x2802
        call    ym_write_a
5$:     bit     2, e
        jr      z, 6$
        ld      bc, #0x2805
        call    ym_write_a
6$:     bit     3, e
        ret     z
        ld      bc, #0x2806
        jp      ym_write_a

bgm_trigger_step:
        xor     a
        ld      (STAC_MSK), a
        ld      hl, (STEP_PTR)
        xor     a
        ld      (TMP_PORT), a
        inc     a
        ld      (TMP_CHOFF), a
        ld      (TMP_KEYID), a
        ld      (TMP_STBIT), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    fm_trigger_note
        pop     hl
        ld      a, #2
        ld      (TMP_CHOFF), a
        ld      (TMP_KEYID), a
        ld      (TMP_STBIT), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    fm_trigger_note
        pop     hl
        ld      a, #1
        ld      (TMP_PORT), a
        ld      (TMP_CHOFF), a
        ld      a, #5
        ld      (TMP_KEYID), a
        ld      a, #4
        ld      (TMP_STBIT), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    fm_trigger_note
        pop     hl
        ld      a, #2
        ld      (TMP_CHOFF), a
        ld      a, #6
        ld      (TMP_KEYID), a
        ld      a, #8
        ld      (TMP_STBIT), a
        ld      a, (hl)
        inc     hl
        push    hl
        call    fm_trigger_note
        pop     hl
        ld      a, (hl)
        inc     hl
        ld      (SSG_N1), a
        ld      c, (hl)
        inc     hl
        ld      a, c
        ld      (SSG_N2), a
        push    hl
        ld      a, (SSG_N1)
        or      a
        jr      nz, 1$
        ld      (SSG_VOL), a
        ld      bc, #0x0800
        call    ym_write_a
        jr      2$
1$:     call    ssg_set_tone_a
        ld      a, #9
        ld      (SSG_VOL), a
        ld      bc, #0x0809
        call    ym_write_a
2$:     ld      a, (SSG_N2)
        or      a
        jr      nz, 3$
        ld      bc, #0x0900
        call    ym_write_a
        jr      4$
3$:     ld      e, a
        ld      d, #0
        ld      hl, #ssg_per_lsb
        add     hl, de
        ld      b, #0x02
        ld      c, (hl)
        call    ym_write_a
        ld      hl, #ssg_per_msb
        add     hl, de
        ld      b, #0x03
        ld      c, (hl)
        call    ym_write_a
        ld      bc, #0x0907
        call    ym_write_a
4$:     pop     hl
        ld      a, (hl)
        inc     hl
        push    hl
        push    af
        and     #0x0F
        jr      z, 5$
        dec     a
        cp      #2
        jr      nc, 5$
        ld      hl, #drum_low_table
        call    play_adpcm_indexed
5$:     pop     af
        rlca
        rlca
        rlca
        rlca
        and     #0x0F
        jr      z, 6$
        dec     a
        cp      #4
        jr      nc, 6$
        ld      hl, #drum_high_table
        call    play_adpcm_indexed
6$:     pop     hl
        ld      de, (CUR_STEP)
        inc     de
        push    hl
        ld      hl, (SONG_LEN)
        or      a
        sbc     hl, de
        pop     hl
        jr      z, 7$
        jr      nc, 8$
7$:     ld      de, #0
        ld      hl, (SONG_BASE)
8$:     ld      (CUR_STEP), de
        ld      (STEP_PTR), hl
        ld      a, (BGM_ID)
        add     a, a
        ld      l, a
        ld      h, #0
        ld      bc, #SAVED_STEP
        add     hl, bc
        ld      (hl), e
        inc     hl
        ld      (hl), d
        ret
