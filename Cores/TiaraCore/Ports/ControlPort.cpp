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
#include "Atari.h"
#include <array>

namespace tiara {

void
ControlPort::endFrame()
{
    if (device == ControlPortDevice::JOYSTICK) joystick.eofHandler();
}

void
ControlPort::update()
{
    pia.updatePA();
    tia.updateInpt();
}

void
ControlPort::processCommand(const Command &cmd)
{
    switch (cmd.type) {

        case Cmd::JOY_EVENT:         joystick.trigger(cmd.action.action); break;
        case Cmd::JOY_STATE:
        {
            auto unpack = [&](u32 shift) {

                auto bit = [&](u32 i) { return bool((cmd.joyState.state >> (shift + i)) & 1); };
                return std::array<bool, 5> { bit(0), bit(1), bit(2), bit(3), bit(4) };
            };
            joystick.trigger(unpack(0), unpack(8));
            break;
        }

        default:
            fatalError;
    }
}

}
