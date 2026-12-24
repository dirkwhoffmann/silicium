// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "MediaFolder.h"
#include "Images/RVM/RVMFile.h"
#include "MediaArchive.h"
#include <QCollator>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <algorithm>
#include <stdexcept>

using namespace utl;
using retro::vault::RVMFile;

static QString
toQString(const fs::path &path)
{
    return QString::fromStdWString(path.wstring());
}

MediaFolder::MediaFolder(const QStringList &suffixes, Layout layout) : m_layout(layout), m_suffixes(suffixes)
{
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &MediaFolder::refresh);
}

bool
MediaFolder::contains(const QUrl &url) const
{
    std::error_code ec;
    return !m_path.empty() && fs::equivalent(fs::path(url.toLocalFile().toStdWString()).parent_path(), m_path, ec);
}

void
MediaFolder::setMachine(const fs::path &rvm)
{
    m_path = rvm.empty() ? fs::path() : rvm / RVMFile::mediaDir;
    refresh();
}

void
MediaFolder::refresh()
{
    const auto folder = m_path.empty() ? QString() : toQString(m_path);
    const bool exists = !folder.isEmpty() && QFileInfo(folder).isDir();

    // Watch the current folder only. A deleted folder is no longer watched and has to be added again.
    const auto watched = m_watcher.directories();
    for (const auto &dir : watched) if (!exists || dir != folder) m_watcher.removePath(dir);
    if (exists && !watched.contains(folder)) m_watcher.addPath(folder);

    QFileInfoList infos;
    if (exists && m_layout == Layout::DISCS) {

        // The user may have added images without a folder
        infos = findDiscs(folder);
        for (const auto &info : QDir(folder).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            infos << findDiscs(info.filePath());
        }

    } else if (exists) {

        for (const auto &info : QDir(folder).entryInfoList(QDir::Files)) {
            if (m_suffixes.contains(info.suffix().toLower())) infos << info;
        }
    }

    // Sort naturally, so that "disk2" comes before "disk10"
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::ranges::stable_sort(infos, [&](const QFileInfo &a, const QFileInfo &b) {
        return collator.compare(a.fileName(), b.fileName()) < 0;
    });

    QStringList files;
    for (const auto &info : infos) files << QUrl::fromLocalFile(info.filePath()).toString();

    if (files != m_files) {
        m_files = files;
        emit changed();
    }
}

QFileInfoList
MediaFolder::findDiscs(const QString &folder)
{
    const QDir dir(folder);
    auto sheets = dir.entryInfoList({ "*.cue" }, QDir::Files);
    return sheets.isEmpty() ? dir.entryInfoList({ "*.iso", "*.bin" }, QDir::Files) : sheets;
}

bool
MediaFolder::holdsCopy(const fs::path &file) const
{
    QFile source(toQString(file));
    if (!source.open(QIODevice::ReadOnly)) return false;
    const auto data = source.readAll();

    // Check the numbered names, too (see makeUniquePath)
    const auto stem = file.stem().string(), extension = file.extension().string();

    for (isize nr = 1;; nr++) {

        QFile other(toQString(m_path / (stem + (nr > 1 ? std::to_string(nr) : "") + extension)));
        if (!other.exists()) return false;
        if (other.size() == data.size() && other.open(QIODevice::ReadOnly) && other.readAll() == data) return true;
    }
}

void
MediaFolder::create()
{
    if (m_path.empty()) throw std::runtime_error("There is no virtual machine.");

    std::error_code ec;
    fs::create_directories(m_path, ec);
    if (ec) throw IOError(IOError::DIR_CANT_CREATE, m_path);
}

void
MediaFolder::add(const QUrl &url)
{
    auto copy = [&](const fs::path &file) {

        if (holdsCopy(file)) return;

        const auto target = makeUniquePath(m_path / file.filename());

        std::error_code ec;
        fs::copy_file(file, target, ec);
        if (ec) throw IOError(IOError::FILE_CANT_CREATE, target);
    };

    if (m_layout == Layout::FILES && MediaArchive::isArchive(url)) {

        MediaArchive archive(url);
        const auto entries = archive.entries(m_suffixes);
        if (entries.empty()) throw std::runtime_error("The archive contains no suitable files.");

        create();
        for (const auto &entry : entries) copy(archive.unpack(entry.index).path());

    } else {

        // Other files would not show up in the list
        const QFileInfo info(url.toLocalFile());
        if (!m_suffixes.contains(info.suffix().toLower())) {
            throw IOError(IOError::FILE_TYPE_UNSUPPORTED, info.fileName().toStdString());
        }

        create();
        const fs::path file(url.toLocalFile().toStdWString());
        if (m_layout == Layout::DISCS) RVMFile::importDisc(file, m_path); else copy(file);
    }
    refresh();
}

void
MediaFolder::browse()
{
    create();
    refresh();

    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(toQString(m_path)))) {
        throw std::runtime_error("Can't open " + m_path.string());
    }
}
