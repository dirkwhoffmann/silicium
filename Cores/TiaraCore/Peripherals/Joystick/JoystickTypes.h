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

#include "Infrastructure/BasicTypes.h"

namespace tiara {

//
// Enumerations
//

/// Gamepad / Joystick event
enum class GamePadAction : long
{
    PULL_UP,       ///< Pull the joystick up
    PULL_DOWN,     ///< Pull the joystick down
    PULL_LEFT,     ///< Pull the joystick left
    PULL_RIGHT,    ///< Pull the joystick right
    PRESS_FIRE,    ///< Press the joystick button
    RELEASE_X,     ///< Move back to neutral horizontally
    RELEASE_Y,     ///< Move back to neutral vertically
    RELEASE_XY,    ///< Move back to neutral
    RELEASE_FIRE   ///< Release the joystick button
};

struct GamePadActionEnum : utl::Reflectable<GamePadActionEnum, GamePadAction> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(GamePadAction::RELEASE_FIRE);

    static const char *_key(GamePadAction value)
    {
        switch (value) {

            case GamePadAction::PULL_UP:        return "PULL_UP";
            case GamePadAction::PULL_DOWN:      return "PULL_DOWN";
            case GamePadAction::PULL_LEFT:      return "PULL_LEFT";
            case GamePadAction::PULL_RIGHT:     return "PULL_RIGHT";
            case GamePadAction::PRESS_FIRE:     return "PRESS_FIRE";
            case GamePadAction::RELEASE_X:      return "RELEASE_X";
            case GamePadAction::RELEASE_Y:      return "RELEASE_Y";
            case GamePadAction::RELEASE_XY:     return "RELEASE_XY";
            case GamePadAction::RELEASE_FIRE:   return "RELEASE_FIRE";
        }
        return "???";
    }

    static const char *help(GamePadAction value)
    {
        return "";
    }
};

//
// Structures
//

/// Configuration of a joystick
typedef struct
{
    bool autofire;                          ///< Autofire
    bool autofireBursts;                    ///< Burst mode
    isize autofireBullets;                  ///< Number of bullets per burst
    isize autofireDelay;                    ///< Autofire delay (in frames)
}
JoystickConfig;

/// State of a joystick
typedef struct
{
    bool button;                            ///< The fire button is pressed
    int axisX;                              ///< Horizontal axis (-1 left, 0 neutral, 1 right)
    int axisY;                              ///< Vertical axis (-1 up, 0 neutral, 1 down)
}
JoystickInfo;

}
