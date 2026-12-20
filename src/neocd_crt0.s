/*
 * neocd_crt0.s — Native SNK Neo Geo CD / CDZ 68000 Vector Table, Header & BIOS Wrappers
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 *
 * NEO-GRC / NEO-GRC2 CD Interrupt & Register Mapping:
 *   0x54..0x5C (Vectors 21..23) : CD-ROM Decoder & Drive BIOS trampolines (0xC00054..5C)
 *   0x64       (Vector 25 / L1) : LSPC2 Raster Timer IRQ
 *   0x68       (Vector 26 / L2) : Vertical Blank (VBlank) IRQ
 *   0x6C       (Vector 27 / L3) : Pending IRQ3 acknowledge
 *   0x107 = 0x02, 0x13A = 0x0000: Direct BIOSF_CDDACMD ($C0056A) CD-DA audio mode
 */

        .section .text.boot, "ax"
        .global _start
        .global neocd_bios_card
        .global neocd_bios_cddacmd

_start:
        /* 0x000..0x0FF : Motorola 68000 Exception & Interrupt Vector Table */
        .long   0x0010F300              /* 0x00: Initial SSP (below BIOS 0x10F300..0x10FFFF) */
        .long   0x00C00402              /* 0x04: Initial PC (BIOS_INIT_HARDWARE) */
        .long   0x00C00408              /* 0x08: Bus Error */
        .long   0x00C0040E              /* 0x0C: Address Error */
        .long   0x00C00414              /* 0x10: Illegal Instruction */
        .long   0x00C0041A              /* 0x14: Zero Divide */
        .long   0x00C0041A              /* 0x18: CHK */
        .long   0x00C0041A              /* 0x1C: TRAPV */
        .long   0x00C0041A              /* 0x20: Privilege Violation */
        .long   0x00C00420              /* 0x24: Trace */
        .long   0x00C00426              /* 0x28: Line 1010 Emulator */
        .long   0x00C00426              /* 0x2C: Line 1111 Emulator */
        .fill   3, 4, 0xFFFFFFFF        /* 0x30..0x3B: Reserved */
        .long   0x00C0042C              /* 0x3C: Uninitialized Interrupt */
        .fill   5, 4, 0xFFFFFFFF        /* 0x40..0x53: Reserved */
        .long   neocd_drive_irq21       /* 0x54: Vector 21 - CD-ROM Data Ready trampoline */
        .long   neocd_drive_irq22       /* 0x58: Vector 22 - CD-ROM Data Transfer trampoline */
        .long   neocd_drive_irq23       /* 0x5C: Vector 23 - CD-ROM Subcode/Status trampoline */
        .long   0x00C00432              /* 0x60: Vector 24 - Spurious Interrupt */
        .long   neocd_irq_timer         /* 0x64: Vector 25 - Level 1 (NEO-GRC Timer IRQ) */
        .long   neocd_irq_vblank        /* 0x68: Vector 26 - Level 2 (NEO-GRC VBlank IRQ) */
        .long   neocd_irq_lvl3          /* 0x6C: Vector 27 - Level 3 IRQ */
        .long   neocd_irq_unused, neocd_irq_unused, neocd_irq_unused, neocd_irq_unused /* 0x70..0x7F */
        .fill   32, 4, 0xFFFFFFFF       /* 0x80..0xFF: TRAP / Reserved */

        /* 0x100..0x1FF : Official SNK Neo Geo CD 68000 Program Header */
        .org    0x0100
        .ascii  "NEO-GEO"               /* 0x100..0x106: Recognition magic (big-endian) */
        .byte   0x02                    /* 0x107: CDDA flag = 0x02 (Direct BIOSF_CDDACMD) */
        .word   0x0202                  /* 0x108: BCD NGH ID (> 0) */
        .long   __program_end           /* 0x10A: Program size in bytes */
        .long   0x00100000              /* 0x10E: Valid Work-Backup RAM block pointer */
        .word   0x0020                  /* 0x112: Non-zero Work-Backup block size (32 B) */
        .byte   0x02                    /* 0x114: Eyecatcher = 2 (Skip BIOS Eyecatcher) */
        .byte   0x00                    /* 0x115: Eyecatcher bank */
        .long   dip_jp_rom              /* 0x116: Japanese Soft-DIP table pointer */
        .long   dip_us_rom              /* 0x11A: USA Soft-DIP table pointer */
        .long   dip_eu_rom              /* 0x11E: Europe Soft-DIP table pointer */

        /* 0x122..0x139 : Mandatory 6-byte JMP entry points (4E F9 xx xx xx xx) */
        jmp     neocd_user_entry.l      /* 0x122: USER */
        jmp     neocd_player_start.l    /* 0x128: PLAYER_START */
        jmp     neocd_demo_end.l        /* 0x12E: DEMO_END */
        jmp     neocd_coin_sound.l      /* 0x134: COIN_SOUND */

        .word   0x0000                  /* 0x13A: Z80 CDDA command offset (0x0000 = direct BIOS) */
        .fill   70, 1, 0xFF             /* 0x13C..0x181: Header padding */

        .org    0x0182
        .long   snk_security_code       /* 0x182: Pointer to mandatory SNK Security Code */

