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
#include "Settings.h"

namespace shaderlib {

/* Base class of all shaders. An instance belongs to a single picture and is only
 * used by the render thread. It owns the textures and passes the effect needs.
 */
class Shader {

  public:

    virtual ~Shader() = default;

    // Called once per frame, before run() is called
    virtual void beginFrame() = 0;

    // Draws the effect. Both textures have been created by the caller.
    virtual bool run(const Context &context, const Settings &settings,
                     QRhiTexture *input, QRhiTexture *output) = 0;
};

}
