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
#include <stdexcept>

using namespace utl;

static fs::path
toPath(const QUrl &url)
{
    return fs::path(url.toLocalFile().toStdWString());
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
        m_path = toPath(url);
    }
}

//
// MediaArchive
//

MediaArchive::MediaArchive(const QUrl &url) : MediaArchive(toPath(url))
{

}

MediaArchive::MediaArchive(const fs::path &path) : m_path(path), m_zip(path), m_names(m_zip.listFiles())
{
    for (usize i = 0; i < m_names.size(); i++) {

        const auto name = decodeName(m_names[i]);
        const auto parts = name.split('/', Qt::SkipEmptyParts);

        // Skip hidden files and the resource forks added by macOS
        const bool hidden = std::ranges::any_of(parts, [](const QString &part) {
            return part.startsWith('.') || part == "__MACOSX";
        });
        if (hidden || parts.isEmpty()) continue;

        m_entries.push_back({

            .index  = int(i),
            .path   = name,
            .name   = parts.last(),
            .suffix = QFileInfo(parts.last()).suffix().toLower()
        });
    }

    // Sort naturally, so that "disk2" comes before "disk10"
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::ranges::stable_sort(m_entries, [&](const Entry &a, const Entry &b) {
        return collator.compare(a.path, b.path) < 0;
    });
}

bool
MediaArchive::isArchive(const fs::path &path)
{
    std::error_code ec;
    return lowercased(path.extension().string()) == ".zip" && fs::is_regular_file(path, ec);
}

bool
MediaArchive::isArchive(const QUrl &url)
{
    return url.isLocalFile() && isArchive(toPath(url));
}

std::vector<MediaArchive::Entry>
MediaArchive::entries(const QStringList &suffixes) const
{
    std::vector<Entry> result;

    std::ranges::copy_if(m_entries, std::back_inserter(result), [&](const Entry &entry) {
        return suffixes.contains(entry.suffix);
    });
    return result;
}

QUrl
MediaArchive::url(const Entry &entry) const
{
    auto result = QUrl::fromLocalFile(QString::fromStdWString(m_path.wstring()));
    result.setFragment(QString::number(entry.index));
    return result;
}

MediaFile
MediaArchive::unpack(int index, isize limit)
{
    auto it = std::ranges::find(m_entries, index, &Entry::index);
    if (it == m_entries.end()) throw IOError(IOError::FILE_NOT_FOUND, m_path);

    m_zip.sizeLimit = limit;
    const auto data = m_zip.uncompress(m_names[usize(index)]);

    auto folder = std::make_shared<QTemporaryDir>();
    if (!folder->isValid()) throw std::runtime_error("Can't create a temporary folder.");

    // Keep the name, as it may show up in the emulator
    const auto path = fs::path(folder->filePath(it->name).toStdWString());

    std::ofstream os(path, std::ios::binary);
    if (!os) throw IOError(IOError::FILE_CANT_CREATE, path);
    os.write(reinterpret_cast<const char *>(data.data()), std::streamsize(data.size()));
    os.close();
    if (!os) throw IOError(IOError::FILE_CANT_WRITE, path);

    return MediaFile(path, folder);
}
