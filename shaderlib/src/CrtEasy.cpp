// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "CrtEasy.h"
#include "SettingHelpers.h"

namespace shaderlib {

SettingGroups
CrtEasy::settings()
{
    // At the highest position, the scanlines are never hidden (see crteasy.frag)
    auto cutoff = slider("CRTEASY.SCANLINE_CUTOFF", "Scanline Cutoff", 1, 1000, 1, 1000);
    cutoff.format = [](float value) { return value >= 1000 ? "Never" : Settings::toString(value); };

    return {

        {
            .title = "CRT Easy",
            .enableKey = "",
            .settings = {

                slider("CRTEASY.BRIGHT_BOOST", "Brightness Boost", 0, 2, 0.01f, 1.2f),
                slider("CRTEASY.SHARPNESS_H", "Horizontal Sharpness", 0, 1, 0.05f, 0.5f),
                slider("CRTEASY.SHARPNESS_V", "Vertical Sharpness", 0, 1, 0.05f, 1),
                slider("CRTEASY.DILATION", "Dilation", 0, 1, 0.05f, 1),
                slider("CRTEASY.GAMMA_INPUT", "Gamma Input", 0.1f, 5, 0.1f, 2),
                slider("CRTEASY.GAMMA_OUTPUT", "Gamma Output", 0.1f, 5, 0.1f, 1.8f),
                slider("CRTEASY.MASK_STRENGTH", "Dot Mask Strength", 0, 1, 0.01f, 0.3f),
                slider("CRTEASY.MASK_DOT_WIDTH", "Dot Mask Width", 1, 100, 1, 1),
                slider("CRTEASY.MASK_DOT_HEIGHT", "Dot Mask Height", 1, 100, 1, 1),
                slider("CRTEASY.MASK_STAGGER", "Dot Mask Stagger", 0, 100, 1, 0),
                slider("CRTEASY.MASK_SIZE", "Dot Mask Size", 1, 100, 1, 1),
                slider("CRTEASY.SCANLINE_STRENGTH", "Scanline Strength", 0, 1, 0.05f, 1),
                slider("CRTEASY.SCANLINE_BEAM_WIDTH_MIN", "Scanline Minimum Beam Width", 0.5f, 5, 0.5f, 1.5f),
                slider("CRTEASY.SCANLINE_BEAM_WIDTH_MAX", "Scanline Maximum Beam Width", 0.5f, 5, 0.5f, 1.5f),
                slider("CRTEASY.SCANLINE_BRIGHT_MIN", "Scanline Minimum Brightness", 0, 1, 0.05f, 0.35f),
                slider("CRTEASY.SCANLINE_BRIGHT_MAX", "Scanline Maximum Brightness", 0, 1, 0.05f, 0.65f),
                cutoff,
                toggle("CRTEASY.ENABLE_LANCZOS", "Lanczos Filter", 1)
            }
        }
    };
}

void
CrtEasy::beginFrame()
{
    pass.beginFrame();
}

bool
CrtEasy::run(const Context &context, const Settings &settings, QRhiTexture *input, QRhiTexture *output)
{
    if (!input || !output) return false;

    auto get = [&](const char *key) { return settings.get(std::string("CRTEASY.") + key); };

    const auto size = output->pixelSize();
    const struct {

        float outSize[2];
        float brightBoost;
        float dilation;
        float gammaInput;
        float gammaOutput;
        float maskSize;
        float maskStagger;
        float maskStrength;
        float maskDotWidth;
        float maskDotHeight;
        float beamWidthMin;
        float beamWidthMax;
        float brightMin;
        float brightMax;
        float cutoff;
        float scanlineStrength;
        float sharpnessH;
        float sharpnessV;
        qint32 lanczos;

    } uniforms {

        { float(size.width()) / context.pixelRatio, float(size.height()) / context.pixelRatio },
        get("BRIGHT_BOOST"),
        get("DILATION"),
        get("GAMMA_INPUT"),
        get("GAMMA_OUTPUT"),
        get("MASK_SIZE"),
        get("MASK_STAGGER"),
        get("MASK_STRENGTH"),
        get("MASK_DOT_WIDTH"),
        get("MASK_DOT_HEIGHT"),
        get("SCANLINE_BEAM_WIDTH_MIN"),
        get("SCANLINE_BEAM_WIDTH_MAX"),
        get("SCANLINE_BRIGHT_MIN"),
        get("SCANLINE_BRIGHT_MAX"),
        get("SCANLINE_CUTOFF"),
        get("SCANLINE_STRENGTH"),
        get("SHARPNESS_H"),
        get("SHARPNESS_V"),
        settings.getInt("CRTEASY.ENABLE_LANCZOS")
    };

    return pass.run(context, { { input, Filter::Nearest } }, { output }, uniforms);
}

}
