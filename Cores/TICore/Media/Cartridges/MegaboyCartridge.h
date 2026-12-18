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

/* Cartridge by Dynacom (F0)
 *
 * The Rom has sixteen 4 KB banks, but only a single hotspot (FF0). Each access
 * selects the next bank.
 */
class MegaboyCartridge final : public Cartridge {

    isize romSize(isize imageSize) const override { return 0x10000; }

    void switchBank(u16 addr) { if ((addr & 0xFFF) == 0xFF0) bank[0] = (bank[0] + 1) % 16; }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<MegaboyCartridge>(*this); }

    u8 peek(u16 addr, u8 bus) override { switchBank(addr); return spy(addr); }
    u8 spy(u16 addr) const override { return readRom(bank[0], 0x1000, addr); }
    void poke(u16 addr, u8 value) override { switchBank(addr); }
};

}
