// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "MediaArchive.h"
#include "utl/io.h"
#include <QCollator>
#include <QFileInfo>
#include <QStringDecoder>
#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace utl;

fs::path
MediaArchive::localPath(const QUrl &url)
{
    auto path = url.toLocalFile();
    while (path.size() > 1 && path.endsWith('/')) path.chop(1);
    return fs::path(path.toStdWString());
}

// Most archives store the names in UTF-8. Old ones use the code page of the author's computer.
static QString
decodeName(const std::string &name)
{
    QStringDecoder decoder(QStringDecoder::Utf8);
    QString result = decoder.decode(QByteArrayView(name.data(), qsizetype(name.size())));

    if (decoder.hasError()) result = QString::fromLatin1(name.data(), qsizetype(name.size()));

    // Archives created on Windows may contain backslashes
    return result.replace('\\', '/');
}

//
// MediaFile
//

MediaFile::MediaFile(const QUrl &url)
{
    if (url.hasFragment() && MediaArchive::isArchive(url)) {
        *this = MediaArchive(url).unpack(url.fragment().toInt());
    } else {
        m_path = MediaArchive::localPath(url);
    }
}

//
// MediaArchive
//

MediaArchive::MediaArchive(const QUrl &url) : MediaArchive(localPath(url))
{

}

MediaArchive::MediaArchive(const fs::path &path) : m_path(path)
{
    if (fs::is_directory(path)) readFolder(); else readZip();

    // Sort naturally, so that "disk2" comes before "disk10"
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::ranges::stable_sort(m_files, [&](const Entry &a, const Entry &b) {
        return collator.compare(a.path, b.path) < 0;
    });

    // Leave out the files that belong to a CUE sheet
    std::set<int> hidden;
    for (const auto &entry : m_files) {

        if (entry.suffix != "cue") continue;

        // Errors are reported when the sheet is unpacked
        try { for (const auto &track : tracks(entry)) hidden.insert(track.index); } catch (...) { }
    }
    std::ranges::copy_if(m_files, std::back_inserter(m_entries), [&](const Entry &entry) {
        return !hidden.contains(entry.index);
    });
}

void
MediaArchive::addFile(const QString &path, isize size)
{
    const auto index = int(m_names.size()) - 1;
    const auto parts = path.split('/', Qt::SkipEmptyParts);

    // Skip hidden files and the resource forks added by macOS
    const bool hidden = std::ranges::any_of(parts, [](const QString &part) {
        return part.startsWith('.') || part == "__MACOSX";
    });
    if (hidden || parts.isEmpty()) return;

    const auto suffix = QFileInfo(parts.last()).suffix().toLower();

    // Many programs use BIN files. Only large ones can be discs. In an archive, the size is unknown.
    const bool disc = suffix == "cue" || suffix == "iso" || (suffix == "bin" && size > 2 * 1024 * 1024);

    m_files.push_back({

        .index  = index,
        .path   = path,
        .name   = parts.last(),
        .suffix = suffix,
        .size   = size,
        .disc   = disc
    });
}

void
MediaArchive::readZip()
{
    m_zip.emplace(m_path);

    for (const auto &name : m_zip->listFiles()) {

        m_names.push_back(name);
        addFile(decodeName(name));
    }
}

void
MediaArchive::readFolder()
{
    std::error_code ec;
    auto it = fs::recursive_directory_iterator(m_path, fs::directory_options::skip_permission_denied, ec);
    if (ec) throw IOError(IOError::DIR_ACCESS_DENIED, m_path);

    // The user may have dropped a folder such as the home folder by mistake
    for (int count = 0; it != fs::recursive_directory_iterator(); it.increment(ec)) {

        if (++count > maxItems) {
            throw std::runtime_error("The folder contains too many files. Up to " + std::to_string(maxItems) + " are supported.");
        }

        const auto &path = it->path();
        const auto name = path.filename().string();

        if (it->is_directory(ec)) {

            const bool skip = name.starts_with(".") || lowercased(path.extension().string()) == ".rvm";
            if (skip || it.depth() + 1 >= maxLevels) it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file(ec)) continue;

        const auto size = it->file_size(ec);
        if (ec) continue;

        const auto relative = path.lexically_relative(m_path);
        m_names.push_back(relative.string());
        addFile(QString::fromStdWString(relative.generic_wstring()), isize(size));
    }
}

std::vector<std::string>
MediaArchive::sheetFiles(std::istream &sheet)
{
    std::vector<std::string> result;

    for (std::string line; std::getline(sheet, line);) {

        // Skip the byte order mark which some programs write
        if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);

        std::istringstream ss(line);
        std::string cmd, name;
        ss >> cmd >> std::ws;
        if (lowercased(cmd) != "file") continue;

        // The name is enclosed in quotes if it contains spaces
        if (ss.peek() == '"') {
            ss.get();
            std::getline(ss, name, '"');
        } else {
            ss >> name;
        }
        result.push_back(name);
    }
    return result;
}

