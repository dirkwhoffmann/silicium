// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Silicium.Controllers
import Sulfur

// The shaders that are applied to the emulator texture (see ShaderPanel)
SettingsPage {

    id: root

    readonly property Si2600Controller controller: Si2600Controller
    readonly property var config: controller.configController

    toolbar: ConfigToolbar {

        heading: "Shader Settings"

        menuContent: [

            SuMenuItem {
                text: "Load settings..."
                onTriggered: panel.load()
            },
            SuMenuItem {
                text: "Save settings..."
                onTriggered: panel.save()
            },
            SuMenuSeparator { },
            SuMenuItem {
                text: "Restore defaults of this shader"
                onTriggered: controller.shaderModel.resetShader()
            },
            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: controller.shaderModel.reset()
            }
        ]

        HSpacer { }

        ConfigLock {

            onClicked: controller.powerOnOrOff()
        }
    }

    ShaderPanel {

        id: panel
        model: controller.shaderModel
        onShowError: (title, text) => config.showError(title, text)
    }
}
