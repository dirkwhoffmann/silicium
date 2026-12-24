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

/* Emulates a cathode ray tube with a single pass (based on crt-easymode)
 *
 * Scanlines and mask dots are measured in points, so they have the same size on
 * all displays. In RetroVisor, the slider for the minimum brightness of the
 * scanlines changed the maximum beam width.
 */
class CrtEasy : public Shader {

    Pass pass { QStringLiteral(":/shaderlib/crteasy.frag.qsb") };

  public:

    static SettingGroups settings();

    void beginFrame() override;
    bool run(const Context &context, const Settings &settings,
             QRhiTexture *input, QRhiTexture *output) override;
};

}
