// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Filters.h"

#include <algorithm>
#include <cmath>

namespace shaderlib {

bool
Blur::run(const Context &context, Type type, QSizeF size, QRhiTexture *input, QRhiTexture *output)
{
    if (!context.rhi || !input || !output) return false;

    struct Uniforms {

        qint32 direction[2];
        qint32 type;
        qint32 radius;
        float sigma;
    };

    Uniforms horizontal { { 1, 0 }, type, int(size.width()) / 2, 1.0f };
    Uniforms vertical { { 0, 1 }, type, int(size.height()) / 2, 1.0f };

    if (type == Gauss) {

        // Weights beyond three standard deviations can be neglected
        const float sigma = std::max(float(size.width()) / 4.0f, 0.01f);
        horizontal.sigma = vertical.sigma = sigma;
        horizontal.radius = vertical.radius = int(std::ceil(3.0f * sigma));
    }

    ensureTexture(context.rhi, temp, input->pixelSize(), output->format());

    return pass.run(context, { { input, Filter::Nearest } }, { temp.get() }, horizontal)
        && pass.run(context, { { temp.get(), Filter::Nearest } }, { output }, vertical);
}

bool
Dilation::run(const Context &context, QSize size, QRhiTexture *input, QRhiTexture *output)
{
    if (!context.rhi || !input || !output) return false;

    struct Uniforms {

        qint32 direction[2];
        qint32 radius;
    };

    const Uniforms horizontal { { 1, 0 }, size.width() / 2 };
    const Uniforms vertical { { 0, 1 }, size.height() / 2 };

    ensureTexture(context.rhi, temp, input->pixelSize(), output->format());

    return pass.run(context, { { input, Filter::Nearest } }, { temp.get() }, horizontal)
        && pass.run(context, { { temp.get(), Filter::Nearest } }, { output }, vertical);
}

bool
Pyramid::run(const Context &context, QRhiTexture *texture)
{
    if (!context.rhi || !texture) return false;

    /* A texture can't be read and written in the same pass. Compute all levels in
     * separate textures and copy them.
     */
    auto *source = texture;
    const auto size = texture->pixelSize();
    const int count = std::min(maxLevel, context.rhi->mipLevelsForSize(size) - 1);

    for (int i = 0; i < count; i++) {

        const auto levelSize = context.rhi->sizeForMipLevel(i + 1, size);
        ensureTexture(context.rhi, levels[i], levelSize, texture->format());

        const qint32 uniforms[2] { levelSize.width(), levelSize.height() };
        auto *level = levels[i].get();
        if (!pass.run(context, { { source, Filter::Nearest } }, { level }, uniforms)) return false;
        source = level;
    }

    auto *updates = context.rhi->nextResourceUpdateBatch();
    for (int i = 0; i < count; i++) {

        QRhiTextureCopyDescription description;
        description.setDestinationLevel(i + 1);
        updates->copyTexture(texture, levels[i].get(), description);
    }
    context.cb->resourceUpdate(updates);

    return true;
}

}
