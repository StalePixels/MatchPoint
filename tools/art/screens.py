#!/usr/bin/env python3
"""Paints the two full screens: the loading screen and the end of a match won."""
from collections import deque

from common import TAPE, bits, fill, memory, save, screen_bits

W, H = 256, 192


def regions(ink):
    """The number of the area of each pixel with no ink, and the areas' pixels."""
    of = [[-1] * W for _ in range(H)]
    areas = []
    for y in range(H):
        for x in range(W):
            if ink[y][x] or of[y][x] >= 0:
                continue
            n, todo, area = len(areas), deque([(x, y)]), []
            of[y][x] = n
            while todo:
                a, b = todo.popleft()
                area.append((a, b))
                for c, d in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                    if 0 <= c < W and 0 <= d < H and not ink[d][c] and of[d][c] < 0:
                        of[d][c] = n
                        todo.append((c, d))
            areas.append(area)
    return of, areas


def near(ink, x, y, r):
    """How much of the square round a pixel has ink, 0 to 1."""
    on = all_ = 0
    for b in range(max(0, y - r), min(H, y + r + 1)):
        for a in range(max(0, x - r), min(W, x + r + 1)):
            all_ += 1
            on += ink[b][a]
    return on / all_


def close(x, y, line, far):
    """Is a pixel within `far` of a line of points?"""
    for (a, b), (c, d) in zip(line, line[1:]):
        t = ((x - a) * (c - a) + (y - b) * (d - b)) / ((c - a) ** 2 + (d - b) ** 2)
        t = min(1, max(0, t))
        if (x - a - t * (c - a)) ** 2 + (y - b - t * (d - b)) ** 2 <= far * far:
            return True
    return False


# --- the loading screen -----------------------------------------------------

LOADING = {}
SKY, SKIN, CLOTH, HAIR, FELT, BLUE, DARK, WOOD, SEAM, BOX = 1, 16, 24, 32, 40, 56, 64, 72, 80, 88
fill(LOADING, SKY, '147 157 257 267 367 377 477 577')
fill(LOADING, SKIN, '210 421 532 643 754 765')
fill(LOADING, CLOTH, '112 334 556 667 777')
fill(LOADING, HAIR, '100 210 321 432 543')
fill(LOADING, FELT, '775 774 764 663 652 541 430 320 210 100')
fill(LOADING, BLUE, '003 004 014 025 036')
fill(LOADING, DARK, '000 011 112')
fill(LOADING, WOOD, '210 431 642 753 500 711 356 677')
fill(LOADING, SEAM, '777 666')
fill(LOADING, BOX, '001 112 774 763 777 667')