snk_security_code:                      /* 0x186..0x1FF: Verbatim 61-word SNK SCODE */
        .word   0x7600, 0x4a6d, 0x0a14, 0x6600, 0x003c, 0x206d, 0x0a04, 0x3e2d
        .word   0x0a08, 0x13c0, 0x0030, 0x0001, 0x3210, 0x0c01, 0x00ff, 0x671a
        .word   0x3028, 0x0002, 0xb02d, 0x0ace, 0x6610, 0x3028, 0x0004, 0xb02d
        .word   0x0acf, 0x6606, 0xb22d, 0x0ad0, 0x6708, 0x5088, 0x51cf, 0xffd4
        .word   0x3607, 0x4e75, 0x206d, 0x0a04, 0x3e2d, 0x0a08, 0x3210, 0xe049
        .word   0x0c01, 0x00ff, 0x671a, 0x3010, 0xb02d, 0x0ace, 0x6612, 0x3028
        .word   0x0002, 0xe048, 0xb02d, 0x0acf, 0x6606, 0xb22d, 0x0ad0, 0x6708
        .word   0x5888, 0x51cf, 0xffd8, 0x3607, 0x4e75

        /* Universal CD-ROM Drive IRQ Trampolines (placed at 0x200 in sector 0) */
neocd_drive_irq21:
        tst.l   0x00C00054.l
        beq.s   neocd_drive_ack_fallback
        move.l  0x00C00054.l, -(%sp)
        rts

neocd_drive_irq22:
        tst.l   0x00C00058.l
        beq.s   neocd_drive_ack_fallback
        move.l  0x00C00058.l, -(%sp)
        rts

neocd_drive_irq23:
        tst.l   0x00C0005C.l
        beq.s   neocd_drive_ack_fallback
        move.l  0x00C0005C.l, -(%sp)
        rts

neocd_drive_ack_fallback:
        move.b  #0x38, 0x00FF000F
        rte

        /* NEO-GRC Interrupt Handlers (0x68 = VBlank, 0x64 = Timer, 0x6C = L3) */
neocd_irq_vblank:
        btst    #7, 0x0010FD80
        bne.s   1f
        jmp     0x00C00438.l
1:      move.w  #4, 0x003C000C
        move.b  %d0, 0x00300001
        movem.l %d0-%d7/%a0-%a6, -(%sp)
        jsr     rom_callback_VBlank.l
        jsr     0x00C0044A.l            /* BIOSF_SYSTEM_IO: joypad & CD-DA state machine */
        movem.l (%sp)+, %d0-%d7/%a0-%a6
        rte

neocd_irq_timer:
        move.w  #2, 0x003C000C
        move.b  %d0, 0x00300001
        rte

