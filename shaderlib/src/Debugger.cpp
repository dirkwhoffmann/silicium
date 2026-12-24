// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Debugger.h"

namespace shaderlib {

const SettingGroup &
Debugger::settings()
{
    auto enabled = [](const Settings &settings) { return settings.getInt("DEBUG.AREA") != 0; };

    static const SettingGroup group {

        .title = "Texture Debugger",
        .enableKey = "",
        .settings = {

            {   .key = "DEBUG.AREA", .title = "Debug Area", .fallback = 0,
                .items = { { "Disabled", 0 }, { "Upper Left", 1 }, { "Upper Right", 2 },
                           { "Lower Left", 3 }, { "Lower Right", 4 } } },

            {   .key = "DEBUG.MODE", .title = "Mode", .fallback = 0,
                .items = { { "Replace", 0 }, { "Diff", 1 }, { "Diff (Red)", 2 }, { "Diff (Green)", 3 },
                           { "Diff (Blue)", 4 }, { "Diff (Luminance)", 5 } },
                .available = enabled },

            {   .key = "DEBUG.X", .title = "Split X",
                .min = 0.0f, .max = 1.0f, .step = 0.001f, .fallback = 0.5f,
                .available = enabled },

            {   .key = "DEBUG.Y", .title = "Split Y",
                .min = 0.0f, .max = 1.0f, .step = 0.001f, .fallback = 1.0f,
                .available = enabled }
        }
    };
    return group;
}

bool
Debugger::run(const Context &context, const Settings &settings,
              QRhiTexture *original, QRhiTexture *effect, QRhiTexture *output)
{
    const struct {

        qint32 area;
        qint32 mode;
        float split[2];

    } uniforms {

        settings.getInt("DEBUG.AREA"),
        settings.getInt("DEBUG.MODE"),
        { settings.get("DEBUG.X"), settings.get("DEBUG.Y") }
    };

    return pass.run(context,
                    { { original, Filter::Nearest }, { effect, Filter::Nearest } }, { output },
                    uniforms);
}

}
