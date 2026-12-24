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
#include <istream>
#include <memory>
#include <optional>
#include <string>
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

/* A ZIP archive or a folder with media files. Listing the files is quick, so it
 * can be done while an archive is dragged over a window: of an archive, only CUE
 * sheets are unpacked, and the number of files in a folder is limited.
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

        // Size in bytes (known for the files in a folder only)
        utl::isize size = 0;

        // Indicates that the file seems to be the image of a compact disc
        bool disc = false;
    };

    // The maximum number of items in a folder and the number of levels searched
    static constexpr int maxItems = 1000;
    static constexpr int maxLevels = 5;

private:

    utl::fs::path m_path;
    // Not set if this is a folder
    std::optional<utl::ZipArchive> m_zip;

    // The names as they are stored in the archive. The encoding may be unknown.
    std::vector<std::string> m_names;

    // All files except the hidden ones, sorted naturally
    std::vector<Entry> m_files;

    // The same without the files that belong to a CUE sheet
    std::vector<Entry> m_entries;

public:

    // Opens an archive or a folder. Throws on error.
    explicit MediaArchive(const utl::fs::path &path);
    explicit MediaArchive(const QUrl &url);

    /* Checks if a file is an archive (by looking at the name) or a folder.
     * Virtual machines are folders, too, but they don't count.
     */
    static bool isArchive(const utl::fs::path &path);
    static bool isArchive(const QUrl &url);

    bool isFolder() const { return !m_zip; }

    // Converts a URL. The URL of a folder may end with a slash, the path doesn't.
    static utl::fs::path localPath(const QUrl &url);

    // Returns the names of the files a CUE sheet refers to
    static std::vector<std::string> sheetFiles(std::istream &sheet);

    /* Returns the files in the archive. Files that are hidden or belong to a CUE
     * sheet are left out.
     */
    const std::vector<Entry> &entries() const { return m_entries; }

    /* Returns the files that have one of the given suffixes. If 'cue' is among
     * them, only the images of compact discs are returned.
     */
    std::vector<Entry> entries(const QStringList &suffixes) const;

    // Returns a URL referring to a file inside the archive
    QUrl url(const Entry &entry) const;

    // Returns the URL of the archive, given the URL of a file inside
    static QUrl archiveUrl(const QUrl &url) { return url.adjusted(QUrl::RemoveFragment); }

    /* Unpacks a file into a temporary folder. The files a CUE sheet refers to
     * are unpacked, too. Throws if a file is missing, damaged, protected by a
     * password or larger than the limit (in bytes). Files in a folder are used
     * where they are.
     */
    MediaFile unpack(int index, utl::isize limit = 1024 * 1024 * 1024);

private:

    void addFile(const QString &path, utl::isize size = 0);
    void readFolder();
    void readZip();

    // Returns the files a CUE sheet in the archive refers to. Throws if one is missing.
    std::vector<Entry> tracks(const Entry &sheet);

    // Unpacks a file of any size without loading it into memory
    void unpackLarge(const Entry &entry, const utl::fs::path &folder, utl::isize limit);
};
