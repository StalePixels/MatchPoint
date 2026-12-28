#!/usr/bin/env python3
"""Paints the players, the ball boys, the ball and its shadow."""
from common import CLEAR, PEOPLE, bits, memory, save

mem = memory()

HAIR, SKIN_D, SKIN, SKIN_L = 1, 2, 4, 5
SHIRT_D, SHIRT, SHIRT_L, DEEP = 6, 7, 8, 15
GREY, WHITE_D, WHITE = 9, 10, 11
WOOD_D, WOOD, WOOD_L = 12, 13, 14


def picture(at):
    height, width = mem[at], mem[at + 1]
    return bits(mem, at + 2, width, height)


def ramp(rows, x, y, dark, mid, light):
    """Light from the upper left."""
    left = x == 0 or not rows[y][x - 1]
    right = x + 1 == len(rows[y]) or not rows[y][x + 1]
    if left and not right:
        return light
    if right and not left:
        return dark
    return mid


def racket(rows, x, y):
    """The frame of a racket: light above, dark below."""
    up = y and rows[y - 1][x]
    down = y + 1 < len(rows) and rows[y + 1][x]
    if not up and down:
        return WOOD_L
    if up and not down:
        return WOOD_D
    return WOOD


def head(rows, x, y, x0, y0):
    if y == y0:
        return HAIR
    if y == y0 + 1:
        return HAIR if x in (x0, x0 + 3) else SKIN_D if x == x0 + 1 else HAIR
    if y == y0 + 4:
        return SKIN_D
    return (SKIN_D if x == x0 + 3 else SKIN_L if x == x0 + 1 else SKIN)


def legs(rows, x, y, last, shorts):
    if y < shorts:
        return ramp(rows, x, y, GREY, WHITE_D, WHITE)
    under = y + 1 < len(rows) and any(rows[y + 1][max(0, x - 1):x + 2])
    if y >= last - 1 and not under or y == last:
        return WHITE
    if y == last - 1:
        return WHITE_D
    return ramp(rows, x, y, SKIN_D, SKIN, SKIN)


def person(rows, head_at, body, is_racket, shirt_end=99, last=None):
    """head_at is the left edge and the top of the head, body the two edges of
    the shirt. What is outside of it is an arm or the racket."""
    out = []
    x0, y0 = head_at
    for y, row in enumerate(rows):
        line = []
        for x, on in enumerate(row):
            if not on:
                line.append(CLEAR)
            elif is_racket(x, y):
                line.append(racket(rows, x, y))
            elif y0 <= y <= y0 + 4 and x0 <= x <= x0 + 3:
                line.append(head(rows, x, y, x0, y0))
            elif y0 + 5 <= y < shirt_end and body[0] <= x <= body[1]:
                line.append(ramp(rows, x, y, SHIRT_D, SHIRT, SHIRT_L))
            elif y0 + 5 <= y <= y0 + 6 and body[0] - 2 <= x <= body[1] + 2 and y < shirt_end:
                line.append(SHIRT_L if x < x0 else SHIRT_D)        # a sleeve
            elif y >= shirt_end and body[0] <= x <= body[1]:
                line.append(legs(rows, x, y, last, shirt_end + 3))
            else:
                line.append(ramp(rows, x, y, SKIN_D, SKIN, SKIN_L))
        out.append(line)
    return out


BODIES = {
    'low_left': (0xB184, 12, (11, 16), lambda x, y: x <= 7),
    'mid_left': (0xB2CC, 12, (11, 16), lambda x, y: x <= 7),
    'up_left': (0xB414, 12, (11, 16), lambda x, y: x <= 9 and y <= 7),
    'over_left': (0xB55C, 5, (4, 9), lambda x, y: x >= 10 and y <= 4),
    'end_left': (0xB68C, 5, (4, 9), lambda x, y: x >= 14),
    'low_right': (0xAAAE, 5, (4, 9), lambda x, y: x >= 14),
    'mid_right': (0xAC0E, 5, (4, 9), lambda x, y: x >= 13),
    'up_right': (0xAD6E, 5, (4, 9), lambda x, y: x >= 11 and y <= 7),
    'over_right': (0xAE9E, 12, (11, 16), lambda x, y: x <= 11 and y <= 4),
    'end_right': (0xAFCE, 12, (11, 16), lambda x, y: x <= 6),
}
for name, (at, x0, body, r) in BODIES.items():
    save(f'body/{name}', person(picture(at), (x0, 0), body, r), PEOPLE)

RUN = {'right': (0xA9CF, 0xA6D0, 0xA792, 0xA842, 0xA904), 'left': (0xA2F2, 0xA3C6, 0xA49A, 0xA553, 0xA603)}
SERVE_LEGS = {
    'near0': (0xBAB0, lambda x, y: x >= 8 and y == 0), 'near1': (0xBD58, lambda x, y: x >= 17),
    'near2': (0xBD88, lambda x, y: False), 'near3': (0xBDB8, lambda x, y: False),
    'far0': (0xBB53, lambda x, y: x <= 6 and y == 0), 'far1': (0xBF0B, lambda x, y: x <= 7),
    'far2': (0xBF3B, lambda x, y: False), 'far3': (0xBF6B, lambda x, y: False),
}


