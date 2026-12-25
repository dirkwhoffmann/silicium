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

/* Cartridge with two 4 KB banks and hotspots outside the cartridge area
 *
 * The hotspots are located where the RAM and the registers of the PIA show up.
 * Not all address lines are decoded, so each of them exists several times.
 *
 *     Type           Hotspots        Used by
 *     -----------------------------------------------------------
 *     UA             0220, 0240      UA Limited
 *                    02C0, 02A0      Digivision
 *     0840           0800, 0840      EconoBanking
 *     0FA0           0FA0, 0FC0      JVP, Fotomania
 *
 * Digivision uses the mirrored addresses in reverse order. The programs on 0FA0
 * cartridges start in the second bank.
 */
template <u16 mask, u16 hotspot0, u16 hotspot1, u16 mirror0 = hotspot0, u16 mirror1 = hotspot1,
isize firstBank = 0>
class UACartridge final : public Cartridge {

    isize romSize(isize imageSize) const override { return 0x2000; }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<UACartridge>(*this); }

    void reset() override { Cartridge::reset(); bank[0] = firstBank; }

    u8 spy(u16 addr) const override { return readRom(bank[0], 0x1000, addr); }

    void snoop(u16 addr, u8 value, bool write) override
    {
        addr &= mask;

        if (addr == hotspot0 || addr == mirror0) bank[0] = 0;
        if (addr == hotspot1 || addr == mirror1) bank[0] = 1;
    }
};

}
