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

#include "BasicTypes.h"

namespace tiara {

//
// Enumerations
//

enum class Class : long
{
    Generic,
    
    // Components
    Atari,
    CPU,
    Emulator,
    Host,
    LogicAnalyzer,
    Memory,
    PIA,
    RemoteManager,
    RetroShell,
    TIA,
    XRay,
    
    // Ports
    AudioPort,
    CartPort,
    ControlPort,
    VideoPort,
    
    // Peripherals
    Cartridge,
    Joystick,
    Keypad,
    Monitor,
    Paddle,

    // Misc
    RegressionTester
};

}
