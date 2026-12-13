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

/// Keys of a keypad
enum class KeypadKey : long
{
    KEY_1, KEY_2, KEY_3,
    KEY_4, KEY_5, KEY_6,
    KEY_7, KEY_8, KEY_9,
    KEY_STAR, KEY_0, KEY_HASH
};

struct KeypadKeyEnum : utl::Reflectable<KeypadKeyEnum, KeypadKey> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(KeypadKey::KEY_HASH);

    static const char *_key(KeypadKey value)
    {
        switch (value) {

            case KeypadKey::KEY_1:      return "1";
            case KeypadKey::KEY_2:      return "2";
            case KeypadKey::KEY_3:      return "3";
            case KeypadKey::KEY_4:      return "4";
            case KeypadKey::KEY_5:      return "5";
            case KeypadKey::KEY_6:      return "6";
            case KeypadKey::KEY_7:      return "7";
            case KeypadKey::KEY_8:      return "8";
            case KeypadKey::KEY_9:      return "9";
            case KeypadKey::KEY_STAR:   return "STAR";
            case KeypadKey::KEY_0:      return "0";
            case KeypadKey::KEY_HASH:   return "HASH";
        }
        return "???";
    }

    static const char *help(KeypadKey value)
    {
        return "";
    }
};

//
// Structures
//

/// State of a keypad
typedef struct
{
    u16 keys;                               ///< Pressed keys (one bit per KeypadKey)
}
KeypadInfo;

}
