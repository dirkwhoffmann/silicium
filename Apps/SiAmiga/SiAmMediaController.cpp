// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmMediaController.h"
#include "RVMFile.h"
#include "HDFFile.h"
#include <QFileInfo>
#include "SiAmController.h"
#include "MediaArchive.h"
#include "Config/SiAmConfigController.h"
#include <QFile>
#include <QThreadPool>
#include <algorithm>
#include <fstream>

using namespace vamiga;

SiAmMediaController::SiAmMediaController(SiAmController *parent)
    : Controller(parent), parent(parent)
{
    connect(&m_mediaFolder, &MediaFolder::changed, this, &SiAmMediaController::includedDisksChanged);
    connect(&m_discFolder, &MediaFolder::changed, this, &SiAmMediaController::includedDiscsChanged);
    connect(parent, &SiAmController::rvmChanged, this, [this, parent] {
        m_mediaFolder.setMachine(parent->getRVMPath());
        m_discFolder.setMachine(parent->getRVMPath());
    });
}

bool
SiAmMediaController::driveHasDisk(int nr) const
{
    return SiAmController::core().df[nr]->getInfo().hasDisk;
}

bool
SiAmMediaController::driveWriteProtected(int nr) const
{
    return SiAmController::core().df[nr]->getInfo().hasProtectedDisk;
}

bool
SiAmMediaController::driveModified(int nr) const
{
    return SiAmController::core().df[nr]->getInfo().hasModifiedDisk;
}

bool
SiAmMediaController::driveMotor(int nr) const
{
    return SiAmController::core().df[nr]->getInfo().motor;
}

bool
SiAmMediaController::driveWriting(int nr) const
{
    return SiAmController::core().df[nr]->getInfo().writing;
}

int
SiAmMediaController::driveTrack(int nr) const
{
    return (int)SiAmController::core().df[nr]->getInfo().head.track();
}

