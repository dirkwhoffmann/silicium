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
// Structures
//

/// State of a pair of paddles
typedef struct
{
    double position[2];                     ///< Knob positions (-1.0 = left, 1.0 = right)
    bool button[2];                         ///< The fire button is pressed
}
PaddleInfo;

}
