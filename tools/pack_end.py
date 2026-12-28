#!/usr/bin/env python3
"""Writes data/end.bin: the colours and the mask of the picture for a match won.

The original has this picture with the blank ends of its rows left out, so
gfx/pictures.json cannot describe it. load_end in src/view/load.c brings the
original's bytes to the plain form that is here, one byte for each pixel, and
puts the mask over them.

  512 bytes    256 colours, 2 bytes each, as NextReg 0x44 takes them
  49152 bytes  the PNG's index XOR the original's pixel, 0x00 or 0xFF
"""
import pathlib
import sys

from PIL import Image

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent / 'art'))
from common import ROOT, memory  # noqa: E402
from screens import end_bits     # noqa: E402

picture = Image.open(ROOT / 'art/end/screen.png')
plain = [p for row in end_bits(memory()) for p in row]
colours = bytearray()
table = picture.getpalette()
for n in range(256):
    r, g, b = (round(v * 7 / 255) for v in table[n * 3:n * 3 + 3])
    colours += bytes((r << 5 | g << 2 | b >> 1, b & 1))
mask = bytes(p ^ (0xFF if on else 0) for p, on in zip(picture.getdata(), plain))
out = ROOT / 'data/end.bin'
out.parent.mkdir(exist_ok=True)
out.write_bytes(bytes(colours) + mask)
print(out.name, len(colours) + len(mask))
