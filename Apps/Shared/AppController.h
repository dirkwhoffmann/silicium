// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Controller.h"
#include "AppServices.h"
#include "Images/RVM/RVMTypes.h"
#include <QtQml>

using retro::vault::Platform;

#if defined(Q_OS_MACOS)

static constexpr bool OS_MACOS = true;
static constexpr bool OS_WINDOWS = false;
static constexpr bool OS_LINUX = false;

#elif defined(Q_OS_WIN)

static constexpr bool OS_MACOS = false;
static constexpr bool OS_WINDOWS = true;
static constexpr bool OS_LINUX = false;

#elif defined(Q_OS_LINUX)

static constexpr bool OS_MACOS = false;
static constexpr bool OS_WINDOWS = false;
static constexpr bool OS_LINUX = true;

#endif

class AppController : public Controller {

    Q_OBJECT

  public:

    static std::string version();

    // Subcomponents
    Q_PROPERTY(InputManager* inputManager READ getInputManager CONSTANT)

    // App infos
    Q_PROPERTY(QString version READ getVersion CONSTANT)
    Q_PROPERTY(QString build READ getBuild CONSTANT)
    Q_PROPERTY(QString buildNr READ getBuildNr CONSTANT)
    Q_PROPERTY(bool beta READ getBeta CONSTANT)
    Q_PROPERTY(QString qtVersion READ getQtVersion CONSTANT)

    // Indicates whether the app draws its own menu bar (otherwise it is native)
    Q_PROPERTY(bool customMenu READ getCustomMenu WRITE setCustomMenu NOTIFY customMenuChanged)

    // Indicates whether the app fits in with the operating system (--native)
    Q_PROPERTY(bool native READ getNative WRITE setNative NOTIFY nativeChanged)

    static AppController &instance();
    static AppController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    AppController();
    ~AppController();

    // Dynamically creates a QML object
    QObject *createQmlObject(const QString &qmlName, const QVariantMap &properties = {});

    // Locates another executable of the same distribution. It is either inside this
    // app or next to it. Returns an empty string if it doesn't exist.
    static QString locateExecutable(const QString &name);

    // Locates the emulator built for the given platform
    static QString locateExecutable(Platform platform);

    /* Returns the Rom library of the emulator built for the given platform.
     * The hub calls this as well, to see the Roms the emulator has collected.
     */
    static QString romLibraryDir(Platform platform);

    // Checks if a file is an archive or a folder that may contain media
    Q_INVOKABLE bool isArchive(const QUrl &url) const;

    /* Returns the suffix of a file in lowercase letters or, if the file is an
     * archive or a folder, the suffixes of the files inside.
     */
    Q_INVOKABLE QStringList mediaSuffixes(const QUrl &url) const;

    // Tells why an archive or a folder can't be read. Returns an empty string if it can.
    Q_INVOKABLE QString mediaError(const QUrl &url) const;

    /* Searches an archive or a folder for files with one of the given suffixes. Returns a
     * map with the keys 'archive' (the name of the archive), 'files' (objects
     * with a 'name' and a 'url', see MediaArchive::url()) and 'error' (tells
     * why there are no files).
     */
    Q_INVOKABLE QVariantMap findMedia(const QUrl &url, const QStringList &suffixes) const;

    bool getCustomMenu() const { return m_customMenu; }
    void setCustomMenu(bool value);

    bool getNative() const { return m_native; }
    void setNative(bool value);

signals:

    void customMenuChanged();
    void nativeChanged();

private:

    bool m_customMenu = true;
    bool m_native = true;

    InputManager *getInputManager() { return &inputManager; }
    QString getVersion() const;
    QString getBuild() const;
    QString getBuildNr() const;
    bool getBeta() const;
    QString getQtVersion() const;
};
