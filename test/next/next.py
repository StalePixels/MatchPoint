#!/usr/bin/env python3
"""The match on the Next beside the same rules on this computer.

    next.py             some matches of test/rules/rules.py, two at a time
    next.py NAME ...    those
    next.py -60 ...     with a display of 60 Hz

Runs the NEX in pinesy-harness from an SD card. Both must have the same state at
each picture. Run test/rules/rules.py first: it makes the keys and the program.

MP_HARNESS is the folder of pinesy-harness. MP_BUILD is release (or debug).
MP_PICTURES is the number of pictures, 1200 without it."""
import concurrent.futures
import os
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / 'build' / 'test'
sys.path.insert(0, str(ROOT / 'test/rules'))
from matches import BALL, FIELDS, MATCHES  # noqa: E402

SIXTY = '-60' in sys.argv
NAMES = ['show0', 'one1', 'two2', 'tie_break']
SIZES = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2}


def layout():
    """The places of the fields of game_t, from src/rules/rules.h."""
    text = re.sub(r'/\*.*?\*/', '', (ROOT / 'src/rules/rules.h').read_text(), flags=re.S)
    types = {}
    for body, name in re.findall(r'typedef struct \{(.*?)\} (\w+);', text, re.S):
        fields, at = {}, 0
        for kind, names in re.findall(r'(\w+) ([^;]+);', body):
            for n in names.split(','):
                n, many = re.match(r'\s*(\w+)(?:\[(\d+)\])?', n).groups()
                size = types[kind][1] if kind in types else SIZES[kind]
                for i in range(int(many or 1)):
                    inner = types[kind][0] if kind in types else {'': (0, size)}
                    for k, (o, s) in inner.items():
                        fields[n + (f'{i}' if many else '') + ('.' + k if k else '')] = (at + o, s)
                    at += size
        types[name] = (fields, at)
    return types['game_t']


GAME, SIZE = layout()


def state(line):
    frame, end, data = line.split()
    data = bytes.fromhex(data)

    def v(name):
        at, size = GAME[name]
        return int.from_bytes(data[at:at + size], 'little')
    s = [frame, end, v('x'), v('y'), v('z'), v('air_y')]
    for n in '01':
        s += [v(f'p{n}.flags'), v(f'p{n}.x'), v(f'p{n}.y'), '%x' % v(f'p{n}.body'), '%x' % v(f'p{n}.legs'),
              v(f'p{n}.turn'), v(f'p{n}.lean')]
    for n in '01':
        s += [v(f'score{n}.points'), v(f'score{n}.games'), v(f'score{n}.sets')]
    s += [v('flags'), v('server'), v('serve_keys'), v('crowd'), data[SIZE:].hex()]
    s += [v('aim_x'), v('aim_y'), v('clearance'), v('far_x'), v('far_y'), '%x' % v('curve')]
    return [str(a) for a in s]


def run(name):
    level, mode, sets, start, _, *score = MATCHES[name]
    score = (score + [0] * 4)[:4]
    build = ROOT / 'build' / os.environ.get('MP_BUILD', 'release')
    count = int(os.environ.get('MP_PICTURES', '1200'))
    keys = (OUT / f'{name}.keys').read_bytes()
    half = len(keys) // 2
    count = min(count, half)
    (OUT / f'next-{name}.keys').write_bytes(keys[:count] + keys[half:half + count])
    log = OUT / f'next-{name}.log'
    log.unlink(missing_ok=True)
    seconds = 30 + count * 1.3 / 50
    scenario = OUT / f'mp-{name}.scn'
    scenario.write_text('\n'.join([
        f'put {build}/MatchPoint.nex /mp/mp.nex', f'put {ROOT}/original/MATCHPOI.TAP /mp/MATCHPOI.TAP',
        'autostart .cd "/mp"', 'autostart .nexload mp.nex', 'no-network', 'mame -nothrottle -sound none',
        'keytiming 0.2 0.2', 'key 18 {ENTER}', 'key 20 {ENTER}', 'key 22 {ENTER}', 'key 24 {ENTER}',
        f'seconds {seconds:.0f}', 'timeout 100', '']))
    env = dict(os.environ, MP_MAP=str(build / 'tmp/MatchPoint.map'), MP_LOG=str(log), MP_KEYS=str(OUT / f'next-{name}.keys'),
               MP_CHOICE=f'{level} {mode} {sets - 1} 0', MP_START=' '.join(map(str, [start * 7919 + 12345, *score])),
               MP_SIZE=str(SIZE), MP_SCORE=str(GAME['score0.points'][0]),
               MP_60='1' if SIXTY else '',
               PINESY_HARNESS_PROBE=str(ROOT / 'test/next/next.lua'))
    done = subprocess.run([sys.executable, os.path.join(os.environ['MP_HARNESS'], 'run.py'), str(scenario)],
                          capture_output=True, text=True, env=env)
    where = re.search(r'run dir *(\S+)', done.stdout)
    where = where.group(1) if where else done.stdout[-300:] + done.stderr[-300:]
    lines = log.read_text().splitlines() if log.exists() else []
    if not lines:
        return False, f'{name}: no match came. {where}'
    host = subprocess.run([OUT / 'host', ROOT / 'original/MATCHPOI.TAP', str(level), str(mode), str(sets),
                           hex(start * 7919 + 12345), OUT / f'next-{name}.keys', *map(str, score)],
                          capture_output=True, text=True).stdout.splitlines()
    for n, line in enumerate(lines):
        here, there = state(line), host[n].split() if n < len(host) else []
        wrong = [f'{f} {a} not {b}' for f, a, b in zip(FIELDS, here, there) if a != b and f != 'frame'
                 and not (there[3] == '0' and f in BALL)]
        if wrong or not there:
            return False, f'{name}: picture {n} of {len(lines)}: {", ".join(wrong)}. {where}'
    return len(lines) == count, (f'{name}: {len(lines)} of {count} pictures the same, {state(lines[-1])[0]} frames, '
                                 f'{host[len(lines) - 1].split()[0]} in the rules. {where}')


if __name__ == '__main__':
    if 'MP_HARNESS' not in os.environ:
        sys.exit('MP_HARNESS is not set: the folder of pinesy-harness')
    good = True
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        for ok, text in pool.map(run, [a for a in sys.argv[1:] if a != '-60'] or NAMES):
            print('ok   ' if ok else 'WRONG', text, flush=True)
            good &= ok
    sys.exit(not good)
