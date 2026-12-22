// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "config.h"
#include "SleepGuard.h"
#include <QtGlobal>

std::set<const void *> SleepGuard::owners;

void
SleepGuard::preventSleep(const void *owner)
{
    if (owners.insert(owner).second && owners.size() == 1) activate();
}

void
SleepGuard::allowSleep(const void *owner)
{
    if (owners.erase(owner) && owners.empty()) deactivate();
}

#if defined(Q_OS_MACOS)

#include <IOKit/pwr_mgt/IOPMLib.h>

namespace {
IOPMAssertionID assertionID = kIOPMNullAssertionID;
}

void
SleepGuard::activate()
{
    IOPMAssertionCreateWithName(
        kIOPMAssertionTypeNoIdleSleep,
        kIOPMAssertionLevelOn,
        CFSTR("Running an emulator"),
        &assertionID);
}

void
SleepGuard::deactivate()
{
    if (assertionID != kIOPMNullAssertionID) {
        IOPMAssertionRelease(assertionID);
        assertionID = kIOPMNullAssertionID;
    }
}

#elif defined(Q_OS_WIN)

#include <windows.h>

void
SleepGuard::activate()
{
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);
}

void
SleepGuard::deactivate()
{
    SetThreadExecutionState(ES_CONTINUOUS);
}

#else

// No sleep-prevention API hooked up for this platform yet.
void SleepGuard::activate() { }
void SleepGuard::deactivate() { }

#endif
