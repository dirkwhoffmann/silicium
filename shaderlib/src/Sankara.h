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

/* The main shader of RetroVisor. It emulates composite video and a cathode ray
 * tube:
 *
 *   1. Split:      Converts the picture to YUV or YIQ.
 *   2. Composite:  Smears the chroma channels and adjusts the color.
 *   3. Bloom:      Blurs the bright parts.
 *   4. CRT:        Applies the scanlines, the bloom effect, and the dot mask. The
 *                  output is larger than the final picture (TEX_SCALE).
 *   5. Resample:   Scales the picture to its final size.
 *
 * Differences to RetroVisor:
 *
 *   - Blur filters repeat the pixels at the border. In RetroVisor, everything
 *     outside the picture is black, which darkens or tints the border. It hides
 *     this by replacing the outer pixels, which isn't necessary here.
 *   - RESAMPLE_FILTER has an effect.
 *   - The names of the slot mask and the shadow mask were swapped, and some
 *     entries of the debug menu showed another texture.
 */
class Sankara : public Shader {

    // Identifies the current contents of the dot mask texture
    struct DotMaskKey {

        int type = -1;
        int color = 0;
        int cellSize = 0;
        float saturation = 0;
        float brightness = 0;
        bool mipmaps = false;

        bool operator==(const DotMaskKey &) const = default;
    };

    Pass splitPass { QStringLiteral(":/shaderlib/sankara_split.frag.qsb") };
    Pass compositePass { QStringLiteral(":/shaderlib/sankara_composite.frag.qsb") };
    Pass dotMaskPass { QStringLiteral(":/shaderlib/sankara_dotmask.frag.qsb") };
    Pass crtPass { QStringLiteral(":/shaderlib/sankara_crt.frag.qsb") };
    Pass debugPass { QStringLiteral(":/shaderlib/sankara_debug.frag.qsb") };

    Blur blur;
    Dilation dilation;
    Pyramid pyramid;
    Resampler resampler;

    // Textures of the size of the input. Luma and chroma are stored in one texture.
    Resource<QRhiTexture> split;        // The converted picture
    Resource<QRhiTexture> dilated;      // Picture with dilated chroma channels
    Resource<QRhiTexture> blurred;      // Picture with blurred chroma channels
    Resource<QRhiTexture> ycc;          // Result of the composite effects, with mipmaps
    Resource<QRhiTexture> bright;       // The bright parts of the picture
    Resource<QRhiTexture> bloom;        // The blurred bright parts

    // Textures of the size of the output, multiplied by TEX_SCALE
    Resource<QRhiTexture> crt;          // Result of the CRT effects
    Resource<QRhiTexture> dotMask;      // The dot mask

    DotMaskKey dotMaskKey;

  public:

    static SettingGroups settings();

    void beginFrame() override;
    bool run(const Context &context, const Settings &settings,
             QRhiTexture *input, QRhiTexture *output) override;

  private:

    // Recreates the dot mask if necessary
    bool updateDotMask(const Context &context, const Settings &settings, QSize size);

    // Shows one of the intermediate textures
    bool debug(const Context &context, const Settings &settings, QRhiTexture *output);
};

}
