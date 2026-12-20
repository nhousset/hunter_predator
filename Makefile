# =============================================================================
# HUNTER PREDATOR v1.0.0 — Native SNK Neo Geo CD / CDZ Makefile (4:3 320x224 FR)
# =============================================================================

GAME_NAME       := hunter_predator

BUILD_DIR       := build
OBJ_DIR         := $(BUILD_DIR)/obj
GEN_DIR         := $(BUILD_DIR)/generated
NORM_DIR        := $(BUILD_DIR)/assets_norm
NEOCD_DIR       := $(BUILD_DIR)/neocd
CDDA_DIR        := $(NEOCD_DIR)/cdda
DISC_DIR        := $(NEOCD_DIR)/disc

PYTHON          := python3

ifneq ($(shell command -v m68k-neogeo-elf-gcc 2>/dev/null),)
M68K_PREFIX     := m68k-neogeo-elf-
else
M68K_PREFIX     := m68k-linux-gnu-
endif

M68K_GCC        := $(M68K_PREFIX)gcc
M68K_OBJCOPY    := $(M68K_PREFIX)objcopy
M68K_SIZE       := $(M68K_PREFIX)size

ifneq ($(shell command -v z80-neogeo-ihx-sdasz80 2>/dev/null),)
Z80_AS          := z80-neogeo-ihx-sdasz80
Z80_LD          := z80-neogeo-ihx-sdldz80
Z80_OBJCOPY     := z80-neogeo-ihx-sdobjcopy
else
Z80_AS          := sdasz80
Z80_LD          := sdldz80
Z80_OBJCOPY     := $(if $(shell command -v sdobjcopy 2>/dev/null),sdobjcopy,objcopy)
endif

ADPCMTOOL       := /usr/bin/adpcmtool.py

CFLAGS          := -m68000 -mstrict-align -fno-store-merging -fno-tree-slp-vectorize -fno-builtin \
                   -std=c99 -O2 -fomit-frame-pointer -ffreestanding -fno-pic \
                   -Wall -Wextra -Werror -Isrc -I$(GEN_DIR)
LDFLAGS         := -m68000 -mstrict-align -nostdlib -Wl,--build-id=none -T src/neocd.ld -lgcc

FIX_BANK_BIN    := $(NEOCD_DIR)/fix_bank.bin
SPR_PLANE_A     := $(NEOCD_DIR)/spr_plane_a.bin
SPR_PLANE_B     := $(NEOCD_DIR)/spr_plane_b.bin
Z80_RAW_BIN     := $(NEOCD_DIR)/raw_hunter.z80
PCM_BANK_BIN    := $(NEOCD_DIR)/pcm_bank.bin
PRG_RAW_BIN     := $(NEOCD_DIR)/raw_hunter.prg
CDDA_MANIFEST   := $(NEOCD_DIR)/cdda_manifest.json

FIX_BANK_SIZE   := 0x020000
SPR_PLANE_SIZE  := 0x100000
Z80_BANK_SIZE   := 0x008000
PCM_BANK_SIZE   := 0x080000

QUANT_STAMP     := $(GEN_DIR)/.quantized_v2.stamp
SCREENS_STAMP   := $(GEN_DIR)/.screens_audio.stamp
CDDA_STAMP      := $(GEN_DIR)/.cdda_tracks.stamp

