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

#include "tiaraconfig.h"
#include "Cartridge.h"
#include "PlainCartridge.h"

namespace tiara {

bool
Cartridge::isSupported(CartType type)
{
    return make(type) != nullptr;
}

std::unique_ptr<Cartridge>
Cartridge::make(CartType type)
{
    switch (type) {

        case CartType::A26_2K:  return std::make_unique<PlainCartridge<0x0800>>();
        case CartType::A26_4K:  return std::make_unique<PlainCartridge<0x1000>>();

        default:
            return nullptr;
    }
}

std::unique_ptr<Cartridge>
Cartridge::make(CartType type, std::span<const u8> image)
{
    auto result = make(type);

    if (result) {

        // Image files may be a little too short or too long
        result->rom.init(result->romSize(), 0);
        std::copy_n(image.begin(), std::min(isize(image.size()), result->rom.size), result->rom.ptr);
    }

    return result;
}

}
