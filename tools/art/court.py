#!/usr/bin/env python3
"""Paints the court and the crowd that looks the other way."""
from common import COURT, memory, screen_bits, bits, save

mem = memory()
ink = screen_bits(mem, 0x6303)
other = bits(mem, 0xC4E5, 8, 64)


def attr(x, y):
    return mem[0x6303 + 6144 + y // 8 * 32 + x // 8]


def shown(x, y, on):
    a = attr(x, y)
    return a & 7 if on else a >> 3 & 7


YELLOW, GREEN, BLACK = 6, 4, 0

# text and boards, by index in COURT
GRASS = {'out': 17, 'out2': 18, 'in': 21, 'in2': 20, 'shadow': 19}
LINE, LINE_FAR = 24, 25


def wall_edges(y):
    """The two edges of each side wall in a row: its outer and its inner one."""
    run = [x for x in range(128) if shown(x, y, ink[y][x]) == YELLOW]
    return run


def edge(x1, y1, x2, y2, y):
    return x1 + (x2 - x1) * (y - y1) / (y2 - y1)


def in_court(x, y):
    return 54 <= y < 165 and edge(52, 53, 13.5, 165, y) < x < edge(203.5, 53, 242.5, 165, y)


def is_net(x, y):
    if not (97 <= y <= 108 and 24 <= x <= 231):
        return False
    if x < 28 or x > 227 or y < 99 or y in (101, 104, 107):
        return True
    return x % 3 == 0


# How far away each band of the mown grass ends.
BANDS = [53, 60, 68, 77, 88, 101, 116, 133, 151, 166]


def grass(x, y):
    band = sum(y >= b for b in BANDS) & 1
    if 109 <= y <= 110 and 26 <= x <= 232:
        return GRASS['shadow'] if in_court(x, y) else 16
    if in_court(x, y):
        return GRASS['in'] if band else GRASS['in2']
    return GRASS['out'] if band else GRASS['out2']


def stand(x, y):
    """The seats behind the people: steps, darker at the edge."""
    return 97 if (y + 2) % 4 else 96


def people(px, x, y, colour):
    """One pixel of a head or a body in the crowd. px says where ink is."""
    def on(a, b):
        return 0 <= a and px(a, b)
    left = right = 0
    while on(x - left - 1, y) and left < 8:
        left += 1
    while on(x + right + 1, y) and right < 8:
        right += 1
    width = left + right + 1
    top = not on(x, y - 1)
    seed = (x - left) * 7 + y * 13
    if top and width <= 3:
        return (105, 106, 104, 98)[seed // 3 % 4]              # hair
    if (top or not on(x, y - 2)) and width <= 3:
        return 102
    if not on(x, y - 2) and 0 < left and 0 < right:
        return (102, 101, 102, 103)[seed // 5 % 4]             # the face
    ramp = {1: 64, 2: 68, 3: 72, 5: 76, 6: 80, 7: 84, 0: 88}[colour]
    if not on(x, y + 1):
        return ramp
    return ramp + (2 if left == 0 or top else 1)


def in_stand(x, y):
    """Between the edge of the picture and the wall or the board."""
    if x >= 128:
        x = 255 - x
    if y < 8:
        return x < 15
    if y < 16:
        return x < 23
    if y < 32:
        return x < (31 if y < 24 else 34)
    return x < edge(39.5, 32, 1, 90, y)


def paint(px):
    rows = []
    for y in range(192):
        row = []
        for x in range(256):
            on = px(x, y)
            c = shown(x, y, on)
            if y < 96 and (x < 42 or x > 213) and in_stand(x, y):
                a = attr(x, y)
                if on and not (c == YELLOW and a >> 3 & 7 == YELLOW):
                    row.append(people(px, x, y, c))
                elif c == YELLOW and a >> 3 & 7 == YELLOW:
                    row.append(wall(x, y))
                else:
                    row.append(stand(x, y))
            else:
                row.append(rest(x, y, on, c))
        rows.append(row)
    return rows


def wall(x, y):
    """The boards round the court, and the scoreboard."""
    if y < 25:
        return 38 if y < 23 else 37                            # the scoreboard
    if 31 <= y <= 40 and 38 <= x <= 217:                       # behind the far player
        if x % 18 == 2:
            return 34
        return 37 if y == 32 else 36 if y < 38 else 35
    side = x if x < 128 else 255 - x
    inner = shown(x + (1 if x < 128 else -1), y, ink[y][x + (1 if x < 128 else -1)]) != YELLOW
    outer = x in (0, 255) or shown(x - (1 if x < 128 else -1), y, ink[y][x - (1 if x < 128 else -1)]) != YELLOW
    if inner:
        return 33
    if outer:
        return 37
    return 34 if (y + side) % 22 == 0 else 35


def umpire(x, y):
    """The man on the high chair, x from 233."""
    if y < 80:
        return 118 if y > 98 else 0
    if y < 84:
        return 105 if y < 82 or x > 245 else 102
    if y < 86:
        return 102
    if y < 94 and x < 246 and x > 241:
        return 117 if y > 87 else 119
    if y < 95:
        return 112 + (x + y) % 2 if x >= 246 else 113
    return 121 if x < 238 else 120 if y > 108 or x % 5 else 122


def rest(x, y, on, c):
    if is_net(x, y) and on:
        if x < 28 or x > 227:
            return 56 if x in (24, 25, 228, 229) else 55
        if y == 97:
            return 48
        if y == 98:
            return 50
        if x in (128, 129) and y > 98:
            return 49                                          # the strap in the middle
        return 52 if y not in (101, 104, 107) else 54
    if c == YELLOW:
        return wall(x, y)
    if c == 7:                                                 # the white chairs
        return 119 if ink[y - 1][x] == ink[y][x] or c == 7 and shown(x, y - 1, ink[y - 1][x]) == 7 else 117
    if c == BLACK:
        if y < 26:
            if 8 <= y < 16 and 24 <= x < 232 and not frame(x, y):
                return 2 if y < 12 else 1                      # the words of the scoreboard
            return 32
        if y < 45:
            return 33 if y < 35 else 34
        if x >= 232 and 78 <= y < 113 and not near_line(x, y):
            return umpire(x, y)
        if (214 <= x < 226 and 71 <= y < 84) or (238 <= x < 249 and 127 <= y < 141):
            return 113                                         # the legs of the chairs
        return LINE_FAR if y < 90 else LINE
    if c not in (GREEN, YELLOW):
        return stand(x, y)
    if y < 31:
        return 27 if y > 25 else 26                            # the hedge behind the board
    return grass(x, y)


def frame(x, y):
    side = x if x < 128 else 255 - x
    return side in (23, 24) and y < 17 or y == 8 and side < 26


def near_line(x, y):
    return x < 233


def court_ink(x, y):
    return ink[y][x] if 0 <= x < 256 and 0 <= y < 192 else 0


def other_ink(x, y):
    if 0 <= y - 8 < 64 and (0 <= x < 32 or 224 <= x < 256):
        return other[y - 8][x if x < 32 else x - 192]
    return court_ink(x, y)


one = paint(court_ink)
two = paint(other_ink)
save('court/screen', one, COURT)
save('court/crowd', [r[:32] + r[224:] for r in two[8:72]], COURT)
