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
import Silicium.Assets
import Silicium.Controllers
import Silicium.Preferences
import Sulfur

SettingsPage {

    id: root

    readonly property SiC64Controller controller: SiC64Controller
    readonly property var config: controller.configController
    readonly property int smallIndent: Style.largeSpacing
    readonly property int labelWidth: 100
    readonly property int comboWidth: 220
    readonly property int sectionWidth: 320

    toolbar: ConfigToolbar {

        heading: "Performance Settings"
        menuContent: [
            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restorePerformanceDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {

            onClicked: controller.powerOnOrOff()
        }
    }

    ConfigGrid {

        id: grid

        //
        // Warp
        //

        ConfigSection {

            header: "WARP MODE"
            size: root.sectionWidth

            SuLabeledComboBox {

                label: "Activation:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth
                model: ["During Disk Activity", "Never", "Always"]

                currentIndex: config.C64_WARP_MODE
                onCurrentIndexChanged: config.C64_WARP_MODE = currentIndex;
            }

            SuLabeledNumberInput {

                label: "Boot for"
                suffix: "seconds in warp mode"
                labelWidth: root.labelWidth
                controlWidth: 64

                value: config.C64_WARP_BOOT
                onValueEdited: (value) => config.C64_WARP_BOOT = value
            }
        }

        //
        // Speed boosters
        //

        ConfigSection {

            header: "SPEED BOOSTERS"
            size: root.sectionWidth

            SuLabeledCheckBox {

                labelWidth: smallIndent
                suffix: "Put drive 8 to sleep when not in use"

                checked: config.DRIVE8_POWER_SAVE
                onClicked: config.DRIVE8_POWER_SAVE = checked
            }

            SuLabeledCheckBox {

                labelWidth: smallIndent
                suffix: "Put drive 9 to sleep when not in use"

                checked: config.DRIVE9_POWER_SAVE
                onClicked: config.DRIVE9_POWER_SAVE = checked
            }

            SuLabeledCheckBox {

                labelWidth: smallIndent
                suffix: "Reduce frame rate in warp mode"

                checked: config.VICII_POWER_SAVE
                onClicked: config.VICII_POWER_SAVE = checked
            }

            SuLabeledCheckBox {

                labelWidth: smallIndent
                suffix: "Skip audio synthesis in warp mode"

                checked: config.SID_POWER_SAVE
                onClicked: config.SID_POWER_SAVE = checked
            }
        }

        //
        // Sprites
        //

        ConfigSection {

            header: "SPRITES"
            size: root.sectionWidth

            SuLabeledCheckBox {

                suffix: "Detect sprite-sprite collisions"
                labelWidth: smallIndent

                checked: config.VICII_SS_COLLISIONS
                onClicked: config.VICII_SS_COLLISIONS = checked
            }

            SuLabeledCheckBox {
                suffix: "Detect sprite-background collisions"
                labelWidth: smallIndent

                checked: config.VICII_SB_COLLISIONS
                onClicked: config.VICII_SB_COLLISIONS = checked
            }
        }

        //
        // Threading
        //

        ConfigSection {

            header: "THREADING"
            size: root.sectionWidth

            SuLabeledCheckBox {

                label: "Sync mode:"
                suffix: "VSYNC"
                labelWidth: root.labelWidth

                checked: config.C64_VSYNC
                onClicked: config.C64_VSYNC = checked
            }

            SuLabeledSlider {

                label: "Speed:"
                suffix: `${value} %`
                labelWidth: root.labelWidth
                suffixWidth: 60
                from: 50
                to: 200
                stepSize: 5
                snapMode: Slider.SnapAlways

                value: config.C64_SPEED_BOOST
                onMoved: (value) => config.C64_SPEED_BOOST = value
            }

            SuLabeledSlider {

                label: value < 0 ? "Run behind:" : "Run ahead:"
                suffix: `${value} frames`
                labelWidth: root.labelWidth
                suffixWidth: 60
                from: -config.maxRunBehind
                to: config.maxRunAhead
                stepSize: 1
                snapMode: Slider.SnapAlways

                value: config.C64_RUN_AHEAD
                onMoved: (value) => config.C64_RUN_AHEAD = value
            }
        }
    }
}
