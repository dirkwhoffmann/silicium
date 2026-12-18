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

/* Cartridge without any additional hardware
 *
 * The size is either 4 KB or a smaller power of two, in which case the Rom
 * shows up multiple times.
 */
template <isize size>
class PlainCartridge final : public Cartridge {

    static_assert(size > 0 && size <= 0x1000 && (size & (size - 1)) == 0);

    isize romSize(isize imageSize) const override { return size; }

public:

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<PlainCartridge>(*this); }
    u8 spy(u16 addr) const override { return rom[addr & (size - 1)]; }
};

}
