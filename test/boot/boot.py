#!/usr/bin/env python3
"""The start-up in pinesy-harness.

    boot.py             with the tape on the card: Layer 2 must have the loading screen
    boot.py download    without it, at real speed: the program must download it. Needs the internet

MP_HARNESS is the folder of pinesy-harness. MP_BUILD is release (or debug)."""
import os
import pathlib
import re
import subprocess
import sys

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / 'build' / 'test'
TAPE = ROOT / 'original' / 'MATCHPOI.TAP'

if 'MP_HARNESS' not in os.environ:
    sys.exit('MP_HARNESS is not set: the folder of pinesy-harness')
OUT.mkdir(parents=True, exist_ok=True)
nex = ROOT / 'build' / os.environ.get('MP_BUILD', 'release') / 'MatchPoint.nex'
download = sys.argv[1:] == ['download']
lines = [f'put {nex} /mp/mp.nex', 'autostart .cd "/mp"', 'autostart .nexload mp.nex', 'mame -sound none']
if download:
    lines += ['live cdn.nextbestnetwork.com', 'seconds 50', 'timeout 100', 'layer2 49 loading', f'check /mp/MATCHPOI.TAP {TAPE}']
else:
    lines += [f'put {TAPE} /mp/MATCHPOI.TAP', 'no-network', 'mame -nothrottle', 'seconds 12', 'timeout 60', 'layer2 11 loading']
scenario = OUT / f'mp-boot-{"download" if download else "card"}.scn'
scenario.write_text('\n'.join(lines) + '\n')
run = subprocess.run([sys.executable, os.path.join(os.environ['MP_HARNESS'], 'run.py'), str(scenario)],
                     capture_output=True, text=True)
where = re.search(r'run dir *(\S+)', run.stdout)
if not where:
    sys.exit(run.stdout + run.stderr)
where = pathlib.Path(where.group(1))
if download:
    found = [s for s in (where / 'summary.txt').read_text().splitlines() if 'MATCHPOI.TAP' in s and 'check' in s.lower()]
    print('\n'.join(found) or 'no result', where)
    sys.exit(run.returncode)
ram = (where / 'dump-loading-ram.bin').read_bytes()[:49152]
wrong = sum(a != b for a, b in zip(ram, Image.open(ROOT / 'art/loading/screen.png').tobytes()))
print(f'the loading screen: {wrong} pixels differ. {where}')
sys.exit(bool(wrong))
