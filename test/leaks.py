#!/usr/bin/env python3
"""Searches a NEX, and the files that git takes, for the original: runs of 16
bytes of its tape that are not all alike, and its texts.

    leaks.py [NEX]      build/release/MatchPoint.nex without it"""
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
RUN = 16
tape = (ROOT / 'original' / 'MATCHPOI.TAP').read_bytes()
runs = {tape[i:i + RUN]: i for i in range(len(tape) - RUN) if len(set(tape[i:i + RUN])) > 6}
texts = {t.strip() for t in re.findall(rb"[A-Z][A-Z' ,!]{11,40}", tape) if b' ' in t.strip()}
listed = subprocess.run(['git', 'ls-files', '-co', '--exclude-standard'], cwd=ROOT, capture_output=True, text=True).stdout
nex = pathlib.Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / 'build/release/MatchPoint.nex'
files = [nex] + [ROOT / f for f in listed.splitlines() if (ROOT / f).is_file()]
bad = 0
for path in files:
    data = path.read_bytes()
    found = next(((i, runs[data[i:i + RUN]]) for i in range(len(data) - RUN) if data[i:i + RUN] in runs), None)
    if found:
        print(f'{path}: offset {found[0]} has bytes of the tape, from {found[1]}')
        bad += 1
    for t in texts:
        if t in data:
            print(f'{path}: has the text {t.decode()!r}')
            bad += 1
print(len(files), 'files,', len(runs), 'runs,', len(texts), 'texts:', 'not clean' if bad else 'nothing of the original')
sys.exit(bool(bad))
