// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "ColorFilter.h"
#include "SettingHelpers.h"

#include <cmath>

namespace shaderlib {

SettingGroups
ColorFilter::settings()
{
    // The strength of the Gauss filter only depends on the width
    auto usesHeight = [](const Settings &settings) {
        return settings.getInt("COLORFILTER.BLUR_FILTER") != Blur::Gauss;
    };

    return {

        {
            .title = "Textures",
            .enableKey = "",
            .settings = {

                menu("COLORFILTER.RESAMPLE_FILTER", "Resampler", Resampler::Bilinear,
                     { { "Bilinear", Resampler::Bilinear }, { "Lanczos", Resampler::Lanczos } })
            }
        },
        {
            .title = "Filter",
            .enableKey = "COLORFILTER.FILTER_ENABLE",
            .settings = {

                toggle("COLORFILTER.FILTER_ENABLE", "Enable", 0),
                menu("COLORFILTER.PALETTE", "Palette", 0,
                     { { "Color", 0 }, { "Black and White", 1 }, { "Paper White", 2 },
                       { "Green", 3 }, { "Amber", 4 }, { "Sepia", 5 } }),
                menu("COLORFILTER.BLUR_FILTER", "Blur Filter", Blur::Box,
                     { { "Box", Blur::Box }, { "Tent", Blur::Tent }, { "Gauss", Blur::Gauss } }),
                slider("COLORFILTER.BLUR_RADIUS_X", "Blur Width", 0.1f, 20, 0.1f, 1),
                slider("COLORFILTER.BLUR_RADIUS_Y", "Blur Height", 0.1f, 20, 0.1f, 1, usesHeight),
                slider("COLORFILTER.RESAMPLE_SCALE_X", "Scale X", 0.1f, 1, 0.01f, 1),
                slider("COLORFILTER.RESAMPLE_SCALE_Y", "Scale Y", 0.1f, 1, 0.01f, 1)
            }
        }
    };
}

void
ColorFilter::beginFrame()
{
    pass.beginFrame();
    blur.beginFrame();
    resampler.beginFrame();
}

bool
ColorFilter::run(const Context &context, const Settings &settings, QRhiTexture *input, QRhiTexture *output)
{
    if (!context.rhi || !input || !output) return false;

    auto get = [&](const char *key) { return settings.get(std::string("COLORFILTER.") + key); };
    auto getInt = [&](const char *key) { return settings.getInt(std::string("COLORFILTER.") + key); };

    const auto size = output->pixelSize();
    const auto resampling = Resampler::Type(getInt("RESAMPLE_FILTER"));

    if (!getInt("FILTER_ENABLE")) return resampler.run(context, resampling, input, output);

    // Pass 1: Scale the picture to its final size
    if (input->pixelSize() != size) {

        ensureTexture(context.rhi, scaled, size);
        if (!resampler.run(context, resampling, input, scaled.get())) return false;
        input = scaled.get();
    }

    // Pass 2: Change the colors
    ensureTexture(context.rhi, colorized, size);
    const qint32 uniforms[1] { getInt("PALETTE") };
    if (!pass.run(context, { { input, Filter::Nearest } }, { colorized.get() }, uniforms)) return false;

    // Pass 3: Blur the picture
    const QSizeF radius(get("BLUR_RADIUS_X"), get("BLUR_RADIUS_Y"));
    const auto type = Blur::Type(getInt("BLUR_FILTER"));
    const QSize smallSize(int(std::ceil(float(size.width()) * get("RESAMPLE_SCALE_X"))),
                          int(std::ceil(float(size.height()) * get("RESAMPLE_SCALE_Y"))));

    if (smallSize == size) return blur.run(context, type, radius, colorized.get(), output);

    // Use a lower resolution, which makes the effect stronger
    ensureTexture(context.rhi, small, smallSize);
    ensureTexture(context.rhi, blurred, smallSize);

    return resampler.run(context, Resampler::Bilinear, colorized.get(), small.get())
        && blur.run(context, type, radius, small.get(), blurred.get())
        && resampler.run(context, Resampler::Bilinear, blurred.get(), output);
}

}
