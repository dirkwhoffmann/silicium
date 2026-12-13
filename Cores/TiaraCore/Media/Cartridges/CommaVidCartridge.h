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

/* Cartridge by CommaVid (CV)
 *
 *     Area           Contents
 *     -----------------------------------------------------------
 *     000 - 3FF      1 KB RAM (for reading)
 *     400 - 7FF      1 KB RAM (for writing)
 *     800 - FFF      2 KB Rom
 */
class CommaVidCartridge final : public Cartridge {

    isize romSize(isize imageSize) const override { return 0x800; }
    isize ramSize() const override { return 0x400; }

    static bool isWriteArea(u16 addr) { return (addr & 0xC00) == 0x400; }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<CommaVidCartridge>(*this); }

    u8 peek(u16 addr, u8 bus) override
    {
        return isWriteArea(addr) ? ram[addr & 0x3FF] = bus : spy(addr);
    }

    u8 spy(u16 addr) const override
    {
        return addr & 0x800 ? readRom(0, 0x800, addr) : ram[addr & 0x3FF];
    }

    void poke(u16 addr, u8 value) override
    {
        if (isWriteArea(addr)) ram[addr & 0x3FF] = value;
    }
};

}