std::vector<MediaArchive::Entry>
MediaArchive::tracks(const Entry &sheet)
{
    // Sheets are small. Everything else is not a sheet.
    constexpr isize maxSheetSize = 256 * 1024;

    std::stringstream contents;
    if (m_zip) {

        m_zip->sizeLimit = maxSheetSize;
        const auto data = m_zip->uncompress(m_names[usize(sheet.index)]);
        contents.write(reinterpret_cast<const char *>(data.data()), std::streamsize(data.size()));

    } else if (sheet.size <= maxSheetSize) {

        contents << std::ifstream(m_path / m_names[usize(sheet.index)], std::ios::binary).rdbuf();
    }

    // Ignore the case and the different ways to encode umlauts
    auto key = [](const QString &path) { return path.normalized(QString::NormalizationForm_C).toCaseFolded(); };
    const auto folder = key(sheet.path.left(sheet.path.size() - sheet.name.size()));

    std::vector<Entry> result;
    for (const auto &file : sheetFiles(contents)) {

        // Look for the file at the given location first, then next to the sheet (as CdImage::locate() does)
        const auto name = key(decodeName(file));
        auto find = [&](const QString &path) {
            return std::ranges::find_if(m_files, [&](const Entry &entry) { return key(entry.path) == path; });
        };
        auto it = find(folder + name);
        if (it == m_files.end()) it = find(folder + name.section('/', -1));
        if (it == m_files.end()) throw IOError(IOError::FILE_NOT_FOUND, file);

        // A file may contain several tracks
        if (std::ranges::find(result, it->index, &Entry::index) == result.end()) result.push_back(*it);
    }
    return result;
}

bool
MediaArchive::isArchive(const fs::path &path)
{
    std::error_code ec;
    const auto suffix = lowercased(path.extension().string());
    if (fs::is_directory(path, ec)) return suffix != ".rvm";
    return suffix == ".zip" && fs::is_regular_file(path, ec);
}

bool
MediaArchive::isArchive(const QUrl &url)
{
    return url.isLocalFile() && isArchive(localPath(url));
}

std::vector<MediaArchive::Entry>
MediaArchive::entries(const QStringList &suffixes) const
{
    std::vector<Entry> result;
    const bool discs = suffixes.contains("cue");

    std::ranges::copy_if(m_entries, std::back_inserter(result), [&](const Entry &entry) {
        return suffixes.contains(entry.suffix) && (entry.disc || !discs);
    });
    return result;
}

QUrl
MediaArchive::url(const Entry &entry) const
{
    if (isFolder()) {
        return QUrl::fromLocalFile(QString::fromStdWString((m_path / m_names[usize(entry.index)]).wstring()));
    }

    auto result = QUrl::fromLocalFile(QString::fromStdWString(m_path.wstring()));
    result.setFragment(QString::number(entry.index));
    return result;
}

MediaFile
MediaArchive::unpack(int index, isize limit)
{
    auto it = std::ranges::find(m_files, index, &Entry::index);
    if (it == m_files.end()) throw IOError(IOError::FILE_NOT_FOUND, m_path);

    if (isFolder()) return MediaFile(m_path / m_names[usize(index)], nullptr);

    auto folder = std::make_shared<QTemporaryDir>();
    if (!folder->isValid()) throw std::runtime_error("Can't create a temporary folder.");

    if (it->disc) {

        const auto target = fs::path(folder->path().toStdWString());
        if (it->suffix == "cue") for (const auto &track : tracks(*it)) unpackLarge(track, target, limit);
        unpackLarge(*it, target, limit);
        return MediaFile(target / it->name.toStdWString(), folder);
    }

    m_zip->sizeLimit = limit;
    const auto data = m_zip->uncompress(m_names[usize(index)]);

    // Keep the name, as it may show up in the emulator
    const auto path = fs::path(folder->filePath(it->name).toStdWString());

    std::ofstream os(path, std::ios::binary);
    if (!os) throw IOError(IOError::FILE_CANT_CREATE, path);
    os.write(reinterpret_cast<const char *>(data.data()), std::streamsize(data.size()));
    os.close();
    if (!os) throw IOError(IOError::FILE_CANT_WRITE, path);

    return MediaFile(path, folder);
}

void
MediaArchive::unpackLarge(const Entry &entry, const fs::path &folder, isize limit)
{
    // The archive decides about the location inside the folder. Move the file up afterwards.
    const auto &name = m_names[usize(entry.index)];
    const auto unpacked = folder / ".unpacked";
    const auto target = folder / entry.name.toStdWString();

    fs::create_directories(unpacked);
    m_zip->sizeLimit = limit;
    m_zip->uncompress(name, unpacked);
    fs::rename(unpacked / name, target);
    fs::remove_all(unpacked);

    // Use the same date each time, so that a disc is recognized if it is unpacked again (see RVMFile::importDisc)
    fs::last_write_time(target, fs::last_write_time(m_path));
}
