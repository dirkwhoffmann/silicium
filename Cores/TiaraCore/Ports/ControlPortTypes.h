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
/// @file

#pragma once

#include "BasicTypes.h"

namespace tiara {

//
// Constants
//

/// Control port 1
static constexpr auto PORT_1 = 0;
/// Control port 2
static constexpr auto PORT_2 = 1;

/// Charge of a capacitor that is seen as 1 by the TIA (see ControlPort::getPotRate)
static constexpr i32 POT_CHARGED = 1 << 24;


//
// Enumerations
//

/// Control port device
enum class ControlPortDevice : long
{
    NONE,      ///< No device
    JOYSTICK,  ///< Joystick
    PADDLES,   ///< A pair of paddles
    KEYPAD     ///< Keypad with twelve keys
};

struct ControlPortDeviceEnum : utl::Reflectable<ControlPortDeviceEnum, ControlPortDevice> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ControlPortDevice::KEYPAD);

    static const char *_key(ControlPortDevice value)
    {
        switch (value) {

            case ControlPortDevice::NONE:      return "NONE";
            case ControlPortDevice::JOYSTICK:  return "JOYSTICK";
            case ControlPortDevice::PADDLES:   return "PADDLES";
            case ControlPortDevice::KEYPAD:    return "KEYPAD";
        }
        return "???";
    }

    static const char *help(ControlPortDevice value)
    {
        switch (value) {

            case ControlPortDevice::NONE:      return "No device";
            case ControlPortDevice::JOYSTICK:  return "Joystick";
            case ControlPortDevice::PADDLES:   return "Paddles";
            case ControlPortDevice::KEYPAD:    return "Keypad";
        }
        return "???";
    }
};

//
// Structures
//

/// Configuration of a control port
typedef struct
{
    ControlPortDevice device;               ///< Connected device
    bool autoDetect;                        ///< Connect the device that matches the cartridge
}
ControlPortConfig;

}
