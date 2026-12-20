;;; ============================================================================
;;; neogeo_z80.inc — SNK Neo Geo CD Z80 / YM2610 I/O Port Definitions
;;; ============================================================================

        .equ    PORT_FROM_68K,          0x00
        .equ    PORT_YM2610_STATUS,     0x04
        .equ    PORT_YM2610_A_ADDR,     0x04
        .equ    PORT_YM2610_A_VALUE,    0x05
        .equ    PORT_YM2610_B_ADDR,     0x06
        .equ    PORT_YM2610_B_VALUE,    0x07
        .equ    PORT_ENABLE_NMI,        0x08
        .equ    PORT_BANK_WINDOW_0,     0x08
        .equ    PORT_BANK_WINDOW_1,     0x09
        .equ    PORT_BANK_WINDOW_2,     0x0A
        .equ    PORT_BANK_WINDOW_3,     0x0B
        .equ    PORT_TO_68K,            0x0C
