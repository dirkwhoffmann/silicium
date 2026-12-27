// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "SiTypes.h"
#include "EmulationKey.h"
#include "utl/common.h"
#include <optional>

enum class GamepadType { None, Mouse, Joystick, Paddle };

// The additional buttons of a CD32 pad (the red button is the fire button)
enum class PadButton { Blue, Green, Yellow, Rewind, Forward, Play };

struct Gamepad {

    Q_GADGET

  public:

    // General
    QString name;
    GamepadType type { GamepadType::None };

    // SDL properties (the device itself is managed by rilib)
    QString sdlName;
    QString guidString;
    int sdlid = -1;
    int vendorId = -1;
    int productId = -1;
    int productVersion = -1;
    QString mapping;

    /* The mapping SDL supplied when this device was connected, before any
     * user override was applied. Kept so a customized device can be put back
     * the way it came, and so the UI can tell the two apart.
     */
    QString defaultMapping;

    // Emulation keys (up, down, left, right, fire, additional CD32 pad buttons)
    std::array<std::optional<EmulationKey>, 11> keys {};

    // Current joystick state, or the mouse buttons held down by a key (keyboard
    // emulated devices)
    bool state[5] {};

    // Current state of the sticks and buttons (devices managed by SDL). Keyboard
    // emulated devices only use the additional CD32 pad buttons.
    struct {

        bool stick[4] {};   // Up, down, left, right
        bool dpad[4] {};    // Up, down, left, right
        bool fire = false;  // Fire button of an ordinary joystick
        bool red = false;   // Fire button of a CD32 pad
        bool buttons[6] {}; // Other buttons of a CD32 pad (indexed by PadButton)

    } pad;

    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(GamepadType type MEMBER type)
    Q_PROPERTY(QString typeString READ typeString)
    Q_PROPERTY(int sdlid MEMBER sdlid)


    //
    // Pretty printing
    //

    QString typeString() const;
    QString mappingLogic() const;


    //
    // Emulation keys
    //

    bool hasEmulationKeys() const;
    std::optional<int> isEmulationKey(int key, int vkey) const;
};

Q_DECLARE_METATYPE(Gamepad)
