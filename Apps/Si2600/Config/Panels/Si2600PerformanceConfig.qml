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

        heading: "Performance Settings"

        menuContent: [

            MenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restorePerformanceDefaults()
            }
        ]

        HSpacer { }
    }

    ConfigGrid {

        //
        // Warp
        //

        ConfigSection {

            header: "WARP MODE"
            size: root.sectionWidth

            SuLabeledComboBox {

                l: "Activation:"
                lwidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["Never", "Always"]

                currentIndex: config.ATARI_WARP_MODE
                onCurrentIndexChanged: config.ATARI_WARP_MODE = currentIndex
            }
        }

        //
        // Threading
        //

        ConfigSection {

            header: "THREADING"
            size: root.sectionWidth

            SuLabeledCheckBox {

                l: "Sync mode:"
                r: "VSYNC"
                lwidth: root.labelWidth

                checked: config.ATARI_VSYNC
                onClicked: config.ATARI_VSYNC = checked
            }

            SuLabeledSlider {

                l: "Speed:"
                r: `${value} %`
                lwidth: root.labelWidth
                rwidth: 60
                from: 50
                to: 200
                stepSize: 5
                snapMode: Slider.SnapAlways

                value: config.ATARI_SPEED_BOOST
                onMoved: (value) => config.ATARI_SPEED_BOOST = value
            }

            SuLabeledSlider {

                l: value < 0 ? "Run behind:" : "Run ahead:"
                r: `${value} frames`
                lwidth: root.labelWidth
                rwidth: 60
                from: -config.maxRunBehind
                to: config.maxRunAhead
                stepSize: 1
                snapMode: Slider.SnapAlways

                value: config.ATARI_RUN_AHEAD
                onMoved: (value) => config.ATARI_RUN_AHEAD = value
            }
        }
    }
}
