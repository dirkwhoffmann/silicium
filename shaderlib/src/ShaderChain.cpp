// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "ShaderChain.h"
#include "ShaderLibrary.h"

namespace shaderlib {

QRhiTexture *
ShaderChain::run(const Context &context, const Settings &settings,
                 QRhiTexture *picture, QRectF visible, QSize outputSize)
{
    if (!context.rhi || !context.cb || !picture) return nullptr;

    // Switch to another shader if necessary
    if (!shader || shaderId != settings.shader()) {

        auto *entry = ShaderLibrary::find(settings.shader());
        if (!entry) return nullptr;

        shader = entry->create();
        shaderId = entry->id;
    }

    resampler.beginFrame();
    debugger.beginFrame();
    shader->beginFrame();

    // Set up the textures
    ensureTexture(context.rhi, effect, outputSize);
    if (!effect) return nullptr;

    const auto size = effect->pixelSize();
    ensureTexture(context.rhi, original, QSize(size.width() / settings.getInt("RESAMPLE.X"),
                                               size.height() / settings.getInt("RESAMPLE.Y")));

    // Stage 1: Resampler
    const auto filter = Resampler::Type(settings.getInt("RESAMPLE.FILTER"));
    if (!resampler.run(context, filter, picture, original.get(), visible)) return nullptr;

    // Stage 2: Shader
    if (!shader->run(context, settings, original.get(), effect.get())) return nullptr;

    // Stage 3: Debugger
    if (settings.getInt("DEBUG.AREA") == 0) { debug.reset(); return effect.get(); }

    ensureTexture(context.rhi, debug, size);
    if (!debugger.run(context, settings, original.get(), effect.get(), debug.get())) return nullptr;
    return debug.get();
}

}
