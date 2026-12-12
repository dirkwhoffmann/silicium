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
#include "ControlPort.h"

namespace tiara {

ControlPort::ControlPort(Atari &ref, isize id) : SubComponent(ref, id)
{
    assert(id == PORT_1 || id == PORT_2);

    subComponents = std::vector<CoreComponent *> {

        &joystick
    };
}

void
ControlPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {

        os << tab("Port Nr");
        os << dec(objid) << std::endl;
        os << tab("Connected device");
        os << ControlPortDeviceEnum::key(device) << std::endl;
    }
}

}