def leg_picture(at, is_racket=lambda x, y: False):
    rows = picture(at)
    last = len(rows) - 1
    return [[CLEAR if not on else racket(rows, x, y) if is_racket(x, y) else legs(rows, x, y, last, 3)
             for x, on in enumerate(row)] for y, row in enumerate(rows)]


for way, frames in RUN.items():
    for n, at in enumerate(frames):
        save(f'legs/{way}{n}', leg_picture(at), PEOPLE)
for name, (at, r) in SERVE_LEGS.items():
    save(f'legs/{name}', leg_picture(at, r), PEOPLE)


def bent(at, mirror):
    """The server who lets the ball bounce, bent over."""
    rows = picture(at)
    out = []
    for y, row in enumerate(rows):
        line = []
        for x, on in enumerate(row):
            m = 13 - x if mirror else x
            if not on:
                line.append(CLEAR)
            elif y >= 10 and m >= 7 or y >= 8 and m >= 9:
                line.append(racket(rows, x, y))
            elif y <= 4:
                line.append(head(rows, x, y, 5, 0))
            elif y <= 9 and m <= 7 and (y < 8 or m <= 4):
                line.append(ramp(rows, x, y, SHIRT_D, SHIRT, SHIRT_L))
            elif m <= 5:
                line.append(ramp(rows, x, y, GREY, WHITE_D, WHITE))
            else:
                line.append(SKIN)
        out.append(line)
    return out


save('serve/near0', bent(0xB846, False), PEOPLE)
save('serve/far0', bent(0xB97B, True), PEOPLE)
SERVE = {
    'near1': (0xBC26, (11, 10), (10, 15), lambda x, y: False),
    'near2': (0xBC82, (11, 12), (10, 16), lambda x, y: x >= 19),
    'near3': (0xBCF6, (11, 10), (10, 15), lambda x, y: y <= 7),
    'far1': (0xBDF1, (11, 10), (10, 15), lambda x, y: False),
    'far2': (0xBE4D, (11, 12), (10, 15), lambda x, y: x <= 7),
    'far3': (0xBEA9, (11, 10), (10, 15), lambda x, y: y <= 7),
}
for name, (at, h, body, r) in SERVE.items():
    save(f'serve/{name}', person(picture(at), h, body, r), PEOPLE)


def word(at):
    return mem[at] | mem[at + 1] << 8


def last_scene(at, edge):
    """The end of a match: 0 to 10 are the player, and the rest is his racket."""
    rows = picture(at)
    y0 = next(y for y in range(len(rows)) if rows[y][8] and rows[y][9] and not rows[y][7] and not rows[y][10]
              and all(rows[y + 1][7:11]))
    last = max(y for y, r in enumerate(rows) if any(r[4:12]))
    return person(rows, (7, y0), (5, 11), lambda x, y: x >= edge, y0 + 12, last)


for n in range(12):
    save(f'lose/{n:02}', last_scene(word(0xCBAF + 2 * n), (15, 15, 15, 15, 16)[n] if n < 5 else 15), PEOPLE)
for n in range(10):
    save(f'win/{n:02}', last_scene(word(0xD013 + 2 * n), 15), PEOPLE)


def boy(at, waits=False):
    rows = picture(at)
    top = next(y for y, r in enumerate(rows) if any(r))
    last = max(y for y, r in enumerate(rows) if any(r))
    hx = min(x for x, on in enumerate(rows[top + 1]) if on)
    out = []
    for y, row in enumerate(rows):
        line = []
        for x, on in enumerate(row):
            if not on:
                line.append(CLEAR)
                continue
            left = x and row[x - 1]
            right = x + 1 < len(row) and row[x + 1]
            r = y - top
            if r <= 3 or r == 4 and waits:
                c = 1 if r == 0 or r == 1 and x >= hx + 2 else 2 if x == hx + 3 else 4 if x > hx else 5
            elif r <= 7 or waits and r == 8:
                c = 4 if not left and not right else ramp(rows, x, y, SHIRT_D, SHIRT, SHIRT_L)
            elif r <= 9 and (left or right) or waits and r == 9:
                c = 10 if left else 9
            elif y >= last - 1 and not (y < last and rows[y + 1][x]):
                c = WHITE
            else:
                c = 4
            line.append(32 + c)
        out.append(line)
    return out


for n in range(8):
    save(f'boy/run{n}', boy(word(0xC009 + 2 * n)), PEOPLE)
save('boy/left', boy(word(0xC3B9), True), PEOPLE)
save('boy/right', boy(word(0xC4D5), True), PEOPLE)

rows = picture(0xBFA4)
save('ball/ball', [[(71 if x + y == 0 else 70 if x + y == 1 else 69) if on else CLEAR for x, on in enumerate(r)]
                   for y, r in enumerate(rows)], PEOPLE)
rows = picture(0xF979)
save('ball/shadow', [[65 if on or (x, y) == (1, 1) else CLEAR for x, on in enumerate(r)]
                     for y, r in enumerate(rows)], PEOPLE)
