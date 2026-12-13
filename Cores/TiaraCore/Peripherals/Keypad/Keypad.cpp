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
#include "Keypad.h"
#include "Atari.h"

namespace tiara {

Keypad::Keypad(Atari& ref, ControlPort& pref) : SubComponent(ref, pref.objid), port(pref)
{
}

void
Keypad::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {

        string pressed;
        for (auto &it : KeypadKeyEnum::elements()) {
            if (isPressed(it)) pressed += (pressed.empty() ? "" : ", ") + string(KeypadKeyEnum::key(it));
        }
        os << tab("Pressed keys") << (pressed.empty() ? "none" : pressed) << std::endl;
    }
}

KeypadInfo
Keypad::cacheInfo() const
{
    {   SYNCHRONIZED

        return KeypadInfo { .keys = keys };
    }
}

bool
Keypad::isPulledDown(isize column) const
{
    // The left port is connected to the upper half of port A
    auto rows = objid == PORT_1 ? pia.getPA() >> 4 : pia.getPA();

    for (isize row = 0; row < 4; row++) {
        if (!GET_BIT(rows, row) && GET_BIT(keys, 3 * row + column)) return true;
    }
    return false;
}

i32
Keypad::getPotRate(isize nr) const
{
    // Each column has a small pull-up resistor
    return isPulledDown(nr) ? -POT_CHARGED : POT_CHARGED;
}

void
Keypad::setKey(KeypadKey key, bool value)
{
    REPLACE_BIT(keys, long(key), value);
    port.update();
}

}
