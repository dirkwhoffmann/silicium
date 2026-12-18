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

/* Cartridge by M-Network (E7)
 *
 *     Area           Contents                       Hotspots
 *     -----------------------------------------------------------
 *     000 - 7FF      Selectable bank (2 KB), or     FE0 - FE6
 *                    1 KB RAM                       FE7
 *     800 - 9FF      Selectable RAM (256 bytes)     FE8 - FEB
 *     A00 - FFF      Last bank (1.5 KB)
 *
 * In both RAM areas, the first half is for writing and the second for reading.
 */
class MNetworkCartridge final : public Cartridge {

    isize romSize(isize imageSize) const override { return 0x4000; }
    isize ramSize() const override { return 0x400 + 4 * 0x100; }

    // Maps an address to a RAM cell (-1 if it belongs to the Rom)
    isize ramCell(u16 addr) const
    {
        addr &= 0xFFF;

        if (addr < 0x800) return bank[0] == 7 ? addr & 0x3FF : -1;
        if (addr < 0xA00) return 0x400 + bank[1] * 0x100 + (addr & 0xFF);
        return -1;
    }

    static bool isWriteArea(u16 addr) { return addr & 0x800 ? !(addr & 0x100) : !(addr & 0x400); }

    void switchBank(u16 addr)
    {
        auto nr = (addr & 0xFFF) - 0xFE0;

        if (nr >= 0 && nr < 8) bank[0] = nr;
        if (nr >= 8 && nr < 12) bank[1] = nr - 8;
    }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<MNetworkCartridge>(*this); }

    u8 peek(u16 addr, u8 bus) override
    {
        if (auto cell = ramCell(addr); cell >= 0 && isWriteArea(addr)) return ram[cell] = bus;

        switchBank(addr);
        return spy(addr);
    }

    u8 spy(u16 addr) const override
    {
        if (auto cell = ramCell(addr); cell >= 0) return ram[cell];

        return readRom(addr & 0x800 ? 7 : bank[0], 0x800, addr);
    }

    void poke(u16 addr, u8 value) override
    {
        if (auto cell = ramCell(addr); cell >= 0 && isWriteArea(addr)) ram[cell] = value;

        switchBank(addr);
    }
};

}
