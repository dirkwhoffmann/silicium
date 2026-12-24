// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "utl/storage/ZipArchive.h"
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QUrl>
#include <memory>
#include <vector>

/* A media file that is ready to be read. If the file has been unpacked from an
 * archive, it resides in a temporary folder, which is deleted together with the
 * last copy of this object.
 */
class MediaFile {

    utl::fs::path m_path;
    std::shared_ptr<QTemporaryDir> m_folder;

public:

    MediaFile() = default;

    /* Provides the file a URL refers to. If the URL names a file inside an
     * archive (see MediaArchive::url()), the file is unpacked. Throws on error.
     */
    explicit MediaFile(const QUrl &url);

    MediaFile(const utl::fs::path &path, std::shared_ptr<QTemporaryDir> folder) : m_path(path), m_folder(folder) { }

    const utl::fs::path &path() const { return m_path; }
};

/* A ZIP archive with media files. Reading the list of files doesn't unpack
 * anything, so it can be done while an archive is dragged over a window.
 */
class MediaArchive {

public:

    struct Entry {

        // Position inside the archive
        int index = 0;

        // Name of the file, including the folders inside the archive
        QString path;

        // Name of the file without folders
        QString name;

        // Lowercase suffix without the dot
        QString suffix;
    };

private:

    utl::fs::path m_path;
    utl::ZipArchive m_zip;

    // The names as they are stored in the archive. The encoding may be unknown.
    std::vector<std::string> m_names;

    // The files, sorted naturally
    std::vector<Entry> m_entries;

public:

    // Opens an archive. Throws on error.
    explicit MediaArchive(const utl::fs::path &path);
    explicit MediaArchive(const QUrl &url);

    // Checks if a file is an archive (by looking at the name)
    static bool isArchive(const utl::fs::path &path);
    static bool isArchive(const QUrl &url);

    // Returns the files in the archive without those that are hidden
    const std::vector<Entry> &entries() const { return m_entries; }

    // Returns the files that have one of the given suffixes
    std::vector<Entry> entries(const QStringList &suffixes) const;

    // Returns a URL referring to a file inside the archive
    QUrl url(const Entry &entry) const;

    // Returns the URL of the archive, given the URL of a file inside
    static QUrl archiveUrl(const QUrl &url) { return url.adjusted(QUrl::RemoveFragment); }

    /* Unpacks a file into a temporary folder. Throws if the file is damaged,
     * protected by a password or larger than the limit (in bytes).
     */
    MediaFile unpack(int index, utl::isize limit = 1024 * 1024 * 1024);
};