neocd_irq_lvl3:
        move.w  #1, 0x003C000C
        move.b  %d0, 0x00300001
        rte

neocd_irq_unused:
        move.b  %d0, 0x00300001
        rte

        /* USER Entry Point (0x122) & C Runtime Initialization */
neocd_user_entry:
        move.b  %d0, 0x00300001
        cmpi.b  #2, 0x0010FDAE
        bcc.s   neocd_boot_game

        clr.b   0x0010FDAF
        lea     0x00100000.l, %a0
        moveq   #7, %d0
1:      clr.l   (%a0)+
        dbf     %d0, 1b
        move.b  %d0, 0x00300001
        jmp     0x00C00444.l

neocd_boot_game:
        move.w  #0x2700, %sr
        lea     0x0010F300.l, %sp
        move.b  %d0, 0x00300001

        move.b  #0, 0x003A0013          /* REG_SWPROM: DRAM vectors */
        move.b  #0xFF, 0x00FF016D       /* NEO-GRC DRAM vector select */
        move.b  #0, 0x003A0001          /* REG_NOSHADOW */
        move.b  #0, 0x003A000F          /* REG_PALBANK0 */
        move.b  #1, 0x003A001B          /* REG_CRTFIX: HUNTER.FIX DRAM */

        move.b  #0, 0x00FF0141          /* REG_UPUNMAPSPR */
        move.b  #0, 0x00FF0143          /* REG_UPUNMAPPCM */
        move.b  #0, 0x00FF0147          /* REG_UPUNMAPZ80 */
        move.b  #0, 0x00FF0149          /* REG_UPUNMAPFIX */
        move.b  #0, 0x00FF0111          /* REG_DISBLSPR = 0 */
        move.b  #0, 0x00FF0115          /* REG_DISBLFIX = 0 */
        move.b  #1, 0x00FF0119          /* REG_ENVIDEO  = 1 */

        move.w  #7, 0x003C000C
        move.b  #0x38, 0x00FF000F
        move.b  %d0, 0x00300001

        lea     __bss_ram_start.l, %a0
        lea     __bss_ram_end.l, %a1
        bra.s   3f
2:      clr.l   (%a0)+
3:      cmpa.l  %a1, %a0
        blo.s   2b
        move.b  %d0, 0x00300001

        lea     __data_rom_start.l, %a0
        lea     __data_ram_start.l, %a1
        lea     __data_ram_end.l, %a2
        bra.s   5f
4:      move.l  (%a0)+, (%a1)+
5:      cmpa.l  %a2, %a1
        blo.s   4b
        move.b  %d0, 0x00300001

        ori.b   #0x80, 0x0010FD80
        move.b  #2, 0x0010FDAF
        move.b  #1, 0x0010FEC5
        move.w  #0x2000, %sr

        jsr     main.l
        jmp     0x00C00444.l

neocd_player_start:
        move.b  %d0, 0x00300001
        clr.b   0x0010FDB4
        rts

neocd_demo_end:
neocd_coin_sound:
        move.b  %d0, 0x00300001
        rts

        /* Safe C-callable wrapper for BIOSF_CRDACCESS / CARD ($C00468) */
neocd_bios_card:
        move.b  %d0, 0x00300001
        movem.l %d2-%d7/%a2-%a6, -(%sp)
        jsr     0x00C00468.l
        movem.l (%sp)+, %d2-%d7/%a2-%a6
        move.b  %d0, 0x00300001
        rts

        /* Safe C-callable wrapper for Neo Geo CD BIOSF_CDDACMD ($C0056A) */
neocd_bios_cddacmd:
        move.b  %d0, 0x00300001
        move.l  4(%sp), %d0
        movem.l %d2-%d7/%a2-%a6, -(%sp)
        jsr     0x00C0056A.l
        movem.l (%sp)+, %d2-%d7/%a2-%a6
        move.b  %d0, 0x00300001
        rts

        .section .note.GNU-stack,"",%progbits
