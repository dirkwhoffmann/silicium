// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Backends.h"
#include "AppController.h"
#include "Images/ImageError.h"

#include <QDir>
#include <QFileInfo>

using retro::vault::ImageError;

Backends &
Backends::instance()
{
    static Backends *inst = new Backends();
    return *inst;
}

Platform
Backends::toPlatform(const QString &key)
{
    for (auto platform : { Platform::AMIGA, Platform::ATARI2600 }) {
        if (key.compare(retro::vault::PlatformEnum::key(platform), Qt::CaseInsensitive) == 0) return platform;
    }
    return Platform::C64;
}

QString
Backends::builtInName(Platform platform)
{
    switch (platform) {

        case Platform::AMIGA:       return "SiAmiga";
        case Platform::ATARI2600:   return "Si2600";
        default:                    return "SiC64";
    }
}

QString
Backends::builtInName(const QString &platform) const
{
    return builtInName(toPlatform(platform));
}

bool
Backends::isBuiltIn(const QString &platform, const QString &value) const
{
    auto v = value.trimmed();
    return v.isEmpty() || v == builtInName(toPlatform(platform));
}

QString
Backends::displayName(const QString &value) const
{
    QFileInfo info(value.trimmed());
    return info.isAbsolute() ? info.fileName() : value.trimmed();
}

QString
Backends::resolve(Platform platform, const QString &value)
{
    auto v = value.trimmed();

    // The built-in app
    if (v.isEmpty() || v == builtInName(platform)) return AppController::locateExecutable(platform);

    QFileInfo info(v);

    // A path to an executable or an app bundle
    if (info.isAbsolute()) {

        // An app bundle stands for the executable inside of it
        if (info.isDir() && info.suffix() == "app") {
            info = QFileInfo(QDir(info.filePath()).filePath("Contents/MacOS/" + info.completeBaseName()));
        }
        if (!info.isFile() || !info.isExecutable()) {
            throw ImageError(ImageError::EXECUTABLE_NOT_FOUND, v.toStdString());
        }
        return info.filePath();
    }

    // An executable inside of Silicium or next to it
    if (QString path = AppController::locateExecutable(v); !path.isEmpty()) return path;

    throw ImageError(ImageError::EXECUTABLE_NOT_FOUND, v.toStdString());
}

QVariantMap
Backends::describe(const QString &platform, const QString &value) const
{
    try {

        auto path = resolve(toPlatform(platform), value);

        // Show the app bundle rather than the executable inside of it
        if (auto pos = path.lastIndexOf(".app/Contents/MacOS/"); pos >= 0) path.truncate(pos + 4);

        return { { "text", QDir::toNativeSeparators(path) }, { "error", false } };

    } catch (std::exception &e) {

        return { { "text", QString(e.what()) }, { "error", true } };
    }
}

QString
Backends::valueForFile(const QUrl &url) const
{
    return QDir::cleanPath(url.toLocalFile());
}
