#!/usr/bin/env python3
# -----------------------------------------------------------------------------
# This file is part of Silicium
#
# Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
# Licensed under the GNU General Public License v3
#
# See https://www.gnu.org for license information
# -----------------------------------------------------------------------------

"""Packs a C64 program into a cartridge file (Magic Desk format).

Showcases on disk need the ROM of a VC1541, which is not free. A cartridge runs
with the free C64 ROMs. It copies the unmodified program into the RAM, turns
itself off, and jumps to the entry point.

The showcases have been created with the following commands:

    prg2crt.py gladsheim.prg gladsheim.crt --name GLADSHEIM --entry 0x080D
    prg2crt.py tinybubble.prg tinybubbles.crt --name "TINY BUBBLES" --entry 0x0120 --sp 0xF9

The entry point of a BASIC program is the address in its SYS command. Programs
must not overlap with the loader at $C000 - $C0FF.
"""

import argparse
import struct

BANK = 0x2000           # Size of a ROM bank, visible at $8000 - $9FFF
BANKS = 4               # Number of ROM banks
PAYLOAD = 0x200         # Location of the program inside the first bank
LOADER = 0xC000         # Location of the copy routine in RAM


class Code:
    """A tiny assembler. Labels are resolved in a second pass."""

    def __init__(self, origin, labels=None):

        self.origin, self.labels, self.found, self.data = origin, labels or {}, {}, bytearray()

    def label(self, name): self.found[name] = self.origin + len(self.data)
    def raw(self, *values): self.data += bytes(values)
    def imm(self, opcode, value): self.raw(opcode, value & 0xFF)
    def abs(self, opcode, addr): self.raw(opcode, addr & 0xFF, addr >> 8)
    def at(self, name): return self.labels.get(name, self.origin)
    def bne(self, name): self.raw(0xD0, (self.at(name) - self.origin - len(self.data) - 2) & 0xFF)


def assemble(origin, func):

    first = Code(origin); func(first)
    second = Code(origin, first.found); func(second)
    return bytes(second.data)


def startup(c):
    """Runs after a reset with the cartridge visible at $8000"""

    c.raw(0x09, 0x80, 0x09, 0x80)               # Cold start and NMI vector
    c.raw(0xC3, 0xC2, 0xCD, 0x38, 0x30)         # CBM80
    c.raw(0x78, 0xD8)                           # SEI, CLD
    c.raw(0xA2, 0xFF, 0x9A)                     # LDX #$FF, TXS
    c.abs(0x20, 0xFF84)                         # JSR IOINIT
    c.abs(0x20, 0xFF87)                         # JSR RAMTAS
    c.abs(0x20, 0xFF8A)                         # JSR RESTOR
    c.abs(0x20, 0xFF81)                         # JSR CINT
    c.raw(0x78, 0xA2, 0x00)                     # SEI, LDX #0
    c.label('loop')
    c.abs(0xBD, 0x8100)                         # LDA $8100,X
    c.abs(0x9D, LOADER)                         # STA LOADER,X
    c.raw(0xE8)                                 # INX
    c.bne('loop')
    c.abs(0x4C, LOADER)                         # JMP LOADER


def loader(c, start, end, entry, sp):
    """Runs in RAM, because it switches the ROM banks. It uses no memory
    outside of its own page. A program may cover the zero page and the stack."""

    c.imm(0xA9, 0); c.abs(0x8D, 0xDE00)         # Select the first bank
    c.label('loop')
    c.label('src'); c.abs(0xAD, 0x8000 + PAYLOAD)   # LDA src
    c.label('dst'); c.abs(0x8D, start)          # STA dst
    c.abs(0xEE, c.at('src') + 1)                # Increment the source address
    c.bne('next')
    c.abs(0xEE, c.at('src') + 2)
    c.abs(0xAD, c.at('src') + 2)
    c.imm(0xC9, 0xA0)
    c.bne('next')
    c.imm(0xA9, 0x80)                           # Proceed with the next bank
    c.abs(0x8D, c.at('src') + 2)
    c.abs(0xEE, c.at('bank') + 1)
    c.label('bank'); c.imm(0xA9, 0)
    c.abs(0x8D, 0xDE00)
    c.label('next')
    c.abs(0xEE, c.at('dst') + 1)                # Increment the target address
    c.bne('check')
    c.abs(0xEE, c.at('dst') + 2)
    c.label('check')
    c.abs(0xAD, c.at('dst') + 1); c.imm(0xC9, end & 0xFF); c.bne('loop')
    c.abs(0xAD, c.at('dst') + 2); c.imm(0xC9, end >> 8); c.bne('loop')
    c.imm(0xA9, 0x80); c.abs(0x8D, 0xDE00)      # Turn the cartridge off
    if start == 0x0801:                         # Set up the BASIC pointers
        c.imm(0xA9, 0); c.abs(0x8D, 0x0800)
        c.imm(0xA9, end); c.imm(0x85, 0x2D)
        c.imm(0xA9, end >> 8); c.imm(0x85, 0x2E)
    c.imm(0xA2, sp); c.raw(0x9A, 0x58)          # LDX #sp, TXS, CLI
    c.abs(0x4C, entry)                          # JMP entry


def pack(prg, name, entry, sp):

    start, body = prg[0] | prg[1] << 8, prg[2:]
    end = start + len(body)

    if start < LOADER + 0x100 and end > LOADER: raise SystemExit('The program overlaps with the loader')
    if end > 0x10000: raise SystemExit('The program is too large')
    if PAYLOAD + len(body) > BANK * BANKS: raise SystemExit('The program does not fit into the cartridge')

    first = assemble(0x8000, startup)
    second = assemble(LOADER, lambda c: loader(c, start, end, entry, sp))
    if len(first) > 0x100 or len(second) > 0x100: raise SystemExit('The loader is too large')

    rom = first.ljust(0x100, b'\xFF') + second.ljust(0x100, b'\xFF') + body
    rom = rom.ljust(BANK * BANKS, b'\xFF')

    # File header: hardware type 19 (Magic Desk), EXROM = 0, GAME = 1
    crt = b'C64 CARTRIDGE   ' + struct.pack('>IHHBB6x', 0x40, 0x0100, 19, 0, 1)
    crt += name.upper().encode('ascii')[:32].ljust(32, b'\0')

    for bank in range(BANKS):
        crt += b'CHIP' + struct.pack('>IHHHH', BANK + 0x10, 0, bank, 0x8000, BANK)
        crt += rom[bank * BANK:(bank + 1) * BANK]

    return crt


if __name__ == '__main__':

    number = lambda s: int(s, 0)
    parser = argparse.ArgumentParser(description='Packs a C64 program into a cartridge file.')
    parser.add_argument('prg')
    parser.add_argument('crt')
    parser.add_argument('--name', required=True, help='title in the cartridge header')
    parser.add_argument('--entry', required=True, type=number, help='address to jump to')
    parser.add_argument('--sp', default=0xF6, type=number, help='initial stack pointer')
    args = parser.parse_args()

    with open(args.prg, 'rb') as f: data = f.read()
    data = pack(data, args.name, args.entry, args.sp)
    with open(args.crt, 'wb') as f: f.write(data)
