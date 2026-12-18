#!/usr/bin/env python3
"""Extract pattern/colour/sprite data from the original program.bin.

USR1 (C000h) only transfers three data blocks to VRAM:
  pattern generator  C12Eh, 800h bytes -> VRAM 0000h/0800h/1000h
  colour table       C92Eh, 800h bytes -> VRAM 2000h/2800h/3000h
  sprite patterns    D12Eh, 260h bytes -> VRAM 3800h
The C port embeds those blocks directly, so split them out here.
"""
import pathlib
import sys

src = pathlib.Path(sys.argv[1])
outdir = pathlib.Path(sys.argv[2])
data = src.read_bytes()
assert data[0] == 0xFE, "not a BLOAD file"
load = data[1] | (data[2] << 8)
end = data[3] | (data[4] << 8)
body = data[7:]
assert load == 0xC000 and load + len(body) - 1 == end, (hex(load), hex(end), len(body))

blocks = {
    "pattern.bin": (0xC12E, 0x800),
    "color.bin": (0xC92E, 0x800),
    "sprite.bin": (0xD12E, 0x260),
}
outdir.mkdir(parents=True, exist_ok=True)
for name, (addr, size) in blocks.items():
    chunk = body[addr - load: addr - load + size]
    assert len(chunk) == size, name
    (outdir / name).write_bytes(chunk)
    print(name, size)
