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
#include "Si2600Controller.h"
#include "Si2600Renderer.h"
#include "Si2600ConfigController.h"
#include "Si2600InfoController.h"
#include "Inspector/Si2600InspectorController.h"
#include "Inspector/LogicAnalyzer/Si2600LogicView.h"
#include "Inspector/Audio/Si2600Waveform.h"
#include "Inspector/XRay/Si2600XRayView.h"
#include "Si2600ActivityController.h"

static void
registerTypes()
{
    qmlRegisterType<Si2600ConfigController>("Silicium.Controllers", 1, 0, "Si2600ConfigController");
    qmlRegisterType<Si2600InspectorController>("Silicium.Controllers", 1, 0, "Si2600InspectorController");
    qmlRegisterType<Si2600InfoController>("Silicium.Controllers", 1, 0, "Si2600InfoController");
    qmlRegisterType<Si2600ActivityController>("Silicium.Controllers", 1, 0, "Si2600ActivityController");
    qmlRegisterType<Si2600Renderer>("Silicium.Components", 1, 0, "Si2600Renderer");
    qmlRegisterType<Si2600LogicView>("Silicium.Components", 1, 0, "Si2600LogicView");
    qmlRegisterType<Si2600Waveform>("Silicium.Components", 1, 0, "Si2600Waveform");
    qmlRegisterType<Si2600XRayView>("Silicium.Components", 1, 0, "Si2600XRayView");
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "Si2600Controller", &Si2600Controller::instance());
}

int
main(int argc, char *argv[])
{
    const EmulatorApp app {

        .name          = "Si2600",
        .tagline       = "Atari 2600 Virtual Machine",
        .icon          = Assets::Icon::AppTiara,
        .module        = "si2600UI",
        .window        = "Si2600/Si2600Window.qml",
        .registerTypes = registerTypes,
        .controller    = []() -> MachineController & { return Si2600Controller::instance(); }
    };

    return app.run(argc, argv);
}
