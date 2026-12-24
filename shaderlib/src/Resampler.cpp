// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Resampler.h"

namespace shaderlib {

namespace {

struct BilinearUniforms {

    float rect[4];          // Cut-out (x, y, width, height)
};

struct LanczosUniforms {

    float origin;           // Start of the cut-out in texels
    float scale;            // Number of texels per output pixel
    float outSize;          // Number of output pixels
    qint32 vertical;        // Direction
};

}

void
Resampler::beginFrame()
{
    bilinear.beginFrame();
    lanczos.beginFrame();
}

bool
Resampler::run(const Context &context, Type type, QRhiTexture *input, QRhiTexture *output, QRectF rect)
{
    if (!context.rhi || !input || !output) return false;

    if (type == Bilinear) {

        const BilinearUniforms uniforms {
            { float(rect.x()), float(rect.y()), float(rect.width()), float(rect.height()) }
        };
        return bilinear.run(context, { { input, Filter::Linear } }, { output }, uniforms);
    }

    const auto in = input->pixelSize();
    const auto out = output->pixelSize();

    // The filter overshoots at edges. Keep these values until the second pass is done.
    const auto format = context.rhi->isTextureFormatSupported(QRhiTexture::RGBA16F, QRhiTexture::RenderTarget)
        ? QRhiTexture::RGBA16F : QRhiTexture::RGBA8;
    ensureTexture(context.rhi, temp, QSize(out.width(), in.height()), format);

    const LanczosUniforms horizontal {
        float(rect.x() * in.width()), float(rect.width() * in.width() / out.width()), float(out.width()), 0
    };
    const LanczosUniforms vertical {
        float(rect.y() * in.height()), float(rect.height() * in.height() / out.height()), float(out.height()), 1
    };
    return lanczos.run(context, { { input, Filter::Nearest } }, { temp.get() }, horizontal)
        && lanczos.run(context, { { temp.get(), Filter::Nearest } }, { output }, vertical);
}

}
