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
#include "VideoPort.h"
#include "Atari.h"
#include "utl/gfx/Images.h"
#include <fstream>

namespace tiara {

VideoPort::VideoPort(Atari &ref) : SubComponent(ref)
{
    // Create random noise data
    noise.alloc(2 * Texture::texels);
    for (isize i = 0; i < noise.size; i++) {
        noise[i] = rand() % 2 ? Texture::black : Texture::white;
    }

    // Create the white-noise texture, redirecting the data source
    whiteNoise.pixels.dealloc();
    whiteNoise.pixels.ptr = noise.ptr;
    whiteNoise.pixels.size = Texture::texels;

    // Create the blank texture
    for (isize i = 0; i < blank.pixels.size; i++) {
        blank.pixels.ptr[i] = Texture::black;
    }
};

VideoPort::~VideoPort()
{
    // Don't free the white-noise framebuffer as it points to managed data
    whiteNoise.pixels.ptr = nullptr;
    whiteNoise.pixels.size = 0;
}

void
VideoPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

    }
}

i64
VideoPort::getOption(Opt option) const
{
    switch (option) {

        case Opt::VID_WHITE_NOISE:   return config.whiteNoise;

        default:
            fatalError;
    }
}

void
VideoPort::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::VID_WHITE_NOISE:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
VideoPort::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::VID_WHITE_NOISE:

            config.whiteNoise = (bool)value;
            return;

        default:
            fatalError;
    }
}

const class Texture &
VideoPort::getTexture(isize offset) const
{
    if (isPoweredOn()) {

        auto &result = tia.getStableBuffer(offset);
        info.value.latestGrabbedFrame = result.nr;
        return result;
    }
    if (config.whiteNoise) {

        whiteNoise.pixels.ptr = noise.ptr + (rand() % Texture::texels);
        whiteNoise.nr++;

        return whiteNoise;
    }

    return blank;
}

const class Texture &
VideoPort::getXRayTexture(isize offset) const
{
    return isPoweredOn() ? tia.getStableXRayBuffer(offset) : blank;
}

void
VideoPort::saveTexture(const fs::path &path, isize offset) const
{
    savePNG(getTexture(offset), path, 0, Texture::width, 0, Texture::height);
}

void
VideoPort::saveTexture(const fs::path &path, isize x1, isize x2, isize y1, isize y2,
                       isize offset) const
{
    savePNG(getTexture(offset), path, x1, x2, y1, y2);
}

std::vector<u8>
VideoPort::encodeTexture(isize offset) const
{
    return encodePNG(getTexture(offset), 0, Texture::width, 0, Texture::height);
}

std::vector<u8>
VideoPort::encodeTexture(isize x1, isize x2, isize y1, isize y2, isize offset) const
{
    return encodePNG(getTexture(offset), x1, x2, y1, y2);
}

std::vector<u8>
VideoPort::encodePNG(const Texture &texture, isize x1, isize x2, isize y1, isize y2) const
{
    constexpr isize stride = Texture::width;

    if (x1 < 0 || x2 > stride || x1 >= x2 || y1 < 0 || y2 > Texture::height || y1 >= y2)
        throw utl::Error(0, "Invalid texture cutout");

    auto format = static_cast<utl::TexelFormat>(host.getConfig().texFormat);

    return utl::encodePNG(texture.pixels.ptr + y1 * stride + x1, x2 - x1, y2 - y1, stride, 1, format);
}

void
VideoPort::savePNG(const Texture &texture, const fs::path &path,
                   isize x1, isize x2, isize y1, isize y2) const
{
    auto png = encodePNG(texture, x1, x2, y1, y2);

    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char *>(png.data()), std::streamsize(png.size()));
    if (!file)
        throw utl::Error(0, "Can't write " + path.string());
}

void
VideoPort::buffersWillSwap()
{
    // Check if the texture has been grabbed
    auto grabbed = info.value.latestGrabbedFrame;
    auto current = tia.getStableBuffer().nr;

    if (grabbed < current) {

        droppedFrames++;
        logmsg(LOG_TIM, "Frame %lld dropped (total: %ld latest: %lld)\n",
            current, droppedFrames, grabbed);
    }
}

void
VideoPort::findInnerArea(isize &x1, isize &x2, isize &y1, isize &y2) const
{
    x1 = 0;
    x2 = Tex::width - 1;
    y1 = 0;
    y2 = Tex::height - 1;
}

void
VideoPort::findInnerAreaNormalized(double &x1, double &x2, double &y1, double &y2) const
{
    isize ix1, ix2, iy1, iy2;
    findInnerArea(ix1, ix2, iy1, iy2);

    x1 = double(ix1) / (Tex::width - 1);
    x2 = double(ix2) / (Tex::width - 1);
    y1 = double(iy1) / (Tex::height - 1);
    y2 = double(iy2) / (Tex::height - 1);
}

void
VideoPort::endFrame()
{
    auto height = tia.getY();

    /* Ignore frames that are much too short. They are drawn by games that don't
     * generate a proper VSYNC signal, or while a game starts.
     */
    if (height < 200) return;

    // The games rarely stick to the official number of lines
    if (height < (NTSC::HEIGHT + PAL::HEIGHT) / 2) {

        if (ntsc < 32) ntsc++;
        if (pal > 0) pal--;

    } else {

        if (pal < 32) pal++;
        if (ntsc > 0) ntsc--;
    }
}

TIARevision
VideoPort::predict() const
{
    auto is50Hz = pal == 32;
    auto is60Hz = ntsc == 32;

    /* The number of lines reveals the refresh rate, but not the color palette.
     * If the standard of the cartridge is known, it decides.
     */
    switch (cartPort.getTraits().video) {

        case CartVideo::PAL:

            if (is50Hz) return TIARevision::PAL;
            if (is60Hz) return TIARevision::PAL60;
            break;

        case CartVideo::SECAM:

            if (is50Hz) return TIARevision::SECAM;
            if (is60Hz) return TIARevision::SECAM60;
            break;

        default:

            if (is50Hz) return TIARevision::PAL;
            if (is60Hz) return TIARevision::NTSC;
            break;
    }

    return tia.getConfig().revision;
}

}
