#!/usr/bin/env python3
"""Decodes every item of map.json from the original file to build/map/, and
stops at an error. Then it lists the bytes of the file that are in no item."""
import json
import pathlib
import sys

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2]
FILE = (ROOT / 'original' / 'MATCHPOI.TAP').read_bytes()
OUT = ROOT / 'build' / 'map' / 'items'
items = json.loads((ROOT / 'tools/map/map.json').read_text())
at_address = {}
faults = []


def fault(item, why):
    faults.append(f'{item["id"]}: {why}')


def image(item, rows):
    im = Image.new('1', (len(rows[0]), len(rows)))
    im.putdata([p for r in rows for p in r])
    path = OUT / (item['id'].replace('/', '_') + '.png')
    im.save(path)


def bitmap(data, width, height):
    return [[data[y * width + x // 8] >> (7 - x % 8) & 1 for x in range(width * 8)] for y in range(height)]


def screen(data):
    return [[data[((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2) + x // 8] >> (7 - x % 8) & 1
             for x in range(256)] for y in range(192)]


OUT.mkdir(parents=True, exist_ok=True)
used = [None] * len(FILE)
for item in items:
    piece = item['pieces'][0]
    first, end = piece['offset'], piece['offset'] + piece['length']
    if end > len(FILE):
        fault(item, 'is outside the file')
        continue
    for n in range(first, end):
        if used[n]:
            fault(item, f'shares its byte {n} with {used[n]}')
            break
        used[n] = item['id']
    if 'address' in item:
        at_address[int(item['address'], 16)] = item

for item in items:
    piece = item['pieces'][0]
    data = FILE[piece['offset']:piece['offset'] + piece['length']]
    kind = item['kind']
    if kind == 'bitmap':
        if item['width_bytes'] * item['height'] != len(data):
            fault(item, 'has another length than its size')
        rows = bitmap(data, item['width_bytes'], item['height'])
        if not any(map(any, rows)):
            fault(item, 'is empty')
        image(item, rows)
    elif kind == 'screen':
        image(item, screen(data))
    elif kind == 'cut_rows':
        at, whole = 0, b''
        for _ in range(item['rows']):
            left, right = data[at], data[at + 1]
            n = 32 - left - right
            if n < 0:
                fault(item, f'has a wrong row at {at}')
                break
            whole += bytes(left) + data[at + 2:at + 2 + n] + bytes(right)
            at += 2 + n
        if at != len(data):
            fault(item, f'ends at {at}, not at {len(data)}')
        else:
            image(item, screen(whole))
    elif kind == 'font5':
        rows = [[data[c * 5 + y] >> (3 - x) & 1 if x < 4 else 0 for c in range(item['count']) for x in range(4)]
                for y in range(5)]
        image(item, rows)
    elif kind == 'places':
        for n in range(0, len(data), 2):
            to = data[n] | data[n + 1] << 8
            if to > 1 and to not in at_address:
                fault(item, f'entry {n // 2} leads to {to:04X}, which is no item')
    elif kind in ('text', 'texts'):
        text = ''.join(chr(c) if 32 <= c < 127 else '\n' if not c else f'[{c}]' for c in data)
        (OUT / (item['id'].replace('/', '_') + '.txt')).write_text(text)
    elif kind == 'zeros' and any(data):
        fault(item, 'is not all zeros')

for f in faults:
    print('FAULT', f)
n = 0
while n < len(FILE):
    if used[n]:
        n += 1
        continue
    first = n
    while n < len(FILE) and not used[n]:
        n += 1
    where = f' (0x{first - 7045 + 0x5C6B:04X})' if first >= 7045 else ''
    print(f'in no item: {first} to {n - 1}, {n - first} bytes{where}: {FILE[first:first + 12].hex(" ")}')
print(len(items), 'items,', len(faults), 'faults')
sys.exit(bool(faults))
