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

SettingsPage {

    id: root

    readonly property AtariController controller: AtariController
    readonly property var config: controller.configController

    readonly property int labelWidth: 100
    readonly property int comboWidth: 200
    readonly property int sectionWidth: 320

    toolbar: ConfigToolbar {

        heading: "Hardware Settings"

        menuContent: [

            MenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreHardwareDefaults()
            }
        ]

        HSpacer { }
    }

    ConfigGrid {

        //
        // TV standard
        //

        ConfigSection {

            header: "TV STANDARD"
            size: root.sectionWidth

            SuLabeledComboBox {

                l: "TIA:"
                lwidth: root.labelWidth
                controlWidth: root.comboWidth
                enabled: !config.TIA_AUTO_DETECT
                model: ["NTSC", "PAL", "SECAM", "NTSC colors, 50 Hz", "PAL colors, 60 Hz", "SECAM colors, 60 Hz"]

                currentIndex: config.TIA_REVISION
                onCurrentIndexChanged: config.TIA_REVISION = currentIndex
            }

            SuLabeledCheckBox {

                lwidth: root.labelWidth
                r: "Choose automatically"

                checked: config.TIA_AUTO_DETECT
                onClicked: config.TIA_AUTO_DETECT = checked
            }
        }

        //
        // Power up
        //

        ConfigSection {

            header: "POWER UP"
            size: root.sectionWidth

            SuLabeledComboBox {

                l: "RAM pattern:"
                lwidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Zeroes", "Ones", "Random"]

                currentIndex: config.MEM_INIT_PATTERN
                onCurrentIndexChanged: config.MEM_INIT_PATTERN = currentIndex
            }
        }
    }
}
