; Character/colour/sprite data extracted from the original
; program.bin by tools/extract_program_bin.py (the blocks USR1
; transferred to VRAM).  Regenerate with `make data`.

SECTION rodata_user

PUBLIC _pattern_data
PUBLIC _color_data
PUBLIC _sprite_data

_pattern_data:
        BINARY "src/data/pattern.bin"
_color_data:
        BINARY "src/data/color.bin"
_sprite_data:
        BINARY "src/data/sprite.bin"
