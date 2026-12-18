// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "utl/types/Integers.h"

/* Detects a shaking mouse. The detector is fed with the horizontal movement of
 * the host mouse and reports a shake after four quick direction reversals with
 * a long enough travel in between. Same algorithm as the detectors of VCCore
 * and VACore, which VirtualC64 and vAmiga still use.
 */
class ShakeDetector {

    // Distance travelled since the last counted reversal
    double dxsum = 0.0;

    // Direction (1 or -1)
    double dxsign = 1.0;

    // Number of counted reversals
    utl::isize dxturns = 0;

    // Time of the latest reversal in nanoseconds
    utl::u64 lastTurn = 0;

public:

    // Feeds in a horizontal movement and checks for a shake
    bool isShaking(double dx);
};
