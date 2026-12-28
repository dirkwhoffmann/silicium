// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Images/RVM/RVMTypes.h"

#include <QObject>
#include <QUrl>
#include <QVariant>

using retro::vault::Platform;

/* The emulator apps a virtual machine can be launched in.
 *
 * Each platform has a built-in app (SiC64, SiAmiga, Si2600) that ships with Silicium.
 * Alternatively, the user can select any executable, e.g. a standalone
 * emulator such as vAmiga or VirtualC64. Whether that app can run virtual
 * machines is up to the app; it reports an error if it can't.
 *
 * The choice is stored in the preferences (c64Executable, amigaExecutable,
 * atariExecutable):
 *
 *   ""                The built-in app. The plain names of the built-in apps
 *                     ("SiC64", "SiAmiga", "Si2600") mean the same.
 *   An absolute path  An executable or an app bundle.
 *   Any other name    An executable inside of Silicium or next to it.
 */
class Backends : public QObject {

    Q_OBJECT

public:

    static Backends &instance();

    // Returns the executable that is launched for a platform. Throws if the
    // configured executable doesn't exist.
    static QString resolve(Platform platform, const QString &value);

    // Checks whether a value denotes the built-in app
    Q_INVOKABLE bool isBuiltIn(const QString &platform, const QString &value) const;

    // Returns the name of the built-in app
    Q_INVOKABLE QString builtInName(const QString &platform) const;

    // Returns the name shown in the picker for a custom backend
    Q_INVOKABLE QString displayName(const QString &value) const;

    // Describes a backend for the status line below the picker. Returns a map
    // with the keys 'text' and 'error' (true if the backend can't be found).
    Q_INVOKABLE QVariantMap describe(const QString &platform, const QString &value) const;

    // Converts a file picked in the file dialog into a preference value
    Q_INVOKABLE QString valueForFile(const QUrl &url) const;

private:

    static Platform toPlatform(const QString &key);
    static QString builtInName(Platform platform);
};
