// -----------------------------------------------------------------------------
// This file is part of Tiara
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#include "tiaraconfig.h"
#include "Snapshot.h"
#include "MediaError.h"
#include "Atari.h"

namespace tiara {

Thumbnail *
Thumbnail::makeWithAtari(const Atari &atari, isize dx, isize dy)
{
    Thumbnail *screenshot = new Thumbnail();
    screenshot->take(atari, dx, dy);

    return screenshot;
}

void
Thumbnail::take(const Atari &atari, isize dx, isize dy)
{
    auto &traits = atari.tia.getTraits();

    isize xStart = FIRST_VISIBLE_PIXEL;
    isize yStart = traits.firstVisibleLine;

    width = i32(VISIBLE_PIXELS / dx);
    height = i32(traits.visibleHeight / dy);

    u32 *target = screen;
    u32 *source = (u32 *)atari.videoPort.getTexture().pixels.ptr;
    source += xStart + yStart * Texture::width;

    for (isize y = 0; y < height; y++) {
        for (isize x = 0; x < width; x++) {
            target[x] = source[x * dx];
        }
        source += Texture::width * dy;
        target += width;
    }

    timestamp = time(nullptr);
}

bool
Snapshot::isCompatible(const fs::path &path)
{
    auto suffix = utl::uppercased(path.extension().string());
    return suffix == ".TIASNAP";
}

bool
Snapshot::isCompatible(const u8 *buf, isize len)
{
    if (len < isize(sizeof(SnapshotHeader))) return false;
    return utl::matchingBufferHeader(buf, string("TIAR"));
}

bool
Snapshot::isCompatible(const Buffer<u8> &buf)
{
    return isCompatible(buf.ptr, buf.size);
}

Snapshot::Snapshot(isize capacity)
{
    init(capacity + sizeof(SnapshotHeader));

    SnapshotHeader *header = (SnapshotHeader *)data.ptr;

    header->magic[0] = 'T';
    header->magic[1] = 'I';
    header->magic[2] = 'A';
    header->magic[3] = 'R';
    header->major = SNP_MAJOR;
    header->minor = SNP_MINOR;
    header->subminor = SNP_SUBMINOR;
    header->beta = SNP_BETA;
    header->rawSize = i32(data.size);
}

Snapshot::Snapshot(Atari &atari) : Snapshot(atari.size())
{
    takeScreenshot(atari);

    if CONSTEXPR (SNP_VERIFY) atari.dump(Category::State);
    atari.saveState(getSnapshotData());
}

Snapshot::Snapshot(Atari &atari, Compressor compressor) : Snapshot(atari)
{
    compress(compressor);
}

void
Snapshot::finalizeRead()
{
    if (SNAP_TOO_OLD) throw MediaError(MediaError::SNAP_TOO_OLD);
    if (SNAP_TOO_NEW) throw MediaError(MediaError::SNAP_TOO_NEW);
    if (SNAP_IS_BETA) throw MediaError(MediaError::SNAP_IS_BETA);

    if (isTooOld()) throw MediaError(MediaError::SNAP_TOO_OLD);
    if (isTooNew()) throw MediaError(MediaError::SNAP_TOO_NEW);
    if (isBeta() && !betaRelease) throw MediaError(MediaError::SNAP_IS_BETA);
}

std::pair <isize,isize>
Snapshot::previewImageSize() const
{
    return { getThumbnail().width, getThumbnail().height };
}

const u32 *
Snapshot::previewImageData() const
{
    return getThumbnail().screen;
}

time_t
Snapshot::timestamp() const
{
    return getThumbnail().timestamp;
}

bool
Snapshot::isTooOld() const
{
    auto header = getHeader();

    return
    header->major != SNP_MAJOR ? header->major < SNP_MAJOR :
    header->minor != SNP_MINOR ? header->minor < SNP_MINOR :
    header->subminor < SNP_SUBMINOR;
}

bool
Snapshot::isTooNew() const
{
    auto header = getHeader();

    return
    header->major != SNP_MAJOR ? header->major > SNP_MAJOR :
    header->minor != SNP_MINOR ? header->minor > SNP_MINOR :
    header->subminor > SNP_SUBMINOR;
}

bool
Snapshot::isBeta() const
{
    return getHeader()->beta != 0;
}

void
Snapshot::takeScreenshot(Atari &atari)
{
    ((SnapshotHeader *)data.ptr)->screenshot.take(atari);
}

void
Snapshot::compress(Compressor compressor)
{
    logmsg(LOG_SNP, "compress(%s)\n", CompressorEnum::key(compressor));

    if (!isCompressed()) {

        logmsg(LOG_SNP, "Compressing %ld bytes (hash: 0x%x)...", data.size, data.fnv32());

        {   auto watch = utl::StopWatch(LOG_SNP != LOG_OFF, "");

            data.compress(compressor, sizeof(SnapshotHeader));

            getHeader()->compressor = u8(compressor);
        }
        logmsg(LOG_SNP, "Compressed size: %ld bytes\n", data.size);
    }
}
void
Snapshot::uncompress()
{
    logmsg(LOG_SNP, "uncompress(%s)\n", CompressorEnum::key(compressor()));

    if (isCompressed()) {

        isize expectedSize = getHeader()->rawSize;

        logmsg(LOG_SNP, "Uncompressing %ld bytes...", data.size);

        {   auto watch = utl::StopWatch(LOG_SNP != LOG_OFF, "");

            data.uncompress(compressor(), sizeof(SnapshotHeader), expectedSize);

            getHeader()->compressor = u8(Compressor::NONE);
        }
        logmsg(LOG_SNP, "Uncompressed size: %ld bytes (hash: 0x%x)\n", data.size, data.fnv32());

        if (getHeader()->rawSize != expectedSize) {

            logmsg(LOG_WARN, "Snaphot size: %ld. Expected: %ld\n", data.size, expectedSize);
            fatalError;
        }
    }
}

}
