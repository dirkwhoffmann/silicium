// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "config.h"
#include "AppController.h"
#include "Logger.h"
#include "MediaArchive.h"
#include "utl/chrono.h"
#include "utl/io.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

std::string
AppController::version()
{
    std::string result;

    result = std::to_string(VER_MAJOR) + "." + std::to_string(VER_MINOR);
    if constexpr (VER_SUBMINOR > 0) result += "." + std::to_string(VER_SUBMINOR);
    if constexpr (VER_BETA > 0) result += 'b' + std::to_string(VER_BETA);

    return result;
}

AppController::AppController() : Controller()
{
    LogTask task("Creating AppController...");

    inputManager.start();
}

AppController::~AppController()
{
    inputManager.stop();
}

bool
AppController::isArchive(const QUrl &url) const
{
    return MediaArchive::isArchive(url);
}

QStringList
AppController::mediaSuffixes(const QUrl &url) const
{
    if (!MediaArchive::isArchive(url)) {
        return { QFileInfo(QString::fromStdString(MediaArchive::localPath(url).string())).suffix().toLower() };
    }

    QStringList result;
    try {

        const MediaArchive archive(url);
        for (const auto &entry : archive.entries()) result << entry.suffix;
        result.removeDuplicates();

    } catch (const std::exception &e) {

        qCWarning(siLog) << "Can't read" << url.toLocalFile() << ":" << e.what();
    }
    return result;
}

QString
AppController::mediaError(const QUrl &url) const
{
    if (MediaArchive::isArchive(url)) {
        try { const MediaArchive archive(url); } catch (const std::exception &e) { return e.what(); }
    }
    return { };
}

QVariantMap
AppController::findMedia(const QUrl &url, const QStringList &suffixes) const
{
    QVariantList files;
    QString error;

    try {

        const MediaArchive archive(url);
        const auto entries = archive.entries(suffixes);

        // Show the folders if the names alone are ambiguous
        QStringList names;
        for (const auto &entry : entries) names << entry.name;
        const bool unique = names.removeDuplicates() == 0;

        for (const auto &entry : entries) {
            files << QVariantMap { { "name", unique ? entry.name : entry.path }, { "url", archive.url(entry) } };
        }
        if (files.isEmpty()) {
            error = (archive.isFolder() ? tr("The folder contains no suitable files (%1).")
                                        : tr("The archive contains no suitable files (%1).")).arg(suffixes.join(", "));
        }

    } catch (const std::exception &e) {

        error = e.what();
    }

    return { { "archive", QString::fromStdString(MediaArchive::localPath(url).filename().string()) }, { "files", files }, { "error", error } };
}

QObject *
AppController::createQmlObject(const QString &qmlName, const QVariantMap &properties)
{
    QQmlEngine *engine = qmlEngine(this);

    if (!engine) {
        qCCritical(siLog) << "Can't access QQmlEngine";
        return nullptr;
    }

    QQmlComponent component(engine);
    component.loadFromModule("siliciumUI", qmlName);

    if (!component.isReady()) {
        qCCritical(siLog) << "QML Error:" << component.errorString();
        return nullptr;
    }

    QObject *obj = component.createWithInitialProperties(properties);

    if (!obj) {
        qCCritical(siLog) << "Failed to create QML object";
        return nullptr;
    }

    QQmlEngine::setObjectOwnership(obj, QQmlEngine::CppOwnership);

    return obj;
}

QString
AppController::locateExecutable(const QString &name)
{
    QStringList searchDirs { QCoreApplication::applicationDirPath() };

#if defined(Q_OS_MACOS)

    const QString executable = name + ".app/Contents/MacOS";

    QDir dir(QCoreApplication::applicationDirPath());
    dir.cdUp(); // Contents/MacOS -> Contents

    // The released app contains the emulators (see Tools/deploy-macos.sh). They
    // come first, because an app next to this one might be of another version.
    searchDirs.prepend(dir.filePath("Helpers/" + executable));

    // In the build folder, the apps are next to each other
    dir.cdUp(); // Contents -> <this>.app
    dir.cdUp(); // <this>.app -> bin
    searchDirs << dir.filePath(executable);

#endif

    return QStandardPaths::findExecutable(name, searchDirs);
}

QString
AppController::locateExecutable(Platform platform)
{
    std::string name;

    switch (platform) {

        case Platform::C64:   name = "SiC64"; break;
        case Platform::AMIGA: name = "SiAmiga"; break;
        case Platform::ATARI2600: name = "Si2600"; break;

        default:
            break;
    }

    if (QString path = locateExecutable(QString::fromStdString(name)); !path.isEmpty()) {
        return path;
    }

    throw ImageError(ImageError::EXECUTABLE_NOT_FOUND, name);
}

QString
AppController::romLibraryDir(Platform platform)
{
    /* Every app keeps its data in a folder named after itself, and these
     * folders sit side by side (e.g., .../dirkwhoffmann/SiAmiga next to
     * .../dirkwhoffmann/Silicium). Going through the shared parent gives the
     * emulator's folder no matter which app asks.
     */
    const auto appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QDir parent = QFileInfo(appData).dir();

    switch (platform) {

        case Platform::AMIGA:       return parent.filePath("SiAmiga/roms/amiga");
        case Platform::ATARI2600:   return parent.filePath("Si2600/roms/atari2600");
        default:                    return parent.filePath("SiC64/roms/c64");
    }
}

void
AppController::setNative(bool value)
{
    if (m_native == value) return;

    m_native = value;
    emit nativeChanged();
}

void
AppController::setCustomMenu(bool value)
{
    if (m_customMenu == value) return;

    m_customMenu = value;
    emit customMenuChanged();
}

QString
AppController::getVersion() const
{
    return QString::fromStdString(version());
}

QString
AppController::getBuild() const
{
    auto result = QString::fromStdString(utl::Time::buildTime());
    if constexpr (debugBuild) result += " [DEBUG]";
    return result;
}

QString
AppController::getBuildNr() const
{
    auto result = QString::fromStdString(utl::Time::buildTime("%y%m%d"));
    if constexpr (debugBuild) result += " [DEBUG]";
    return result;
}

bool
AppController::getBeta() const
{
    return VER_BETA > 0;
}

QString
AppController::getQtVersion() const
{
    return qVersion();
}

AppController &
AppController::instance()
{
    static AppController *inst = new AppController();
    return *inst;
}

AppController *
AppController::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    Q_UNUSED(qmlEngine)
    Q_UNUSED(jsEngine)
    return &instance();
}
