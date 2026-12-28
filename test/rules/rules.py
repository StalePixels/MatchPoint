#!/usr/bin/env python3
"""Plays the same match in the original and in src/rules, with the same keys and
the same random numbers, and compares the state at every picture.

    rules.py            all matches of MATCHES, side by side
    rules.py NAME ...   some of them

Needs SkoolKit, a C compiler, and the original in original/."""
import concurrent.futures
import os
import pathlib
import random
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from matches import BALL, FIELDS, MATCHES  # noqa: E402
from original import FRAME, KEYS, ROOT, Original  # noqa: E402

OUT = ROOT / 'build' / 'test'
TAPE = ROOT / 'original' / 'MATCHPOI.TAP'
SHOW = 0xF01C                   # the original draws a player
def state(o, start):
    m = o.ram
    s = [(o.time() - start) // FRAME, m[0x8E7F], m[0x8E65], m[0x8E66], m[0x8E73], m[0x8E68]]
    for n in (0, 1):
        p, q = 0x8EAD + n, 0x8F76 + 14 * n
        s += [m[p], m[q + 2], m[q + 3], '%x' % (m[p + 0x14] | m[p + 0x16] << 8), '%x' % (m[p + 0x10] | m[p + 0x12] << 8),
              m[p + 0xA], m[p + 0xC]]
    for n in (0, 1):
        s += [m[0x8EC5 + n], m[0x8EC7 + n], m[0x8EC9 + n]]
    s += [m[0x8E56], m[0x8E83], m[0x8E75], m[0x9A38], '%08x' % (o.word(0x9A67) | o.word(0x9A69) << 16)]
    s += [m[0x8E62], m[0x8E63], m[0x8E74], m[0x8E69], m[0x8E6A], '%x' % o.word(0x8E91)]
    return [str(v) for v in s]


def bot(o, side, rng):
    """Keys for a side: 1 left, 2 right, 4 down, 8 up, 16 fire."""
    m = o.ram
    q = 0x8F76 + 14 * m[0x8E58 + side]
    x, y, ball, air = m[q + 2], m[q + 3], m[0x8E65], m[0x8E68]
    if m[0x8E56] & 0x20 and not m[0x8E56] & 8:
        k = rng.choice((0, 0, 0, 1, 2, 4, 8)) if rng.random() < .2 else 0
        return k | (16 if rng.random() < .03 else 0)
    k = 1 if ball < x + 2 else 2 if ball > x + 18 else 0
    if rng.random() < .25:
        k |= rng.choice((4, 8))
    if rng.random() < .1:
        k = rng.choice((0, 1, 2, 4, 8))
    if abs(ball - x - 10) < 24 and abs(air - y - 6) < 16 and rng.random() < .5:
        k |= 16
    return k


def down(one, two):
    return {KEYS[c] for k, row in ((one, '12345'), (two, '67890')) for n, c in enumerate(row) if k >> n & 1}


def original(match, keys_file):
    level, mode, sets, start, count, *score = match
    o = Original(start)
    o.frames(50)
    o.ram[0x99E1:0x99E5] = [level, mode, sets - 1, 0]
    o.press('\n')
    o.frames(20)
    o.press('\n')
    o.frames(60)
    o.down = {KEYS['\n']}
    if not mode:
        o.frames(6)
        o.down = set()
    if not o.run_to(0xD09F, 40):
        sys.exit('the original did not start its match')
    o.down = set()
    for n, v in enumerate(score):
        o.ram[0x8EC7 + n] = v
    seed = o.word(0x9A67) | o.word(0x9A69) << 16
    rng, begin, log, one, two = random.Random(start), o.time(), [], [0], [0]
    for _ in range(count):
        if not o.run_to(SHOW, 8):
            # It waits until the players let go of two keys.
            o.down = down(one[-1] & 15, two[-1] & ~1)
            if not o.run_to(SHOW, 20):
                break
        if o.ram[0x8E56] & 0x80:
            break
        log.append(state(o, begin))
        one.append(bot(o, 0, rng) if mode else 0)
        two.append(bot(o, 1, rng) if mode > 1 else 0)
        o.down = down(one[-1], two[-1])
        o.run_to(-1, 20 / 3.5e6)
    keys_file.write_bytes(bytes(one[:len(log)]) + bytes(two[:len(log)]))
    return seed, log


def play(name):
    match = MATCHES[name]
    level, mode, sets, _, _, *score = match
    keys = OUT / f'{name}.keys'
    seed, log = original(match, keys)
    run = subprocess.run([OUT / 'host', TAPE, str(level), str(mode), str(sets), hex(seed), keys]
                         + [str(v) for v in (score + [0] * 4)[:4]], capture_output=True, text=True, timeout=60)
    ours = [line.split() for line in run.stdout.splitlines()]
    for n, there in enumerate(log):
        here = ours[n] if n < len(ours) else []
        if len(here) != len(there):
            return False, f'{name}: src/rules ends at picture {n} of {len(log)}'
        wrong = [f'{f} {a} not {b}' for f, a, b in zip(FIELDS, here, there)
                 if a != b and f != 'frame' and not (here[3] == '0' and f in BALL)]
        if wrong:
            return False, f'{name}: picture {n} of {len(log)}: {", ".join(wrong)}'
    last = log[-1]
    return True, f'{name}: {len(log)} pictures the same, {last[0]} frames there, {ours[len(log) - 1][0]} here'


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    sources = [str(p) for p in sorted((ROOT / 'src/rules').glob('*.c'))]
    subprocess.run([os.environ.get('CC', 'cc'), '-std=c99', '-Wall', '-Wextra', '-O2', f'-I{ROOT / "src"}', '-o', OUT / 'host',
                    ROOT / 'test/rules/host.c', *sources], check=True)
    good = True
    with concurrent.futures.ProcessPoolExecutor(4) as pool:
        for ok, text in pool.map(play, sys.argv[1:] or MATCHES):
            print('ok   ' if ok else 'WRONG', text, flush=True)
            good &= ok
    sys.exit(not good)
