// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MediaArchive.h"
#include "Controller.h"
#include "MediaFolder.h"
#include "VAmiga.h"
#include <QByteArray>
#include <QStringList>
#include <QUrl>
#include <QVariantMap>
#include <functional>
#include <vector>

class SiAmController;

class SiAmMediaController : public Controller {

    Q_OBJECT

    SiAmController *parent = nullptr;

    // Recently inserted floppy disks (shared by all drives, the latest one first)
    QStringList m_recentDisks;

    // The disks that belong to the virtual machine
    MediaFolder m_mediaFolder { diskSuffixes() };
    MediaFolder m_discFolder { discSuffixes(), MediaFolder::Layout::DISCS };

    // Keeps the inserted disc if it was unpacked from an archive
    MediaFile m_disc;

public:

    explicit SiAmMediaController(SiAmController *parent = nullptr);



public:

    // The suffixes of the media files, in lowercase letters
    Q_PROPERTY(QStringList diskSuffixes READ diskSuffixes CONSTANT)
    static QStringList diskSuffixes() { return { "adf", "adz", "eadf", "img", "st", "dms", "exe" }; }
    Q_PROPERTY(QStringList hdSuffixes READ hdSuffixes CONSTANT)
    static QStringList hdSuffixes() { return { "hdf", "hdz" }; }
    Q_PROPERTY(QStringList discSuffixes READ discSuffixes CONSTANT)
    static QStringList discSuffixes() { return { "iso", "cue", "bin" }; }

    //
    // Floppy drives (df0..df3)
    //

    Q_INVOKABLE bool driveHasDisk(int nr) const;
    Q_INVOKABLE bool driveWriteProtected(int nr) const;
    Q_INVOKABLE bool driveModified(int nr) const;
    Q_INVOKABLE bool driveMotor(int nr) const;
    Q_INVOKABLE bool driveWriting(int nr) const;
    Q_INVOKABLE int driveTrack(int nr) const;
    Q_INVOKABLE void insertDisk(int nr, const QUrl &url, bool wp = false);
    Q_INVOKABLE QString driveCapacity(int nr) const;
    Q_INVOKABLE bool driveHighDensity(int nr) const;

    Q_INVOKABLE void newDisk(int nr, int fsFormat, int bootBlock, const QString &name);
    Q_INVOKABLE void ejectDisk(int nr);
    Q_INVOKABLE void exportDisk(int nr, const QUrl &url);
    Q_INVOKABLE void toggleWriteProtection(int nr);

    Q_INVOKABLE void clearRecentlyInsertedDisks();

    Q_PROPERTY(QStringList recentDisks READ recentDisks NOTIFY recentDisksChanged)

    QStringList recentDisks() const { return m_recentDisks; }

    // The disks that are kept in the virtual machine (see MediaFolder)
    Q_PROPERTY(QStringList includedDisks READ includedDisks NOTIFY includedDisksChanged)

    QStringList includedDisks() const { return m_mediaFolder.files(); }

    // Adds disks. An archive adds all disks inside.
    Q_INVOKABLE void addIncludedDisks(const QList<QUrl> &urls);

    // Shows the disks in Finder, where they can be renamed and deleted
    Q_INVOKABLE void browseIncludedDisks();

private:

    // Remembers a disk. Called after every successful insertion.
    void noteRecentlyInsertedDisk(const QUrl &url);


    //
    // Hard drives (hd0..hd3)
    //

public:

    Q_INVOKABLE bool hdHasDisk(int nr) const;

    // Controls whether the disk is included in snapshots
    Q_INVOKABLE bool hdSnapshot(int nr) const;
    Q_INVOKABLE void setHdSnapshot(int nr, bool value);

    // Controls whether changes are written back to the image file
    Q_INVOKABLE bool hdWriteThrough(int nr) const;
    Q_INVOKABLE void setHdWriteThrough(int nr, bool value);

    // Controls whether the disk rejects write accesses
    Q_INVOKABLE bool hdWriteProtected(int nr) const;
    Q_INVOKABLE void setHdWriteProtected(int nr, bool value);

    // Checks whether the RVM contains an existing hard-drive image
    Q_INVOKABLE QString hdExistingImage(int nr) const;

    // Copies an existing hard drive into the RVM and attaches it
    Q_INVOKABLE void attachHdAsync(int nr, const QUrl &url);

    // Creates a new machine inside the RVM and attaches it
    Q_INVOKABLE void attachHdAsync(int nr, int mb, int fsFormat, const QString &name,
                                   const QUrl &importUrl = {});

    // Detaches a hard drive
    Q_INVOKABLE void detachHd(int nr);

    // Exports the current drive a file
    Q_INVOKABLE void exportHd(int nr, const QUrl &url);


    //
    // CD-ROM drive (cd0)
    //

public:

    /* Checks whether a file can be inserted (ISO, CUE, or a BIN file with raw
     * sectors). An archive or a folder has to contain such a file.
     */
    Q_INVOKABLE bool isDiscImage(const QUrl &url) const;

    /* Inserts a disc. The image is copied into the virtual machine when the
     * machine is saved or a snapshot is taken (see Amiga::locateDisc). A disc in
     * an archive (see MediaArchive::url()) is unpacked in the background first.
     */
    Q_INVOKABLE void insertDisc(const QUrl &url);
    Q_INVOKABLE void ejectDisc();

    // The discs that are kept in the virtual machine (see MediaFolder)
    Q_PROPERTY(QStringList includedDiscs READ includedDiscs NOTIFY includedDiscsChanged)
    QStringList includedDiscs() const { return m_discFolder.files(); }

    // Adds discs. The files a CUE sheet refers to are added, too. Of an archive, all discs are added.
    Q_INVOKABLE void addIncludedDiscs(const QList<QUrl> &urls);

private:

    /* Calls a function with the images the URLs refer to. If they have to be
     * unpacked first, this is done in the background, and the controller is busy
     * in the meantime. Exceptions are reported with the given title.
     */
    void unpackDiscs(const QList<QUrl> &urls, const QString &title,
                     std::function<void(const std::vector<MediaFile> &)> proceed);

public:

    //
    // Rom presets
    //

    // One-click installers for the bundled Rom images
    Q_INVOKABLE void installAros(quint32 crc32 = retro::vault::CRC32_AROS_20260820);
    Q_INVOKABLE void installDiagRom(quint32 crc32 = retro::vault::CRC32_DIAG13);
    Q_INVOKABLE void installEmuTOS();
    Q_INVOKABLE void installKickslopstart();

private:

    // Reads an embedded Rom image into memory
    static QByteArray readRomResource(const QString &resourcePath);

signals:

    void recentDisksChanged();
    void includedDisksChanged();
    void includedDiscsChanged();
};