def loading():
    raw = TAPE.read_bytes()[110:110 + 6912]
    ink = screen_bits(raw, 0)
    of, areas = regions(ink)
    outside = {of[0][0], of[190][255], of[130][100]}
    seams = [[(221, 35), (226, 41), (233, 46), (243, 49), (255, 51)],
             [(228, 124), (234, 119), (243, 116), (255, 115)]]

    def attr(x, y):
        return raw[6144 + y // 8 * 32 + x // 8]

    def is_out(x, y):
        return not (0 <= x < W and 0 <= y < H) or not ink[y][x] and of[y][x] in outside

    rows = []
    for y in range(H):
        row = []
        for x in range(W):
            on, sky = ink[y][x], SKY + min(7, y // 24)
            paper = attr(x, y) >> 3 & 7
            if x < 125 and y >= 78 and not (y >= 140 and x < 92 and y < 176) and x < 118:
                if not on:
                    row.append(sky)
                elif y < 126:                                  # the title
                    row.append(BLUE + min(4, (y - 80) % 24 // 5))
                else:
                    row.append(DARK + 1)
            elif x < 92 and 140 <= y < 176:                    # the maker's name
                if on:
                    row.append(BOX + (y < 154))
                elif of[y][x] in outside:
                    row.append(sky)
                else:
                    row.append(BOX + 4 if y < 153 else BOX + 2 + (y > 165))
            elif y >= 178:
                row.append(DARK + 1 if on else sky)
            elif x >= 196 and not (x < 207 and 46 <= y < 58):  # the ball
                if not on and of[y][x] in outside:
                    row.append(sky)
                elif any(close(x, y, s, 1.3) for s in seams):
                    row.append(SEAM + (y > 80 or x < 230))
                else:
                    row.append(FELT + min(9, int(near(ink, x, y, 3) * 9.9)))
            elif x < 84:                                       # the racket
                if not on:
                    row.append(sky if of[y][x] in outside else WOOD + 7 if x < 64 and y < 54 else SKIN + 4)
                elif x < 62 and y < 54 and near(ink, x, y, 1) < .7 and not any(
                        is_out(a, b) for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))):
                    row.append(WOOD + 6)
                elif attr(x, y) & 7 == 2:
                    row.append(WOOD + 4 + ((x + y) % 4 > 1))
                else:
                    row.append(WOOD + (3 if is_out(x, y - 1) else 1 if is_out(x, y + 1) else 2))
            elif not on and of[y][x] in outside:
                row.append(sky)
            elif 122 <= x < 148 and y < 28 and (y < 22 or on) and (y < 24 or x < 126 or x > 142):
                row.append(HAIR + (3 if not on else 1 if near(ink, x, y, 1) > .9 else 2))
            else:
                white = paper == 7 and not (paper == 7 and y > 134 and y < 150)
                shoe = y > 146
                d = near(ink, x, y, 2)
                if white or shoe:
                    if not on:
                        row.append(CLOTH + (4 if d < .3 else 3))
                    else:
                        row.append(CLOTH + (2 if d < .45 else 1 if d < .7 else 0))
                elif not on:
                    row.append(SKIN + (5 if d < .12 else 4 if d < .4 else 3))
                else:
                    row.append(SKIN + (2 if d < .45 else 1 if d < .72 else 0))
        rows.append(row)
    save('loading/screen', rows, LOADING)


# --- the end ----------------------------------------------------------------

END = {}
GLOW, NIGHT, MESH, SILVER, STONE, RED = 1, 16, 24, 32, 48, 56
fill(END, GLOW, '410 510 520 620 631 641 742 752 763 773 762 751')
fill(END, NIGHT, '101 212 411 621')
fill(END, MESH, '310 420 632')
fill(END, SILVER, '112 223 334 445 556 667 777')
fill(END, STONE, '001 012 013 124 235 346')
fill(END, RED, '300 400 500 600 610 720')


def end_bits(mem):
    """The rows in the order of the screen's memory, each with its blank ends left out."""
    at, screen = 0x7E03, b''
    for _ in range(H):
        left, right = mem[at], mem[at + 1]
        n = 32 - left - right
        screen += bytes(left) + mem[at + 2:at + 2 + n] + bytes(right)
        at += 2 + n
    return screen_bits(screen, 0)


def is_mesh(ink, x, y):
    """The net beside the cup: a line of one pixel with nothing on both sides."""
    if not 60 <= y <= 103:
        return False
    if y < 64:
        return not 166 < x < 213
    if 163 < x < 217:
        return False
    if y % 4 == 3:
        return not any(ink[y + b][min(255, x + a)] for a in (-1, 1) for b in (-1, 1) if (x + a) % 4 != 1) or \
            x % 4 != 1 and not ink[y - 1][x] and not ink[y + 1][x]
    return x % 4 == 1 and not ink[y][x - 1] and not ink[y][min(255, x + 1)]


def end():
    ink = end_bits(memory())
    of, areas = regions(ink)
    outside = {of[0][0], of[0][255], of[191][0], of[108][158], of[108][221]}
    rows = []
    for y in range(H):
        row = []
        for x in range(W):
            on, glow = ink[y][x], GLOW + min(11, y // 12)
            cup = x >= (138 if y < 120 else 141) and y >= 28
            if cup:
                area = len(areas[of[y][x]]) if not on else 0
                hole = not on and (of[y][x] in outside or area <= 9 and 60 <= y <= 104
                                   and not (160 < x < 219))
                if hole:
                    row.append(glow)
                    continue
                if on and is_mesh(ink, x, y):
                    row.append(MESH + (2 if y < 62 else 1))
                    continue
                if y >= 160 and on:                            # the plinth
                    row.append(STONE + (5 if y == 160 else 3 if y < 164 else 2 if y < 170 else 1))
                    continue
                if not on:
                    side = min((d for d in range(1, 6) if ink[y][max(0, x - d)] or ink[y][min(255, x + d)]), default=6)
                    row.append(SILVER + (5 if side == 1 else 6))
                    continue
                side = min((d for d in range(1, 7) if any(
                    0 <= a < W and not ink[y][a] and of[y][a] not in outside for a in (x - d, x + d))), default=7)
                row.append(SILVER + (3 if side == 1 else 2 if side == 2 else 1 if side < 5 else 0))
            elif y >= 126:
                row.append(RED + min(5, (y - 128) % 27 // 4) if on else glow)
            elif not on:
                row.append(glow)
            elif 27 <= x < 84 and (y < 60 or 50 <= x < 76):    # the winner, against the light
                lit = x == 0 or not ink[y][x - 1] or y and not ink[y - 1][x]
                row.append(NIGHT + (3 if lit else 1 if near(ink, x, y, 2) < .85 else 0))
            else:
                row.append(MESH + (2 if y < 62 else 1 if y < 64 else 0))
        rows.append(row)
    save('end/screen', rows, END)


if __name__ == "__main__":
    loading()
    end()
