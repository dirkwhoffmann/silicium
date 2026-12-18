// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "ShakeDetector.h"
#include "utl/chrono.h"
#include <cmath>

bool
ShakeDetector::isShaking(double dx)
{
    // Accumulate the travelled distance
    dxsum += std::abs(dx);

    // Only direction reversals matter
    if (dx * dxsign >= 0) return false;

    auto now = utl::u64(utl::Time::now().asNanoseconds());
    auto dt = now - lastTurn;
    dxsign = -dxsign;
    lastTurn = now;

    // A reversal belongs to a shake if the previous one was a short while ago
    if (dt >= 400 * 1000 * 1000) {

        // Time out. The user is not shaking the mouse
        dxturns = 0;
        dxsum = 0;
        return false;
    }

    // Eliminate jitter by demanding a long enough travel
    if (dxsum <= 400) return false;

    dxsum = 0;
    if (++dxturns <= 3) return false;

    dxturns = 0;
    return true;
}
