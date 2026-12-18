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
#include "Paddle.h"
#include "Atari.h"
#include <algorithm>

namespace tiara {

Paddle::Paddle(Atari& ref, ControlPort& pref) : SubComponent(ref, pref.objid), port(pref)
{
}

void
Paddle::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {

        for (isize i = 0; i < 2; i++) {

            auto nr = std::to_string(i + 1);
            os << tab("Position " + nr) << flt(position[i]) << std::endl;
            os << tab("Button " + nr) << bol(button[i]) << std::endl;
        }
    }
}

PaddleInfo
Paddle::cacheInfo() const
{
    PaddleInfo result = { };

    {   SYNCHRONIZED

        for (isize i = 0; i < 2; i++) {

            result.position[i] = position[i];
            result.button[i] = button[i];
        }
    }

    return result;
}

u8
Paddle::getPiaBits() const
{
    u8 result = 0xFF;

    // The buttons are wired to the pins for right and left
    isize shift = objid == PORT_1 ? 4 : 0;

    if (button[0]) CLR_BIT(result, shift + 3);
    if (button[1]) CLR_BIT(result, shift + 2);

    return result;
}

i32
Paddle::getPotRate(isize nr) const
{
    // Scanlines needed to charge the capacitor via the highest resistance
    constexpr double maxLines = 380.0;

    // The resistance decreases if the knob is turned to the right
    auto lines = std::max(1.0, maxLines * (1.0 - position[nr]) / 2.0);

    return i32(double(POT_CHARGED) / lines) + 1;
}

void
Paddle::setPosition(isize nr, double value)
{
    assert(nr == 0 || nr == 1);

    position[nr] = std::clamp(value, -1.0, 1.0);
}

void
Paddle::setButton(isize nr, bool value)
{
    assert(nr == 0 || nr == 1);

    button[nr] = value;
    port.update();
}

}
