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
#include "MediaFolder.h"
#include "Tiara.h"
#include <QStringList>
#include <QUrl>
#include <filesystem>

class Si2600Controller;

/* Attaches and detaches cartridges and remembers the most recent ones. The
 * properties reflect the state of the core. They are renewed by refresh().
 */
class Si2600MediaController : public Controller {

    Q_OBJECT

    Si2600Controller *parent = nullptr;

    // State of the cartridge port
    tiara::CartPortInfo m_info;

    // The most recently attached cartridges (the latest one first)
    QStringList m_recentCartridges;

    static constexpr int maxRecentCartridges = 10;

    // The cartridges that belong to the virtual machine
    MediaFolder m_mediaFolder { cartridgeSuffixes() };

  public:

    explicit Si2600MediaController(Si2600Controller *parent = nullptr);

    // The suffixes of the media files, in lowercase letters
    Q_PROPERTY(QStringList cartridgeSuffixes READ cartridgeSuffixes CONSTANT)
    static QStringList cartridgeSuffixes() { return { "a26", "bin" }; }

    // Attaches a cartridge and starts the console. Returns false on failure
    Q_INVOKABLE bool attachCartridge(const QUrl &url);
    Q_INVOKABLE void detachCartridge();
    Q_INVOKABLE void clearRecentlyAttachedCartridges();

    // The cartridges that are kept in the virtual machine (see MediaFolder)
    Q_PROPERTY(QStringList includedCartridges READ includedCartridges NOTIFY includedCartridgesChanged)
    QStringList includedCartridges() const { return m_mediaFolder.files(); }

    // Adds cartridges. An archive adds all cartridges inside.
    Q_INVOKABLE void addIncludedCartridges(const QList<QUrl> &urls);

    // Shows the cartridges in Finder, where they can be renamed and deleted
    Q_INVOKABLE void browseIncludedMedia();

    Q_PROPERTY(bool cartridgeAttached READ cartridgeAttached NOTIFY cartridgeChanged)
    Q_PROPERTY(QString title READ title NOTIFY cartridgeChanged)
    Q_PROPERTY(QString typeName READ typeName NOTIFY cartridgeChanged)
    Q_PROPERTY(QStringList recentCartridges READ recentCartridges NOTIFY recentCartridgesChanged)

    bool cartridgeAttached() const { return m_info.type != tiara::CartType::UNKNOWN; }
    QString title() const { return QString::fromStdString(m_info.title); }
    QString typeName() const;
    QStringList recentCartridges() const { return m_recentCartridges; }
    const tiara::CartPortInfo &info() const { return m_info; }

    // Same as attachCartridge, but without remembering the cartridge
    bool attachFromLibrary(const std::filesystem::path &path);

    // Attaches the test cartridge that is part of the core
    bool attachTestCartridge();

    // Reads the state of the cartridge port
    void refresh();

  signals:

    void cartridgeChanged();
    void recentCartridgesChanged();
    void includedCartridgesChanged();
};
