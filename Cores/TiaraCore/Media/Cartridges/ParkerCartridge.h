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

/* Cartridge by Parker Brothers (E0)
 *
 *     Area           Contents                       Hotspots
 *     -----------------------------------------------------------
 *     000 - 3FF      Selectable bank (1 KB)         FE0 - FE7
 *     400 - 7FF      Selectable bank (1 KB)         FE8 - FEF
 *     800 - BFF      Selectable bank (1 KB)         FF0 - FF7
 *     C00 - FFF      Last bank (1 KB)
 */
class ParkerCartridge final : public Cartridge {

    isize romSize(isize imageSize) const override { return 0x2000; }

    void switchBank(u16 addr)
    {
        if (auto nr = (addr & 0xFFF) - 0xFE0; nr >= 0 && nr < 24) bank[nr / 8] = nr % 8;
    }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<ParkerCartridge>(*this); }

    u8 peek(u16 addr, u8 bus) override { switchBank(addr); return spy(addr); }
    void poke(u16 addr, u8 value) override { switchBank(addr); }

    u8 spy(u16 addr) const override
    {
        auto area = (addr >> 10) & 3;
        return readRom(area == 3 ? 7 : bank[area], 0x400, addr);
    }
};

}
