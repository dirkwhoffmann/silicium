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

#pragma once

#include "VideoPortTypes.h"
#include "TIATypes.h"
#include "SubComponent.h"
#include "Texture.h"

namespace tiara {

class VideoPort final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::VideoPort,
        .name           = "Video",
        .description    = "Video Port",
        .shell          = "video"
    }};

    Options options = {

        Opt::VID_WHITE_NOISE
    };

    // Current configuration
    VideoPortConfig config = { };

public:

    // State and metrics (the info is backed by a variable, see grabbing)
    mutable utl::Backed<VideoPortInfo> info;
    utl::Backed<VideoPortStats> metrics = utl::Backed<VideoPortStats>([this] { return cacheStats(); });

private:

    // Number of frames that have not been grabbed in time
    isize droppedFrames = 0;

    // Number of recent frames that had the length of a PAL or an NTSC frame
    isize pal = 0;
    isize ntsc = 0;

    // Predefined frame buffers
    mutable Texture whiteNoise;
    Texture blank;

    //  White noise data
    utl::Buffer <Texel> noise;

    //
    // Methods
    //

public:

    VideoPort(Atari &ref);
    ~VideoPort();

    const Descriptions &getDescriptions() const override { return descriptions; }

    VideoPortStats cacheStats() const { return VideoPortStats { .droppedFrames = droppedFrames }; }

    VideoPort& operator= (const VideoPort& other) {

        CLONE(config)
        CLONE(pal)
        CLONE(ntsc)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T>
    void serialize(T& worker)
    {
        if (isSoftResetter(worker)) return;

        worker

        << pal
        << ntsc;

        if (isResetter(worker)) return;

        worker

        << config.whiteNoise;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

private:

    void _dump(Category category, std::ostream &os) const override;


    //
    // Methods from Configurable
    //

public:

    const VideoPortConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Getting textures
    //

public:

    // Returns a pointer to the emulator texture
    const class Texture &getTexture(isize offset = 0) const;
    const class Texture &getXRayTexture(isize offset = 0) const;

    /* Saves the stable emulator texture as a PNG file.
     *
     * The cutout is given in texels of the texture (x: 0 ... Texture::width,
     * y: 0 ... Texture::height). The upper bounds x2 and y2 are exclusive.
     * Without a cutout, the entire texture is saved. Throws if the cutout is
     * empty or exceeds the texture.
     */
    void saveTexture(const fs::path &path, isize offset = 0) const;
    void saveTexture(const fs::path &path, isize x1, isize x2, isize y1, isize y2,
                     isize offset = 0) const;

    /* Encodes the stable emulator texture as PNG data. The
     * cutout semantics are the same as above.
     */
    std::vector<u8> encodeTexture(isize offset = 0) const;
    std::vector<u8> encodeTexture(isize x1, isize x2, isize y1, isize y2,
                                  isize offset = 0) const;

private:

    std::vector<u8> encodePNG(const Texture &texture,
                              isize x1, isize x2, isize y1, isize y2) const;
    void savePNG(const Texture &texture, const fs::path &path,
                 isize x1, isize x2, isize y1, isize y2) const;

public:

    // Informs the video port about a buffer swap
    void buffersWillSwap();

    // Determines the active texture area by auto-detecting border pixels
    void findInnerArea(isize &x1, isize &x2, isize &y1, isize &y2) const;
    void findInnerAreaNormalized(double &x1, double &x2, double &y1, double &y2) const;


    //
    // Detecting the TV standard
    //

public:

    /* Invoked at the end of each frame. The console doesn't know the TV standard
     * a game has been made for. It is derived from the number of lines.
     */
    void endFrame();

    // Returns the most plausible chip revision
    TIARevision predict() const;
};

}