MUSIC_RAW_FILES := $(wildcard music_raw/*)

CRT0_OBJ        := $(OBJ_DIR)/neocd_crt0.o
OBJS            := $(CRT0_OBJ) \
                   $(OBJ_DIR)/main.o \
                   $(OBJ_DIR)/video.o \
                   $(OBJ_DIR)/fix_hud.o \
                   $(OBJ_DIR)/input.o \
                   $(OBJ_DIR)/math_rng.o \
                   $(OBJ_DIR)/sound.o \
                   $(OBJ_DIR)/rpg_save.o \
                   $(OBJ_DIR)/ui_screens.o \
                   $(OBJ_DIR)/map_poi.o \
                   $(OBJ_DIR)/traps.o \
                   $(OBJ_DIR)/director.o \
                   $(OBJ_DIR)/squad.o \
                   $(OBJ_DIR)/player.o \
                   $(OBJ_DIR)/weapons.o \
                   $(OBJ_DIR)/enemies.o \
                   $(OBJ_DIR)/laser_fx.o \
                   $(OBJ_DIR)/crom_assets.o

ELF             := $(BUILD_DIR)/$(GAME_NAME).elf
NEOCD_BIN       := $(NEOCD_DIR)/hunter_predator.bin
NEOCD_CUE       := $(NEOCD_DIR)/hunter_predator.cue

.PHONY: all neocd assets dist clean distclean

all: $(NEOCD_CUE)

neocd: $(NEOCD_CUE)

assets: $(FIX_BANK_BIN) $(QUANT_STAMP) $(PCM_BANK_BIN) $(Z80_RAW_BIN) $(CDDA_STAMP)

# -----------------------------------------------------------------------------
# 1. Native 4:3 Horizontal FIX DRAM 8x8 font, French accents & HUD tiles (<= 128 KiB)
# -----------------------------------------------------------------------------
$(FIX_BANK_BIN): tools/build_fix_srom.py
	@mkdir -p $(NEOCD_DIR) $(GEN_DIR)
	$(PYTHON) tools/build_fix_srom.py \
		-o $@ \
		--preview $(GEN_DIR)/srom_font_preview.png \
		--size $(FIX_BANK_SIZE)

# -----------------------------------------------------------------------------
# 2. Multi-frame Animations + Title/HowToPlay/Cutscenes & YM2610 ADPCM-A PCM Bank
# -----------------------------------------------------------------------------
$(NORM_DIR)/manifest_sprites.json: tools/normalize_ai_sheet.py \
                                   tools/asset_presets.py \
                                   assets_raw/squad_sprites.jpeg \
                                   assets_raw/predators_sheet.jpeg \
                                   assets_raw/jungle_tileset.jpeg \
                                   assets_raw/traps_boss.jpeg \
                                   assets_raw/scenes_cultes.jpeg
	@mkdir -p $(NORM_DIR)
	$(PYTHON) tools/normalize_ai_sheet.py \
		--assets-dir assets_raw \
		--out-dir $(NORM_DIR)

$(SCREENS_STAMP): tools/build_screens_audio.py \
                  $(NORM_DIR)/manifest_sprites.json \
                  assets_raw/title_screen.jpeg \
                  assets_raw/howtoplay_screen.jpg \
                  assets_raw/cutscenes.jpeg \
                  assets_raw/end_screen.jpeg \
                  assets_raw/cutscene_cigar.jpeg
	@mkdir -p $(NORM_DIR) $(GEN_DIR) $(NEOCD_DIR)
	$(PYTHON) tools/build_screens_audio.py \
		--assets-dir assets_raw \
		--norm-dir $(NORM_DIR) \
		--base-manifest $(NORM_DIR)/manifest_sprites.json \
		--out-manifest $(NORM_DIR)/manifest_all.json \
		--adpcmtool $(ADPCMTOOL) \
		--vrom-out $(PCM_BANK_BIN) \
		--inc-out $(GEN_DIR)/vrom_sfx.inc \
		--vrom-size $(PCM_BANK_SIZE)
	@touch $@

$(NORM_DIR)/manifest_all.json $(GEN_DIR)/vrom_sfx.inc $(PCM_BANK_BIN): $(SCREENS_STAMP)
	@test -f $@ || (rm -f $(SCREENS_STAMP) && $(MAKE) $(SCREENS_STAMP))

$(QUANT_STAMP): tools/quantize_crom.py $(NORM_DIR)/manifest_all.json
	@mkdir -p $(GEN_DIR) $(NEOCD_DIR)
	$(PYTHON) tools/quantize_crom.py \
		--manifest $(NORM_DIR)/manifest_all.json \
		--c1 $(SPR_PLANE_A) \
		--c2 $(SPR_PLANE_B) \
		--out-header $(GEN_DIR)/crom_assets.h \
		--out-source $(GEN_DIR)/crom_assets.c \
		--preview $(GEN_DIR)/crom_preview.png \
		--crom-size $(SPR_PLANE_SIZE)
	@touch $@

$(GEN_DIR)/crom_assets.h $(GEN_DIR)/crom_assets.c $(SPR_PLANE_A) $(SPR_PLANE_B): $(QUANT_STAMP)
	@test -f $@ || (rm -f $(QUANT_STAMP) && $(MAKE) $(QUANT_STAMP))

# -----------------------------------------------------------------------------
# 3. Red Book CD-DA Audio Tracks (44.1 kHz, 16-bit stereo LE, 2352B aligned)
# -----------------------------------------------------------------------------
$(CDDA_STAMP): tools/build_cdda_tracks.py $(MUSIC_RAW_FILES)
	@mkdir -p $(CDDA_DIR) $(GEN_DIR)
	$(PYTHON) tools/build_cdda_tracks.py \
		--music-dir music_raw \
		--out-dir $(CDDA_DIR) \
		--out-manifest $(CDDA_MANIFEST) \
		--out-header $(GEN_DIR)/cdda_tracks.h
	@touch $@

$(CDDA_MANIFEST) $(GEN_DIR)/cdda_tracks.h: $(CDDA_STAMP)
	@test -f $@ || (rm -f $(CDDA_STAMP) && $(MAKE) $(CDDA_STAMP))

# -----------------------------------------------------------------------------
# 4. Z80 / YM2610 Sound Driver (32 KiB <= 64 KiB Neo Geo CD Z80 RAM)
# -----------------------------------------------------------------------------
$(Z80_RAW_BIN): sound/z80_driver.s sound/neogeo_z80.inc $(GEN_DIR)/vrom_sfx.inc
	@mkdir -p $(OBJ_DIR) $(GEN_DIR) $(NEOCD_DIR)
	$(Z80_AS) -Isound -I$(GEN_DIR) -o $(OBJ_DIR)/z80_driver.rel sound/z80_driver.s
	$(Z80_LD) -ni -b CODE=0x0100 $(GEN_DIR)/z80_driver.ihx $(OBJ_DIR)/z80_driver.rel
	$(Z80_OBJCOPY) -I ihex -O binary --gap-fill 0xff --pad-to $(Z80_BANK_SIZE) $(GEN_DIR)/z80_driver.ihx $@

# -----------------------------------------------------------------------------
# 5. Motorola 68000 Neo Geo CDZ Compilation (Big-Endian Unswapped HUNTER.PRG)
# -----------------------------------------------------------------------------
$(CRT0_OBJ): src/neocd_crt0.s
	@mkdir -p $(OBJ_DIR)
	$(M68K_GCC) -m68000 -c $< -o $@

$(OBJ_DIR)/%.o: src/%.c $(wildcard src/*.h) $(GEN_DIR)/crom_assets.h $(GEN_DIR)/cdda_tracks.h
	@mkdir -p $(OBJ_DIR)
	$(M68K_GCC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/crom_assets.o: $(GEN_DIR)/crom_assets.c $(GEN_DIR)/crom_assets.h
	@mkdir -p $(OBJ_DIR)
	$(M68K_GCC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJS) src/neocd.ld
	$(M68K_GCC) -o $@ $(OBJS) $(LDFLAGS)
	$(M68K_SIZE) $@

$(PRG_RAW_BIN): $(ELF)
	@mkdir -p $(NEOCD_DIR)
	$(M68K_OBJCOPY) -O binary -S $< $@

# -----------------------------------------------------------------------------
# 6. Neo Geo CD Disc Assets (.FIX/.SPR/.Z80/.PCM/.PRG + TITLE_J/U/E.SYS) + BIN+CUE
# -----------------------------------------------------------------------------
$(NEOCD_CUE) $(NEOCD_BIN): tools/build_neocd_assets.py tools/build_title_sys.py \
                           tools/make_neocd_iso.py tools/iso_to_mode1_2352.py \
                           tools/verify_neocd_master.py assets_raw/title_screen.jpeg \
                           $(PRG_RAW_BIN) $(Z80_RAW_BIN) $(CDDA_MANIFEST) \
                           $(FIX_BANK_BIN) $(SPR_PLANE_A) $(SPR_PLANE_B) $(PCM_BANK_BIN)
	@mkdir -p $(DISC_DIR)
	$(PYTHON) tools/build_neocd_assets.py \
		--raw-prg $(PRG_RAW_BIN) \
		--fix-in $(FIX_BANK_BIN) \
		--spr-a $(SPR_PLANE_A) \
		--spr-b $(SPR_PLANE_B) \
		--raw-z80 $(Z80_RAW_BIN) \
		--pcm-in $(PCM_BANK_BIN) \
		--out-dir $(DISC_DIR)
	$(PYTHON) tools/build_title_sys.py \
		--title-image assets_raw/title_screen.jpeg \
		--out-dir $(DISC_DIR) \
		--preview $(GEN_DIR)/title_sys_preview.png
	$(PYTHON) tools/make_neocd_iso.py \
		--stage-dir $(DISC_DIR) \
		--cdda-manifest $(CDDA_MANIFEST) \
		--out-bin $(NEOCD_BIN) \
		--out-cue $(NEOCD_CUE)
	$(PYTHON) tools/verify_neocd_master.py \
		--bin $(NEOCD_BIN) \
		--cue $(NEOCD_CUE) \
		--elf $(ELF)

dist: $(NEOCD_CUE) $(NEOCD_BIN)
	$(PYTHON) tools/package_neocd.py \
		--cue $(NEOCD_CUE) \
		--bin $(NEOCD_BIN) \
		--title-image assets_raw/title_screen.jpeg \
		--dist-dir dist
	$(PYTHON) tools/verify_neocd_master.py \
		--bin dist/neogeocd/hunter_predator.bin \
		--cue dist/neogeocd/hunter_predator.cue \
		--elf $(ELF)

clean:
	rm -rf $(OBJ_DIR) $(ELF) $(NEOCD_DIR)

distclean:
	rm -rf $(BUILD_DIR)
