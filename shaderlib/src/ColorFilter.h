// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Filters.h"
#include "Resampler.h"
#include "Shader.h"

namespace shaderlib {

/* Shows the picture in the colors of a monochrome monitor and blurs it
 *
 * Differences to RetroVisor: Disabling the filter also disables the palette, the
 * resampler setting has an effect, and the border doesn't get darker (see Sankara).
 */
class ColorFilter : public Shader {

    Pass pass { QStringLiteral(":/shaderlib/colorfilter.frag.qsb") };

    Blur blur;
    Resampler resampler;

    Resource<QRhiTexture> scaled;       // The picture in the size of the output
    Resource<QRhiTexture> colorized;    // Picture with changed colors
    Resource<QRhiTexture> small;        // Picture in the resolution of the blur filter
    Resource<QRhiTexture> blurred;      // The blurred picture

  public:

    static SettingGroups settings();

    void beginFrame() override;
    bool run(const Context &context, const Settings &settings,
             QRhiTexture *input, QRhiTexture *output) override;
};

}
