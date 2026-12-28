"""What the painters share: the original's bytes, the colours, the PNGs."""
import pathlib
import sys

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2]
ART = ROOT / 'art'
TAPE = ROOT / 'original' / 'MATCHPOI.TAP'
FIRST = 0x5C6B                  # the address of the main block
OFFSET = 7045                   # its place in the file
CLEAR = 227                     # transparent, in every picture


def memory():
    """The original's memory: an index is an address."""
    if not TAPE.exists():
        sys.exit(f'{TAPE} is missing')
    return bytes(FIRST) + TAPE.read_bytes()[OFFSET:OFFSET + 0x10000 - FIRST]


def bits(mem, at, width, height):
    """Rows of 0 and 1. width is in bytes."""
    return [[mem[at + y * width + x // 8] >> (7 - x % 8) & 1 for x in range(width * 8)] for y in range(height)]


def screen_bits(mem, at):
    rows = []
    for y in range(192):
        line = at + ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2)
        rows.append([mem[line + x // 8] >> (7 - x % 8) & 1 for x in range(256)])
    return rows


# --- colours ----------------------------------------------------------------
# A colour is three digits, red, green and blue, from 0 to 7.

def fill(table, first, colours):
    for n, c in enumerate(colours.split()):
        if c != '---':
            table[first + n] = c


COURT = {}
fill(COURT, 0, '000 112 013 --- 400 611 510 --- 777 774 021')           # text and its shadow
fill(COURT, 16, '020 030 031 120 141 252 252 262 777 666 010 121 010')   # grass, lines
fill(COURT, 32, '100 210 321 431 542 653 763 774 530 640 752 211')       # boards
fill(COURT, 48, '777 667 556 --- 121 010 232 100 311 422')               # the net
CLOTHES = ['112 224 447', '300 511 733', '404 616 747', '022 145 377', '430 652 774', '222 555 777', '011 122 233']
for n, c in enumerate(CLOTHES):
    fill(COURT, 64 + n * 4, c)
fill(COURT, 96, '000 111 211 121 --- 632 743 754 421 200 310')           # the stand, skin and hair
fill(COURT, 112, '001 112 223 --- 334 555 666 777 210 421 532 643 122')  # the umpire and the chairs
fill(COURT, 128, '013 012 012 002 002 001 001 001')                       # the menu: its background
fill(COURT, 136, '252 141 774 777 556 366 145 467 763 774')              # lines, light and dark; help; the box

# Groups of 16 for the sprites. Both players use the first one's indexes.
PEOPLE = {}
fill(PEOPLE, 0, '000 311 632 --- 743 754 400 611 733 445 667 777 211 641 774 500')
fill(PEOPLE, 16, '000 210 632 --- 743 754 013 125 347 445 667 777 211 641 774 114')
fill(PEOPLE, 32, '000 311 632 --- 743 754 021 142 364 113 225 777 211 000 000 131')
fill(PEOPLE, 64, '010 020 121 --- 461 672 774 777')


def rgb(c):
    return tuple(round(int(d) * 255 / 7) for d in c)


def palette(table):
    """An 8-bit palette. An index that is not used is grey, and CLEAR is magenta."""
    out = [36, 36, 36] * 256
    for n, c in table.items():
        out[n * 3:n * 3 + 3] = rgb(c)
    out[CLEAR * 3:CLEAR * 3 + 3] = (255, 0, 255)
    return out


def save(name, rows, table):
    path = ART / f'{name}.png'
    path.parent.mkdir(parents=True, exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(palette(table))
    im.putdata([p for r in rows for p in r])
    im.save(path)
    return im
