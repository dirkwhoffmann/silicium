// -----------------------------------------------------------------------------
// This file is part of Tiara
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "Cartridge.h"

namespace tiara {

/* Cartridge with several 4 KB banks
 *
 * Each bank has its own hotspot. The hotspots are located in a row, starting
 * with the one of the first bank. Most cartridges by Atari belong to this
 * category. The optional RAM is located at the beginning, where the area for
 * writing is followed by the area for reading.
 */
template <isize banks, u16 hotspot, isize ramBytes = 0>
class AtariCartridge final : public Cartridge {

    isize romSize(isize imageSize) const override { return banks * 0x1000; }
    isize ramSize() const override { return ramBytes; }

    void switchBank(u16 addr)
    {
        if (auto nr = (addr & 0xFFF) - hotspot; nr >= 0 && nr < banks) bank[0] = nr;
    }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<AtariCartridge>(*this); }

    void reset() override { Cartridge::reset(); bank[0] = startBank(); }

    u8 peek(u16 addr, u8 bus) override
    {
        if ((addr & 0xFFF) < ramBytes) return ram[addr & (ramBytes - 1)] = bus;

        switchBank(addr);
        return spy(addr);
    }

    u8 spy(u16 addr) const override
    {
        if ((addr & 0xFFF) < 2 * ramBytes) return ram[addr & (ramBytes - 1)];

        return readRom(bank[0], 0x1000, addr);
    }

    void poke(u16 addr, u8 value) override
    {
        if ((addr & 0xFFF) < ramBytes) ram[addr & (ramBytes - 1)] = value;

        switchBank(addr);
    }
};

}
