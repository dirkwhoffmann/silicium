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
#include <QRectF>

namespace shaderlib {

// Cuts out a part of a texture and scales it to the size of another one
class Resampler {

  public:

    enum Type { Bilinear = 0, Lanczos = 1 };

  private:

    Pass bilinear { QStringLiteral(":/shaderlib/bilinear.frag.qsb") };
    Pass lanczos { QStringLiteral(":/shaderlib/lanczos.frag.qsb") };

    // Result of the horizontal Lanczos pass
    Resource<QRhiTexture> temp;

  public:

    void beginFrame();

    // The cut-out is given in normalized coordinates
    bool run(const Context &context, Type type,
             QRhiTexture *input, QRhiTexture *output, QRectF rect = QRectF(0, 0, 1, 1));
};

}
