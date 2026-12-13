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

/* Cartridge with several independent games
 *
 * A program can't switch between the games. The cartridge moves on to the next
 * one each time the console is switched on.
 */
template <isize games, isize gameSize>
class MultiCartridge final : public Cartridge {

    static_assert(gameSize <= 0x1000);

    isize romSize(isize imageSize) const override { return games * gameSize; }

public:

    // The first reset selects the first game
    MultiCartridge() { bank[0] = games - 1; }

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<MultiCartridge>(*this); }

    void reset() override { bank[0] = (bank[0] + 1) % games; }
    u8 spy(u16 addr) const override { return readRom(bank[0], gameSize, addr); }
};

}
