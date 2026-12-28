// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "config.h"
#include "EmulatorApp.h"
#include "SiAmController.h"
#include "SiAmRenderer.h"
#include "SiAmActivityController.h"
#include "Config/SiAmConfigController.h"
#include "SiAmInfoController.h"
#include "Inspector/LogicAnalyzer/SiAmLogicView.h"
#include "Inspector/Denise/SiAmSpriteView.h"
#include "Inspector/XRay/SiAmXRayView.h"

static void
registerTypes()
{
    qmlRegisterType<SiAmRenderer>("Silicium.Controllers", 1, 0, "SiAmRenderer");
    qmlRegisterType<SiAmActivityController>("Silicium.Controllers", 1, 0, "SiAmActivityController");
    qmlRegisterType<SiAmConfigController>("Silicium.Controllers", 1, 0, "SiAmConfigController");
    qmlRegisterUncreatableType<SiAmRemoteController>("Silicium.Controllers", 1, 0, "SiAmRemoteController", "Provided by SiAmController");
    qmlRegisterType<SiAmInfoController>("Silicium.Controllers", 1, 0, "SiAmInfoController");
    qmlRegisterType<SiAmLogicView>("Silicium.Components", 1, 0, "SiAmLogicView");
    qmlRegisterType<SiAmSpriteView>("Silicium.Components", 1, 0, "SiAmSpriteView");
    qmlRegisterType<SiAmXRayView>("Silicium.Components", 1, 0, "SiAmXRayView");
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "SiAmController", &SiAmController::instance());
}

int
main(int argc, char *argv[])
{
    const EmulatorApp app {

        .name          = "SiAmiga",
        .tagline       = "Amiga Virtual Machine",
        .icon          = Assets::Icon::AppVa,
        .module        = "siamigaUI",
        .window        = "SiAmiga/SiAmWindow.qml",
        .registerTypes = registerTypes,
        .controller    = []() -> MachineController & { return SiAmController::instance(); }
    };

    return app.run(argc, argv);
}
