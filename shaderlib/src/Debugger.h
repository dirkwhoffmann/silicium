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

/* Shows the effect in a corner of the picture and the original in the rest of
 * it. Alternatively, the corner shows the difference between both.
 */
class Debugger {

    Pass pass { QStringLiteral(":/shaderlib/debugger.frag.qsb") };

  public:

    // Describes the settings (DEBUG.*)
    static const SettingGroup &settings();

    void beginFrame() { pass.beginFrame(); }

    bool run(const Context &context, const Settings &settings,
             QRhiTexture *original, QRhiTexture *effect, QRhiTexture *output);
};

}
