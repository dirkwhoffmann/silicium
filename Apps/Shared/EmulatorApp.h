// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Assets.h"
#include "MachineController.h"
#include <QString>

/* The startup code of the emulators (SiC64, SiAmiga, and Si2600).
 *
 * An emulator describes itself in main.cpp and calls run(), which does
 * everything the emulators have in common.
 */
struct EmulatorApp {

    // The name of the app
    QString name;

    // Shown below the name if the RVM couldn't be opened
    QString tagline;

    // The icon of the app
    Assets::Icon icon;

    // The QML module of the app and the file of its main window in there
    QString module;
    QString window;

    // Registers the types that only this app has, including its controller
    void (*registerTypes)();

    // Returns the controller. It must not be called before run() has created the
    // Qt application, because the controller depends on it.
    MachineController &(*controller)();

    // Runs the app and returns its exit code
    int run(int argc, char *argv[]) const;
};
