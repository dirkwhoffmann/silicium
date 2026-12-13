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

#include <cstdint>

// The controllers that are connected to both ports
enum class Controllers { NONE, JOYSTICKS, PADDLES, KEYPADS };

// State of the console switches and the controllers
struct Input {

    Controllers type = Controllers::JOYSTICKS;

    // Console switches
    bool reset = false;
    bool select = false;
    bool blackWhite = false;
    bool easy[2] = { };

    // Joysticks (up, down, left, right, fire)
    bool joystick[2][5] = { };

    // Paddles (time needed to charge the capacitor in scanlines, fire button)
    double lines[4] = { 190.5, 190.5, 190.5, 190.5 };
    bool button[4] = { };

    // Keypads (one bit per key)
    uint16_t keys[2] = { };
};
