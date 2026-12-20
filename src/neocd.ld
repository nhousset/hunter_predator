/*
 * neocd.ld — Linker script for SNK Neo Geo CD / CDZ (7 MiB DRAM architecture)
 * HUNTER PREDATOR — SNK Neo Geo CD / CDZ (4:3 Horizontal 320x224)
 */

MEMORY {
  DRAM_PRG  (rx) : ORIGIN = 0x000000, LENGTH = 512K
  WORK_BRAM (rw) : ORIGIN = 0x100000, LENGTH = 0x0100
  WORK_RAM  (rw) : ORIGIN = 0x100100, LENGTH = 0xF200
}

ENTRY(_start)

SECTIONS {
  .text.boot 0x000000 : {
    KEEP(*(.text.boot))
    KEEP(*(.text.softdip))
    . = ALIGN(4);
  } >DRAM_PRG =0xFFFF

  .rodata : ALIGN(4) {
    *(.roda .rodata .rodata.*)
    . = ALIGN(4);
  } >DRAM_PRG =0xFFFF

  .text : ALIGN(4) {
    *(.text .text.*)
    . = ALIGN(4);
  } >DRAM_PRG =0xFFFF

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
    *(.note*)
    *(.eh_frame*)
  }
}
