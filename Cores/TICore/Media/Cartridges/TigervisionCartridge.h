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

/* Cartridge by Tigervision (3F), also with additional RAM (3E)
 *
 *     Area           Contents
 *     -----------------------------------------------------------
 *     000 - 7FF      Selectable bank (2 KB)
 *     800 - FFF      Last bank (2 KB)
 *
 * The bank number is written to address 3F. The original cartridge reacts to all
 * addresses up to 3F, which is why these games access the TIA at 40 - 7F.
 *
 * 3E is an extension for homebrew games with up to 32 KB of RAM. Writing to 3E
 * maps 1 KB of RAM into the first area, which is readable at 000 - 3FF and
 * writable at 400 - 7FF.
 */
template <bool hasRam>
class TigervisionCartridge final : public Cartridge {

    // The size is a multiple of 2 KB with up to 256 banks
    isize romSize(isize imageSize) const override
    {
        return std::clamp((imageSize + 0x400) / 0x800, isize(1), isize(256)) * 0x800;
    }
    isize ramSize() const override { return hasRam ? 0x8000 : 0; }

    isize banks() const { return rom.size / 0x800; }

    // Indicates whether the first area shows RAM bank number bank[1]
    bool ramEnabled() const { return hasRam && bank[2]; }
    isize ramCell(u16 addr) const { return bank[1] * 0x400 + (addr & 0x3FF); }
    static bool isWriteArea(u16 addr) { return (addr & 0xC00) == 0x400; }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<TigervisionCartridge>(*this); }

    u8 peek(u16 addr, u8 bus) override
    {
        if (ramEnabled() && isWriteArea(addr)) return ram[ramCell(addr)] = bus;

        return spy(addr);
    }

    u8 spy(u16 addr) const override
    {
        if (addr & 0x800) return readRom(banks() - 1, 0x800, addr);

        return ramEnabled() ? ram[ramCell(addr)] : readRom(bank[0], 0x800, addr);
    }

    void poke(u16 addr, u8 value) override
    {
        if (ramEnabled() && isWriteArea(addr)) ram[ramCell(addr)] = value;
    }

    void snoop(u16 addr, u8 value, bool write) override
    {
        addr &= 0x1FFF;

        if (!write || addr > 0x3F) return;

        if constexpr (hasRam) {

            if (addr == 0x3E) {

                bank[1] = value % 32;
                bank[2] = true;
                return;
            }
            if (addr != 0x3F) return;
        }

        bank[0] = value % banks();
        bank[2] = false;
    }
};

}
