/*
 * neocd.ld — Linker script for SNK Neo Geo CD / CDZ (7 MiB DRAM architecture)
 * HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CDZ Arcade Edition (TATE)
 *
 * Memory Map:
 *   0x000000..0x0FFFFF : 68000 Program DRAM (HUNTER.PRG loaded by IPL.TXT)
 *   0x100000..0x1000FF : Reserved 256-byte Work-Backup block (header 0x10E/0x112)
 *   0x100100..0x10F2FF : Game .bss & .data Work RAM (60.5 KiB, below SSP 0x10F300)
 *   0x10F300..0x10FFFF : Reserved for SNK Neo Geo CDZ System ROM stack & variables
 *   0xC00402..0xC008E7 : SNK Neo Geo CDZ System ROM API jump table
 */

MEMORY {
  DRAM_PRG  (rx) : ORIGIN = 0x000000, LENGTH = 512K
  WORK_BRAM (rw) : ORIGIN = 0x100000, LENGTH = 0x0100
  WORK_RAM  (rw) : ORIGIN = 0x100100, LENGTH = 0xF200
  BIOS_RAM  (rw) : ORIGIN = 0x10FCEE, LENGTH = 0x0312
  BIOS_ROM  (rx) : ORIGIN = 0xC00402, LENGTH = 1254
}

ENTRY(_start)

SECTIONS {
  .text.boot 0x000000 : {
    KEEP(*(.text.boot))
    KEEP(*(.text.softdip))
    . = ALIGN(4);
  } >DRAM_PRG =0xFFFF

  .text.bios (NOLOAD) : SUBALIGN(0) {
    *libngdevkit.a:*(.text.bios)
  } >BIOS_ROM

  .rodata : ALIGN(4) {
    *(.roda .rodata .rodata.*)
    . = ALIGN(4);
  } >DRAM_PRG =0xFFFF

  .text : ALIGN(4) {
    *(.text .text.*)
    . = ALIGN(4);
  } >DRAM_PRG =0xFFFF

  .bss.bios ORIGIN(BIOS_RAM) (NOLOAD) : SUBALIGN(0) {
    *libngdevkit.a:bios-ram.o(.bss)
  } >BIOS_RAM

  .bss ORIGIN(WORK_RAM) (NOLOAD) : ALIGN(4) {
    __bss_ram_start = .;
    *(.bss .bss.*)
    *(COMMON)
    . = ALIGN(4);
    __bss_ram_end = .;
  } >WORK_RAM

  .data : ALIGN(4) {
    __data_ram_start = .;
    *(.data .data.*)
    . = ALIGN(4);
    __data_ram_end = .;
  } >WORK_RAM AT>DRAM_PRG

  __data_rom_start = LOADADDR(.data);
  __program_end = ALIGN(LOADADDR(.data) + SIZEOF(.data), 4);
  PROVIDE(_end = .);

  /DISCARD/ : {
    *(.comment)
    *(.eh_frame*)
    *libngdevkit.a:bios-backup-ram.o(*)
  }
}
