# INDIANA SHONES C version (z88dk).  Run make in this directory.
# Needs z88dk on PATH with ZCCCFG set, e.g.:
#   export PATH=/path/to/z88dk/bin:$PATH
#   export ZCCCFG=/path/to/z88dk/lib/config
#
# The PSG sound driver is a separate repository:
#   https://github.com/aburi6800/msx-PSGSoundDriver
# Clone it next to this repository (so that
# ../../msx-PSGSoundDriver/src/msx/psgdriver.asm exists from here),
# or point DRIVER at your copy:  make DRIVER=/path/to/psgdriver.asm
#
# The original BASIC version lives in old/.  Music data is
# regenerated from old/shones1.bas, and the character/colour/sprite
# data (src/data/*.bin) is extracted from program.bin, which may sit
# in old/ or in this directory.

DRIVER ?= ../../msx-PSGSoundDriver/src/msx/psgdriver.asm
SHONES_BAS := old/shones1.bas
CONVERTER := tools/mml2psgdrv.py

all: game.rom demo.rom

MUSIC := src/music_main_theme.asm src/music_miss.asm \
	src/music_miss_a.asm src/music_miss_b.asm \
	src/music_game_over.asm src/music_round_start.asm \
	src/music_round_clear.asm src/music_all_clear.asm \
	src/sfx_item.asm

demo.rom: src/main.c src/sound_shim.asm src/door_se.asm $(MUSIC) $(DRIVER)
	zcc +msx -subtype=rom -create-app -o demo.rom \
		src/main.c src/sound_shim.asm src/door_se.asm $(MUSIC) $(DRIVER)

PROGRAM_BIN := $(if $(wildcard old/program.bin),old/program.bin,program.bin)
GAME_SRC := src/game.c src/screen.c src/sprite.c src/bios.asm src/input.asm \
	src/fall_scroll.asm src/data.asm src/sound_shim.asm src/door_se.asm
GAME_DATA := src/data/pattern.bin src/data/color.bin src/data/sprite.bin

game.rom: $(GAME_SRC) src/shones.h $(GAME_DATA) $(MUSIC) $(DRIVER)
	zcc +msx -subtype=rom -create-app -o game.rom \
		$(GAME_SRC) $(MUSIC) $(DRIVER)
	python3 tools/pad_rom.py game.rom 32768

data: $(GAME_DATA)

$(GAME_DATA): tools/extract_program_bin.py $(PROGRAM_BIN)
	python3 tools/extract_program_bin.py $(PROGRAM_BIN) src/data

src/music_main_theme.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8510-8540 \
		--label music_main_theme -o $@

src/music_miss.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8610-8630 \
		--label music_miss -o $@

src/music_miss_a.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8610-8610 \
		--label music_miss_a -o $@

src/music_miss_b.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8630-8630 \
		--label music_miss_b -o $@

src/music_game_over.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8710-8730 \
		--label music_game_over -o $@

src/music_round_start.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8760-8780 \
		--label music_round_start -o $@

src/music_round_clear.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8810-8830 \
		--label music_round_clear -o $@

src/music_all_clear.asm: $(CONVERTER) $(SHONES_BAS)
	python3 $(CONVERTER) --bas $(SHONES_BAS) --lines 8910-8940 \
		--label music_all_clear -o $@

src/sfx_item.asm: $(CONVERTER)
	python3 $(CONVERTER) --track "T255L32O5V12CGEB" \
		--label sfx_item --priority 10 -o $@

test:
	python3 -m unittest discover -s tests -v

clean:
	rm -f demo.rom demo.map demo_BSS.bin demo_DATA.bin \
		game.rom game.map game_BSS.bin game_DATA.bin

.PHONY: all test clean data
