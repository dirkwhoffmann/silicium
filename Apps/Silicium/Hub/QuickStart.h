// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MachineFactory.h"
#include <QObject>
#include <QUrl>
#include <QVariant>

/* Turns a disk, tape, cartridge or program into a running machine.
 *
 * When files are dragged onto the Hub, the overlay asks classify() which
 * platforms they belong to. Dropping them calls create(), which makes a new
 * virtual machine in the default folder with the files inside. The model and
 * the Roms are the platform's quick start setting, chosen on the Emulators
 * page of the preferences. The overlay then adds the machine to the library
 * and starts it.
 */
class QuickStart : public QObject {

    Q_OBJECT

public:

    // The folder new machines are created in, for display
    Q_PROPERTY(QString displayFolder READ displayFolder CONSTANT)

    // Changes whenever the quick start settings change or the Rom libraries
    // have been scanned. Bindings depending on launchSetting() refer to it.
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

    static QuickStart &instance();

    // Indicates that a disc is being unpacked (see createAsync())
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

    /* Analyzes the dragged files. An archive or a folder stands for the media
     * inside. Returns a map with the keys 'amiga', 'c64' and 'atari' (the number
     * of media for each platform), 'discs' (the number of compact discs among
     * the Amiga media), 'discModel' (the model the discs were made for, see
     * MachineFactory::discModel(), or empty if they have to be unpacked to find
     * out), 'machines' (the number of virtual machines), 'names' (the file names
     * of the media, sorted) and 'error' (tells why a file can't be read).
     */
    Q_INVOKABLE QVariantMap classify(const QList<QUrl> &urls) const;

    /* Creates a machine of the given platform ("amiga", "c64", "atari") from
     * those files that belong to the platform. The machine is set up as the
     * platform's quick start setting says. A model can be given to override
     * the setting's model. Returns the location of the new machine, or an
     * empty URL on error (which is reported via HubController::showError).
     */
    QUrl create(const QList<QUrl> &urls, const QString &platform, const QString &model = "",
                const MachineFactory::Discs &discs = {});

    /* Does the same and reports the result with created(). Discs are unpacked in
     * the background. In this case, busy is true until the machine exists.
     */
    Q_INVOKABLE void createAsync(const QList<QUrl> &urls, const QString &platform, const QString &model = "");

    // The models a quick start can create: a list of { value, text } maps. If
    // 'disc' is set, the list is limited to the models with a CD-ROM drive.
    Q_INVOKABLE QVariantList models(const QString &platform, bool disc = false) const;

    // The Roms a quick start can install: a list of { value, text } maps
    Q_INVOKABLE QVariantList roms(const QString &platform, const QString &model) const;

    /* Describes a model and Rom choice in a sentence for the preferences.
     * Returns a map with the keys 'text' and 'error' (set if the Roms are
     * missing and a free replacement is used instead).
     */
    Q_INVOKABLE QVariantMap describe(const QString &platform, const QString &model, const QString &rom) const;

    /* Returns the machine a quick start creates for a platform: a map with the
     * keys 'model' and 'rom' (the Roms that are actually installed), and
     * 'modelText' and 'romText' (the same for display). A model can be given
     * to override the setting's model. A compact disc always starts with the
     * original Roms. The model has to be given in this case.
     */
    Q_INVOKABLE QVariantMap launchSetting(const QString &platform, const QString &model = "", bool disc = false) const;

    // Scans the Rom libraries, so that newly added original Roms are found
    Q_INVOKABLE void scanRoms();

    // Indicates whether the Option (Alt) key is held down
    Q_INVOKABLE bool optionKeyDown() const;

    // Returns the folder new machines are created in, for display
    QString displayFolder() const;

    int revision() const { return m_revision; }
    bool busy() const { return m_busy; }

signals:

    void revisionChanged();
    void busyChanged();

    // Reports the location of a new machine. The URL is empty if an error occurred.
    void created(const QUrl &url);

private:

    QuickStart();

    int m_revision = 0;
    bool m_busy = false;

    // Returns the stored setting, or the factory default if it is invalid
    QString settingModel(const QString &platform) const;
    QString settingRom(const QString &platform) const;

    // Returns the Roms that are installed, replacing missing originals
    QString effectiveRom(const QString &platform, const QString &model, const QString &rom) const;

    QString modelText(const QString &platform, const QString &model) const;
    QString romText(const QString &platform, const QString &model, const QString &rom) const;
};
