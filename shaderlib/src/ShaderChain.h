// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Debugger.h"
#include "Resampler.h"
#include "Shader.h"

namespace shaderlib {

/* Runs a picture through all stages:
 *
 *   1. Resampler: Cuts out the visible part and scales it to the output size,
 *                 divided by RESAMPLE.X and RESAMPLE.Y.
 *   2. Shader:    Applies the selected effect.
 *   3. Debugger:  Mixes the result with the original. Skipped if disabled.
 *
 * All functions must be called on the render thread.
 */
class ShaderChain {

    Resampler resampler;
    Debugger debugger;

    // The selected shader
    std::string shaderId;
    std::unique_ptr<Shader> shader;

    Resource<QRhiTexture> original;     // Input of the shader
    Resource<QRhiTexture> effect;       // Output of the shader
    Resource<QRhiTexture> debug;        // Output of the debugger

  public:

    /* Records the drawing commands and returns the texture with the result, or
     * nullptr if something went wrong. The chain owns the texture. It is valid
     * until the next call. The visible part of the picture is given in normalized
     * coordinates.
     */
    QRhiTexture *run(const Context &context, const Settings &settings,
                     QRhiTexture *picture, QRectF visible, QSize outputSize);
};

}
