"""The original game in SkoolKit's simulator of a 48K Spectrum."""
import os
import pathlib

import skoolkit
from skoolkit.ccmiosimulator import CCMIOSimulator
from skoolkit.simutils import PC, SP, T, from_memory

ROOT = pathlib.Path(__file__).resolve().parents[2]
ROM = os.path.join(os.path.dirname(skoolkit.__file__), 'resources', '48.rom')
FIRST, OFFSET, START = 0x5C6B, 7045, 0xD027
FRAME = 69888
ROWS = ['^ZXCV', 'ASDFG', 'QWERT', '12345', '09876', 'POIUY', '\nLKJH', ' $MNB']
KEYS = {c: (r, b) for r, row in enumerate(ROWS) for b, c in enumerate(row)}


class Original:
    border = 7

    def __init__(self, frames=0):
        ram = [0] * 65536
        ram[:16384] = open(ROM, 'rb').read()
        self.down = set()
        self.out = []
        self.sim = from_memory(CCMIOSimulator, ram, {'PC': 0}, {'iff': 1}, {'fast_djnz': False, 'fast_ldir': False})
        self.sim.set_tracer(self)
        self.ram, self.registers = self.sim.memory, self.sim.registers
        self.at = 0
        self.run_to(0x12A9, 4)                  # the ROM has started
        tape = (ROOT / 'original' / 'MATCHPOI.TAP').read_bytes()
        self.ram[FIRST:0x10000] = tape[OFFSET:OFFSET + 0x10000 - FIRST]
        self.ram[0x5C78] = frames               # the seed of the random numbers
        self.at = START
        self.registers[SP] = 0x5BCC

    def read_port(self, registers, port):
        if port & 1:
            return 0xFF
        v = 0x1F
        for row, bit in self.down:
            if not port >> (8 + row) & 1:
                v &= ~(1 << bit)
        return v | 0xA0

    def write_port(self, registers, port, value, *rest):
        if not port & 1:
            self.out.append((registers[T], value))

    def run_to(self, stop, seconds=5):
        """Runs to an address, or for some seconds of the machine. True: it got there."""
        self.sim.trace(self.at, stop, 0, self.registers[T] + int(seconds * 3500000), True, None, None,
                       [0] * 8, None, None)
        self.at = self.registers[PC]
        return self.at == stop

    def frames(self, n):
        self.run_to(-1, n * FRAME / 3500000)

    def time(self):
        return self.registers[T]

    def press(self, key, hold=6, gap=6):
        self.down = {KEYS[key]}
        self.frames(hold)
        self.down = set()
        self.frames(gap)

    def word(self, at):
        return self.ram[at] | self.ram[at + 1] << 8
