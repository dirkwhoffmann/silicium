// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <set>

/* Keeps the host machine from going to sleep while an emulator is running.
 * Each emulator instance calls preventSleep() when it enters the RUNNING state,
 * and allowSleep() when it leaves it or when its window is closed. The host
 * stays awake as long as at least one instance has a pending request. Both
 * functions are idempotent.
 */
class SleepGuard {

public:

    // Requests that the host stays awake on behalf of the given instance
    static void preventSleep(const void *owner);

    // Withdraws the request of the given instance, if there is one
    static void allowSleep(const void *owner);

private:

    // Informs the host about a change
    static void activate();
    static void deactivate();

    // The instances with a pending request
    static std::set<const void *> owners;
};
