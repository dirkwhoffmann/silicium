// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Shader.h"

namespace shaderlib {

/* Splits the picture into the channels of a color space. Shows a single channel
 * or replaces channels by a fixed value.
 */
class ColorSplitter : public Shader {

    Pass pass { QStringLiteral(":/shaderlib/colorsplitter.frag.qsb") };

  public:

    static SettingGroups settings();

    void beginFrame() override;
    bool run(const Context &context, const Settings &settings,
             QRhiTexture *input, QRhiTexture *output) override;
};

}
