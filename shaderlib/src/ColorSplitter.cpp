// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "ColorSplitter.h"
#include "SettingHelpers.h"

namespace shaderlib {

SettingGroups
ColorSplitter::settings()
{
    // The replacements are only used if all channels are shown
    auto recombines = [](const Settings &settings) { return settings.getInt("COLORSPLITTER.FILTER") == 3; };

    return {

        {
            .title = "Color Space",
            .enableKey = "",
            .settings = {

                menu("COLORSPLITTER.COLOR_SPACE", "Color Space", 0,
                     { { "RGB", 0 }, { "HSV", 1 }, { "YUV", 2 }, { "YIQ", 3 } }),
                menu("COLORSPLITTER.FILTER", "Channel Filter", 3,
                     { { "Extract 1", 0 }, { "Extract 2", 1 }, { "Extract 3", 2 }, { "Recombine", 3 } })
            }
        },
        {
            .title = "Replace Channel 1",
            .enableKey = "COLORSPLITTER.X_ENABLE",
            .settings = {

                toggle("COLORSPLITTER.X_ENABLE", "Enable", 0),
                slider("COLORSPLITTER.X_VALUE", "Red, Hue, or Luma", 0, 1, 0.01f, 0.5f, recombines)
            }
        },
        {
            .title = "Replace Channel 2",
            .enableKey = "COLORSPLITTER.Y_ENABLE",
            .settings = {

                toggle("COLORSPLITTER.Y_ENABLE", "Enable", 0),
                slider("COLORSPLITTER.Y_VALUE", "Green, Saturation, or Chroma (U / I)", 0, 1, 0.01f, 0.5f, recombines)
            }
        },
        {
            .title = "Replace Channel 3",
            .enableKey = "COLORSPLITTER.Z_ENABLE",
            .settings = {

                toggle("COLORSPLITTER.Z_ENABLE", "Enable", 0),
                slider("COLORSPLITTER.Z_VALUE", "Blue, Value, or Chroma (V / Q)", 0, 1, 0.01f, 0.5f, recombines)
            }
        }
    };
}

void
ColorSplitter::beginFrame()
{
    pass.beginFrame();
}

bool
ColorSplitter::run(const Context &context, const Settings &settings, QRhiTexture *input, QRhiTexture *output)
{
    auto get = [&](const char *key) { return settings.get(std::string("COLORSPLITTER.") + key); };
    auto getInt = [&](const char *key) { return settings.getInt(std::string("COLORSPLITTER.") + key); };

    const struct {

        float values[4];
        qint32 enable[4];
        qint32 colorSpace;
        qint32 channel;

    } uniforms {

        { get("X_VALUE"), get("Y_VALUE"), get("Z_VALUE"), 0 },
        { getInt("X_ENABLE"), getInt("Y_ENABLE"), getInt("Z_ENABLE"), 0 },
        getInt("COLOR_SPACE"),
        getInt("FILTER")
    };

    return pass.run(context, { { input, Filter::Linear } }, { output }, uniforms);
}

}
