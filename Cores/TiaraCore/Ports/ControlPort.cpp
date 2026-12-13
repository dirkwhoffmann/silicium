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
    if (config.device == ControlPortDevice::JOYSTICK) joystick.eofHandler();
}

u8
ControlPort::getPiaBits() const
{
    switch (config.device) {

        case ControlPortDevice::JOYSTICK:   return joystick.getPiaBits();
        case ControlPortDevice::PADDLES:    return paddle.getPiaBits();

        default:
            return 0xFF;
    }
}

u8
ControlPort::getTiaBits() const
{
    switch (config.device) {

        case ControlPortDevice::JOYSTICK:   return joystick.getTiaBits();
        case ControlPortDevice::KEYPAD:     return keypad.getTiaBits();

        default:
            return 0x80;
    }
}

i32
ControlPort::getPotRate(isize nr) const
{
    switch (config.device) {

        case ControlPortDevice::PADDLES:    return paddle.getPotRate(nr);
        case ControlPortDevice::KEYPAD:     return keypad.getPotRate(nr);

        default:
            return 0;
    }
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

        case Cmd::PADDLE_POS:       paddle.setPosition(cmd.paddle.nr, cmd.paddle.value); break;
        case Cmd::PADDLE_MOVE:      paddle.move(cmd.paddle.nr, cmd.paddle.value); break;
        case Cmd::PADDLE_BUTTON:    paddle.setButton(cmd.paddle.nr, cmd.paddle.value != 0.0); break;
        case Cmd::KEYPAD_KEY:       keypad.setKey(cmd.keypad.key, cmd.keypad.down); break;

        default:
            fatalError;
    }
}

}