void
SiAmMediaController::insertDisk(int nr, const QUrl &url, bool wp)
{
    try {

        if (url.isLocalFile()) {
            const MediaFile file(url);
            SiAmController::core().df[nr]->insert(file.path(), wp);

            // The disks of the virtual machine have their own menu
            if (!m_mediaFolder.contains(url)) noteRecentlyInsertedDisk(url);
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to insert disk."), e.what());
    }
}

void
SiAmMediaController::noteRecentlyInsertedDisk(const QUrl &url)
{
    static constexpr int maxRecentDisks = 10;

    auto str = MediaArchive::archiveUrl(url).toString();
    if (m_recentDisks.contains(str)) return;

    if (m_recentDisks.size() >= maxRecentDisks) m_recentDisks.removeLast();
    m_recentDisks.prepend(str);

    emit recentDisksChanged();
}

void
SiAmMediaController::clearRecentlyInsertedDisks()
{
    m_recentDisks.clear();
    emit recentDisksChanged();
}

void
SiAmMediaController::addIncludedDisks(const QList<QUrl> &urls)
{
    try {

        for (const auto &url : urls) m_mediaFolder.add(url);

    } catch (const std::exception &e) {

        m_mediaFolder.refresh();
        emit showError(tr("Failed to add disk."), e.what());
    }
}

void
SiAmMediaController::browseIncludedMedia()
{
    try { m_mediaFolder.browse(); } catch (const std::exception &e) {

        emit showError(tr("Failed to open the media folder."), e.what());
    }
}

QString
SiAmMediaController::driveCapacity(int nr) const
{
    switch (SiAmController::core().df[nr]->getConfig().type) {

        case FloppyDriveType::DD_35:    return "3.5\" DD";
        case FloppyDriveType::HD_35:    return "3.5\" HD";
        case FloppyDriveType::DD_525:   return "5.25\" DD";
    }
    return "";
}

bool
SiAmMediaController::driveHighDensity(int nr) const
{
    return SiAmController::core().df[nr]->getConfig().type == FloppyDriveType::HD_35;
}

void
SiAmMediaController::newDisk(int nr, int fsFormat, int bootBlock, const QString &name)
{
    try {

        auto fs = retro::vault::amiga::FSFormat(fsFormat);
        auto bb = retro::vault::amiga::BootBlockId(bootBlock);

        SiAmController::core().df[nr]->insertBlankDisk(fs, bb, name.toStdString());

    } catch (const std::exception &e) {

        emit showError(tr("Failed to create disk."), e.what());
    }
}

void
SiAmMediaController::ejectDisk(int nr)
{
    try {

        SiAmController::core().df[nr]->ejectDisk();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to eject disk."), e.what());
    }
}

void
SiAmMediaController::exportDisk(int nr, const QUrl &url)
{
    try {

        if (url.isLocalFile()) {
            SiAmController::core().df[nr]->writeToFile(url.toLocalFile().toStdWString());
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to export disk."), e.what());
    }
}

void
SiAmMediaController::toggleWriteProtection(int nr)
{
    try {

        auto &drive = *SiAmController::core().df[nr];
        drive.setFlag(DiskFlags::PROTECTED, !drive.getFlag(DiskFlags::PROTECTED));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to change write protection."), e.what());
    }
}

bool
SiAmMediaController::hdHasDisk(int nr) const
{
    return SiAmController::core().hd[nr]->getInfo().hasDisk;
}

bool
SiAmMediaController::hdSnapshot(int nr) const
{
    return SiAmController::core().get(Opt::HDR_SNAPSHOT, nr);
}

void
SiAmMediaController::setHdSnapshot(int nr, bool value)
{
    try {

        SiAmController::core().setAsync(Opt::HDR_SNAPSHOT, value, nr);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to change the snapshot setting."), e.what());
    }
}

bool
SiAmMediaController::hdWriteThrough(int nr) const
{
    return SiAmController::core().get(Opt::HDR_WRITE_THROUGH, nr) != (i64)WriteThroughMode::NEVER;
}

void
SiAmMediaController::setHdWriteThrough(int nr, bool value)
{
    try {

        SiAmController::core().setAsync(Opt::HDR_WRITE_THROUGH,
                                   (i64)(value ? WriteThroughMode::ON_IDLE : WriteThroughMode::NEVER), nr);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to change the write-through setting."), e.what());
    }
}

bool
SiAmMediaController::hdWriteProtected(int nr) const
{
    return SiAmController::core().hd[nr]->getInfo().hasProtectedDisk;
}

void
SiAmMediaController::setHdWriteProtected(int nr, bool value)
{
    try {

        SiAmController::core().hd[nr]->setFlag(DiskFlags::PROTECTED, value);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to change write protection."), e.what());
    }
}

QString
SiAmMediaController::hdExistingImage(int nr) const
{
    try {

        auto name = QString("hd%1.hdf").arg(nr);
        auto folder = parent->workspaceFolder();

        if (fs::exists(folder / name.toStdString())) return name;

    } catch (...) { }

    return "";
}

/*
fs::path
SiAmMediaController::hdImagePath(int nr) const
{
    auto imageName = QString("hd%1.hdf").arg(nr);
    return parent->workspaceFolder() / imageName.toStdString();
}
*/

void
SiAmMediaController::attachHdAsync(int nr, const QUrl &url)
{
    if (!url.isLocalFile()) return;

    // The core copies the image into the virtual machine folder and attaches it
    parent->attachHdAsync(nr, url);
}

void
SiAmMediaController::attachHdAsync(int nr, int megabytes, int fsFormat, const QString &name,
                                   const QUrl &importUrl)
{
    // The core creates the image in the virtual machine folder and attaches it
    parent->createHd(nr, megabytes, fsFormat, name.toStdString(),
                          importUrl.isLocalFile() ? fs::path(importUrl.toLocalFile().toStdWString()) : fs::path());
}

/*
void
SiAmMediaController::checkForLargeDrive(int nr)
{
    auto &core = SiAmController::core();
    auto &info = core.hd[nr]->getInfo();

    if (info.hasDisk && !info.snapshotable) {

        emit showNotification(tr("Large hard drive attached"),
                         tr("hd%1 exceeds the %2 MB limits a snapshot stores. "
                             "It is kept in the virtual machine folder only.")
                         .arg(nr).arg(hdrSnapshotLimit));
    }
}
*/

/*
void
SiAmMediaController::copyHd(int nr, const QUrl &url)
{
    auto &core = SiAmController::core();

    const auto src = fs::path(url.toLocalFile().toStdWString());
    const auto dest = hdImagePath(nr);

    parent->report(tr("Releasing the current hard drive..."));

    std::error_code ec;
    if (fs::equivalent(core.hd[nr]->path(), dest, ec)) core.hd[nr]->loadIntoMemory();

    parent->report(tr("Reading the disk image..."), 0.02);
    auto image = std::make_unique<HDFFile>(src);

    // Writing the image is the long part, so it gets most of the bar.
    constexpr double copyShare = 0.85;
    constexpr isize chunk = 1024 * 1024;
    const auto total = image->getSize();

    parent->report(tr("Copying the disk image..."), 0.02);

    std::ofstream os(dest, std::ios::binary | std::ios::trunc);
    if (!os) throw utl::IOError(utl::IOError::FILE_CANT_CREATE, dest);

    try {
        for (isize offset = 0; offset < total; offset += chunk) {

            const auto len = std::min(chunk, total - offset);
            image->writeToStream(os, offset, len);

            parent->report(tr("Copying the disk image..."),
                   0.02 + copyShare * double(offset + len) / double(total));
        }

        os.close();
        if (!os) throw utl::IOError(utl::IOError::FILE_CANT_WRITE, dest);

    } catch (...) {

        // Leave no half-written image behind: it would look like one the
        // next launch could attach.
        os.close();
        fs::remove(dest, ec);
        throw;
    }
}
*/

void
SiAmMediaController::detachHd(int nr)
{
    parent->getConfigController()->setHdConnected(nr, false);
}

void
SiAmMediaController::exportHd(int nr, const QUrl &url)
{
    try {

        if (url.isLocalFile()) {
            SiAmController::core().hd[nr]->writeToFile(url.toLocalFile().toStdWString());
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to export hard drive."), e.what());
    }
}

bool
SiAmMediaController::isDiscImage(const QUrl &url) const
{
    if (MediaArchive::isArchive(url)) {
        try { return !MediaArchive(url).entries(discSuffixes()).empty(); } catch (...) { return false; }
    }
    return url.isLocalFile() && CdDriveAPI::isDiscImage(url.toLocalFile().toStdWString());
}

void
SiAmMediaController::unpackDiscs(const QList<QUrl> &urls, const QString &title,
                                 std::function<void(const std::vector<MediaFile> &)> proceed)
{
    auto unpack = [urls] {

        std::vector<MediaFile> result;
        for (const auto &url : urls) {

            if (url.hasFragment() || !MediaArchive::isArchive(url)) {
                result.push_back(MediaFile(url));
                continue;
            }

            // Take all discs in the archive
            MediaArchive archive(url);
            const auto entries = archive.entries(discSuffixes());
            if (entries.empty()) throw std::runtime_error("The archive contains no suitable files.");
            for (const auto &entry : entries) result.push_back(archive.unpack(entry.index));
        }
        return result;
    };

    auto finish = [this, title, proceed](const std::vector<MediaFile> &files, const QString &error) {

        try {

            if (!error.isEmpty()) throw std::runtime_error(error.toStdString());
            proceed(files);

        } catch (const std::exception &e) {

            emit showError(title, e.what());
        }
    };

    if (std::ranges::none_of(urls, [](const QUrl &url) { return MediaArchive::isArchive(url); })) {

        finish(unpack(), {});
        return;
    }

    if (parent->busy()) return;
    parent->setUnpacking(true);

    QThreadPool::globalInstance()->start([this, unpack, finish] {

        std::vector<MediaFile> files;
        QString error;

        try { files = unpack(); } catch (const std::exception &e) { error = e.what(); }

        QMetaObject::invokeMethod(this, [this, finish, files, error] {

            parent->setUnpacking(false);
            finish(files, error);

        }, Qt::QueuedConnection);
    });
}

void
SiAmMediaController::insertDisc(const QUrl &url)
{
    if (!url.isLocalFile()) return;

    unpackDiscs({ url }, "Failed to insert disc.", [this](const std::vector<MediaFile> &files) {

        SiAmController::core().cd0.insert(files.front().path());
        m_disc = files.front();
    });
}

void
SiAmMediaController::addIncludedDiscs(const QList<QUrl> &urls)
{
    unpackDiscs(urls, "Failed to add disc.", [this](const std::vector<MediaFile> &files) {

        try {

            for (const auto &file : files) {
                m_discFolder.add(QUrl::fromLocalFile(QString::fromStdWString(file.path().wstring())));
            }

        } catch (...) {

            m_discFolder.refresh();
            throw;
        }
    });
}

void
SiAmMediaController::ejectDisc()
{
    try {

        SiAmController::core().cd0.eject();
        m_disc = { };

    } catch (const std::exception &e) {

        emit showError(tr("Failed to eject disc."), e.what());
    }
}

QByteArray
SiAmMediaController::readRomResource(const QString &resourcePath)
{
    QFile file(resourcePath);

    if (!file.open(QIODevice::ReadOnly)) {
        throw std::runtime_error(("Missing Rom resource: " + resourcePath).toStdString());
    }

    return file.readAll();
}

void
SiAmMediaController::installAros(quint32 crc32)
{
    try {

        // Ext(ension) is the second half of the pair -- both come from the
        // same AROS build and neither works without the other.
        QString rom, ext;

        switch (crc32) {

            case retro::vault::CRC32_AROS_54705:    rom = "aros-svn54705-rom";  ext = "aros-svn54705-ext";  break; // UAE, May 2017
            case retro::vault::CRC32_AROS_55696:    rom = "aros-svn55696-rom";  ext = "aros-svn55696-ext";  break; // SAE, Feb 2019
            case retro::vault::CRC32_AROS_20250219: rom = "aros-20250219-rom";  ext = "aros-20250219-ext";  break; // Feb 2025
            case retro::vault::CRC32_AROS_20260820: rom = "aros-20260820-rom";  ext = "aros-20260820-ext";  break; // newest

            default:
                throw std::runtime_error("No bundled AROS Rom matches this version.");
        }

        auto romData = readRomResource(":/Roms/" + rom + ".bin");
        auto extData = readRomResource(":/Roms/" + ext + ".bin");
        auto &core = SiAmController::core();

        core.mem.loadRom((const u8 *)romData.constData(), romData.size());
        core.mem.loadExt((const u8 *)extData.constData(), extData.size());

        auto *config = parent->getConfigController();

        // Configure the location of the extension Rom
        config->setExtStart(0xE0);

        // Make sure the machine has enough Ram to run Aros
        if (config->chipRam() + config->slowRam() + config->fastRam() < 1024) {
            config->setSlowRam(512);
        }

        config->queryRoms();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to install AROS."), e.what());
    }
}

void
SiAmMediaController::installDiagRom(quint32 crc32)
{
    try {

        QString rom;

        switch (crc32) {

            case retro::vault::CRC32_DIAG121: rom = "diagrom-121"; break; // v1.2.1, Jul 2020
            case retro::vault::CRC32_DIAG13:  rom = "diagrom-13";  break; // v1.3, Apr 2023
            case retro::vault::CRC32_DIAG20:  rom = "diagrom-20";  break; // v2.0, Mar 2026 (newest)

            default:
                throw std::runtime_error("No bundled DiagROM matches this version.");
        }

        auto data = readRomResource(":/Roms/" + rom + ".bin");
        SiAmController::core().mem.loadRom((const u8 *)data.constData(), data.size());

        parent->getConfigController()->queryRoms();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to install DiagROM."), e.what());
    }
}

void
SiAmMediaController::installEmuTOS()
{
    try {

        // Version 1.3 (March 2024); the only version bundled here.
        auto rom = readRomResource(":/Roms/emutos-13.rom");
        auto &core = SiAmController::core();

        core.mem.loadRom((const u8 *)rom.constData(), rom.size());

        parent->getConfigController()->queryRoms();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to install EmuTOS."), e.what());
    }
}

void
SiAmMediaController::installKickslopstart()
{
    try {

        // Version 0.2.72 (November 2026); the only version bundled here.
        auto rom = readRomResource(":/Roms/kickslopstart-00-02-72.rom");
        auto &core = SiAmController::core();

        core.mem.loadRom((const u8 *)rom.constData(), rom.size());

        parent->getConfigController()->queryRoms();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to install Kickslopstart."), e.what());
    }
}
