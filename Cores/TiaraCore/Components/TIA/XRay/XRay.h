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

#include "XRayTypes.h"
#include "SubComponent.h"
#include "Texture.h"
#include "utl/gfx/Colors.h"
#include <vector>

namespace tiara {

/* X-Ray makes the inner workings of the TIA visible. It records the state of
 * the machine in each color clock cycle and derives a texture from it, which
 * can be merged into the picture or displayed on its own.
 *
 * The recording only observes the machine. It runs as long as X-Ray is active.
 */
class XRay final : public SubComponent {

    friend class TIA;

    Descriptions descriptions = {{

        .type           = Class::XRay,
        .name           = "XRay",
        .description    = "X-Ray Visualizer",
        .shell          = "xray"
    }};

    Options options = {

        Opt::XRAY_MODE,
        Opt::XRAY_OVERLAY,
        Opt::XRAY_OVERLAY_STYLE,
        Opt::XRAY_OVERLAY_OPACITY,
        Opt::XRAY_CUT_LAYERS,
        Opt::XRAY_CHANNEL0,
        Opt::XRAY_CHANNEL1,
        Opt::XRAY_CHANNEL2,
        Opt::XRAY_CHANNEL3,
        Opt::XRAY_CHANNEL4,
        Opt::XRAY_CHANNEL5,
        Opt::XRAY_CHANNEL6,
        Opt::XRAY_CHANNEL7,
        Opt::XRAY_CHANNEL8,
        Opt::XRAY_COLOR0,
        Opt::XRAY_COLOR1,
        Opt::XRAY_COLOR2,
        Opt::XRAY_COLOR3,
        Opt::XRAY_COLOR4,
        Opt::XRAY_COLOR5,
        Opt::XRAY_COLOR6,
        Opt::XRAY_COLOR7,
        Opt::XRAY_COLOR8,
        Opt::XRAY_COMPOSITOR
    };

    // Current configuration
    XRayConfig config = { };

    /* The recorded signals, with one entry per texel. The emulator writes into
     * the working buffer. The other buffer contains the previous frame. Both
     * are swapped at the end of each frame.
     */
    std::vector<RecordedSignals> working = std::vector<RecordedSignals>(Texture::texels);
    std::vector<RecordedSignals> stable = std::vector<RecordedSignals>(Texture::texels);

    // The TIA register the CPU writes to in the current cycle
    TIARegister reg = TIA_VOID;


    //
    // Methods
    //

public:

    XRay(Atari &ref) : SubComponent(ref) { }

    XRay& operator= (const XRay& other) {

        CLONE(config)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) {

        if (isResetter(worker)) return;

        worker

        << config.mode
        << config.overlay
        << config.compositor
        << config.displayMode
        << config.opacity
        << config.channel
        << config.cutLayers
        << config.color;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;
    void _didLoad() override;
    void _pause() override;


    //
    // Methods from Configurable
    //

public:

    const XRayConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Recording
    //

public:

    // Indicates whether signals are recorded
    bool isActive() const { return config.mode != XRayMode::NONE; }

    // Returns the signals of the previous frame (one entry per texel)
    const RecordedSignals *getSignals(isize line) const;

private:

    // Reads all signals in the current color clock cycle
    RecordedSignals capture(isize objects, TIAColor color) const;

    // Records the current color clock cycle
    void record(const RecordedSignals &signals);

    // Deletes everything that has been recorded
    void clear();


    //
    // Visualizing
    //

public:

    // Returns the channel of a register write (if any)
    static std::optional<XRayChannel> channelOf(TIARegister reg);

    // Returns the layer that has provided a pixel
    static XRayLayer layerOf(const RecordedSignals &signals);

private:

    // Finishes the current frame
    void endFrame(u32 *emuTexture, u32 *xrayTexture);

    // Redraws the latest X-Ray texture (e.g., after changing a color)
    void refresh();

    // Recomputes the X-Ray texture. A black texel has no effect
    void draw(u32 *xrayTexture) const;
    void drawSignals(u32 *xrayTexture) const;
    void drawLayers(u32 *xrayTexture) const;
    void drawCrosshairs(u32 *xrayTexture) const;

    // Merges the X-Ray texture into the emulator texture
    void computeOverlay(u32 *emuTexture, const u32 *xrayTexture) const;
    template <TexelFormat F> void computeOverlay(u32 *emuTexture, const u32 *xrayTexture) const;

    // Translates a color into the texture format of the host
    u32 texel(const RgbColor &color) const;

    // Returns the color of a channel or layer
    RgbColor rgb(isize nr) const;
};

}
