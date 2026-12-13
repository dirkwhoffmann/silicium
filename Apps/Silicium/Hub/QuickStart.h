// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QObject>
#include <QUrl>
#include <QVariant>

/* Turns a disk, tape, cartridge or program into a running machine.
 *
 * When files are dragged onto the Hub, the overlay asks classify() which
 * platforms they belong to and offers a few models for each. Dropping them
 * calls create(), which makes a new virtual machine in the default folder,
 * with the free Roms and the files inside. The overlay then adds the machine
 * to the library and starts it.
 */
class QuickStart : public QObject {

    Q_OBJECT

public:

    // The folder new machines are created in, for display
    Q_PROPERTY(QString displayFolder READ displayFolder CONSTANT)

    static QuickStart &instance();

    /* Analyzes the dragged files. Returns a map with the keys 'amiga',
     * 'c64' and 'atari' (the number of media for each platform), 'machines'
     * (the number of virtual machines among them) and 'names' (the file names
     * of the media, sorted).
     */
    Q_INVOKABLE QVariantMap classify(const QList<QUrl> &urls) const;

    /* Creates a machine of the given platform ("amiga", "c64", "atari") and
     * model from those files that belong to the platform. Returns the location of
     * the new machine, or an empty URL on error (which is reported via
     * HubController::showError).
     */
    Q_INVOKABLE QUrl create(const QList<QUrl> &urls, const QString &platform, const QString &model);

    // Returns the folder new machines are created in
    static QString defaultFolder();
    QString displayFolder() const;

    /* Returns the location for a new machine of the given name in the default
     * folder, which is created if necessary. Throws if that fails.
     */
    static QString defaultPath(const QString &name);

    // Derives a machine name from a file name ("Batman_Rises_disk1.adf"
    // becomes "Batman Rises")
    static QString machineName(const QString &fileName);
};
