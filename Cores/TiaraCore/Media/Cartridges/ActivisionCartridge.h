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

/* Cartridge by Activision (FE)
 *
 * This cartridge has no hotspots in its own address space. It monitors the stack
 * instead. If address 01FE is accessed, the program is about to enter or leave a
 * subroutine. In both cases, the next byte on the data bus is the upper half of
 * the new program counter. The banks are located at Dxxx and Fxxx, so bit 5
 * tells which one the program is heading for.
 *
 * Adapted from Jigo2600 (see Tests/ThirdParty/Jigo2600/COPYING)
 */
class ActivisionCartridge final : public Cartridge {

    isize romSize(isize imageSize) const override { return 0x2000; }

    // Indicates that address 01FE was accessed in the previous cycle
    isize &detected() { return bank[1]; }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<ActivisionCartridge>(*this); }

    u8 spy(u16 addr) const override { return readRom(bank[0], 0x1000, addr); }

    void snoop(u16 addr, u8 value, bool write) override
    {
        if (detected()) bank[0] = value & 0x20 ? 0 : 1;
        detected() = (addr & 0x1FFF) == 0x01FE;
    }
};

}
