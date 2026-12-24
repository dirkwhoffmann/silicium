// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Pass.h"

namespace shaderlib {

/* Filters that shaders can use as building blocks. The input and the output of
 * a filter must be different textures of the same size. All filters treat the
 * pixels outside the picture like the closest pixel at the border.
 */

class Blur {

  public:

    enum Type { Box = 0, Tent = 1, Gauss = 2 };

  private:

    Pass pass { QStringLiteral(":/shaderlib/blur.frag.qsb") };
    Resource<QRhiTexture> temp;

  public:

    void beginFrame() { pass.beginFrame(); }

    /* The size is the total width and height of the filter in pixels. The Gauss
     * filter has the same strength in both directions, which depends on the width.
     * The other filters round the size to an odd number.
     */
    bool run(const Context &context, Type type, QSizeF size, QRhiTexture *input, QRhiTexture *output);
};

class Dilation {

    Pass pass { QStringLiteral(":/shaderlib/dilate.frag.qsb") };
    Resource<QRhiTexture> temp;

  public:

    void beginFrame() { pass.beginFrame(); }

    bool run(const Context &context, QSize size, QRhiTexture *input, QRhiTexture *output);
};

/* Computes the mipmaps of a texture with a Gauss filter. The first levels are
 * sufficient for blurring a picture. The others remain undefined, so shaders
 * must not access levels above maxLevel.
 */
class Pyramid {

  public:

    static constexpr int maxLevel = 3;

  private:

    Pass pass { QStringLiteral(":/shaderlib/pyramid.frag.qsb") };
    Resource<QRhiTexture> levels[maxLevel];

  public:

    void beginFrame() { pass.beginFrame(); }

    // The texture must have been created with mipmaps
    bool run(const Context &context, QRhiTexture *texture);
};

}
