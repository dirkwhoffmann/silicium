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
#include "utl/abilities/Reflectable.h"

namespace tiara {


//
// Enumerations
//

/* Machine setups used by the regression tests. They are frozen test fixtures.
 * Changing a fixture alters the test images and requires the reference images
 * to be regenerated.
 */
enum class RegressionScheme : long
{
    NTSC,
    PAL,
    SECAM
};

struct RegressionSchemeEnum : utl::Reflectable<RegressionSchemeEnum, RegressionScheme>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(RegressionScheme::SECAM);

    static const char *_key(RegressionScheme value)
    {
        switch (value) {

            case RegressionScheme::NTSC:   return "NTSC";
            case RegressionScheme::PAL:    return "PAL";
            case RegressionScheme::SECAM:  return "SECAM";
        }
        return "???";
    }
    static const char *help(RegressionScheme value)
    {
        switch (value) {

            case RegressionScheme::NTSC:   return "NTSC console";
            case RegressionScheme::PAL:    return "PAL console";
            case RegressionScheme::SECAM:  return "SECAM console";
        }
        return "???";
    }
};


//
// Structures
//

typedef struct
{
    i64 watchdog;                           ///< Watchdog timeout in CPU cycles
}
RegressionTesterConfig;

}
