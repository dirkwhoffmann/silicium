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
#include "SiC64Controller.h"
#include "SiC64Renderer.h"
#include "SiC64ConfigController.h"
#include "SiC64InfoController.h"
#include "Inspector/SiC64InspectorController.h"
#include "Inspector/XRay/SiC64XRayView.h"
#include "Inspector/LogicAnalyzer/SiC64LogicView.h"
#include "Inspector/SID/SiC64Waveform.h"
#include "SiC64ActivityController.h"
#include "Keyboard/SiC64KeyboardController.h"

static void
registerTypes()
{
    qmlRegisterType<SiC64ConfigController>("Silicium.Controllers", 1, 0, "SiC64ConfigController");
    qmlRegisterType<SiC64InspectorController>("Silicium.Controllers", 1, 0, "SiC64InspectorController");
    qmlRegisterType<SiC64InfoController>("Silicium.Controllers", 1, 0, "SiC64InfoController");
    qmlRegisterType<SiC64ActivityController>("Silicium.Controllers", 1, 0, "SiC64ActivityController");
    qmlRegisterType<SiC64KeyboardController>("Silicium.Controllers", 1, 0, "SiC64KeyboardController");
    qmlRegisterType<SiC64Renderer>("Silicium.Components", 1, 0, "SiC64Renderer");
    qmlRegisterType<SiC64XRayView>("Silicium.Components", 1, 0, "SiC64XRayView");
    qmlRegisterType<SiC64LogicView>("Silicium.Components", 1, 0, "SiC64LogicView");
    qmlRegisterType<SiC64Waveform>("Silicium.Components", 1, 0, "SiC64Waveform");
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "SiC64Controller", &SiC64Controller::instance());
}

int
main(int argc, char *argv[])
{
    const EmulatorApp app {

        .name          = "SiC64",
        .tagline       = "C64 Virtual Machine",
        .icon          = Assets::Icon::AppVc,
        .module        = "sic64UI",
        .window        = "SiC64/SiC64Window.qml",
        .registerTypes = registerTypes,
        .controller    = []() -> MachineController & { return SiC64Controller::instance(); }
    };

    return app.run(argc, argv);
}
