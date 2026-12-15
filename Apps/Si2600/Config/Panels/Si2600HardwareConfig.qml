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
        // Chips (left column)
        //

        ColumnLayout {

            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            spacing: Style.largeSpacing

            ConfigSection {

                header: "TIA"
                size: root.sectionWidth

                SuLabeledComboBox {

                    l: "Revision:"
                    lwidth: root.labelWidth
                    controlWidth: root.comboWidth
                    enabled: !config.TIA_AUTO_DETECT
                    model: ["NTSC", "PAL", "SECAM", "NTSC colors, 50 Hz", "PAL colors, 60 Hz", "SECAM colors, 60 Hz"]

                    currentIndex: config.TIA_REVISION
                    onCurrentIndexChanged: config.TIA_REVISION = currentIndex
                }

                SuLabeledCheckBox {

                    lwidth: root.labelWidth
                    r: "Auto-detect"

                    checked: config.TIA_AUTO_DETECT
                    onClicked: config.TIA_AUTO_DETECT = checked
                }
            }

            ConfigSection {

                header: "PIA"
                size: root.sectionWidth

                // There is only one PIA model
                SuLabeledComboBox {

                    l: "Revision:"
                    lwidth: root.labelWidth
                    controlWidth: root.comboWidth
                    enabled: false
                    model: ["MOS 6532"]
                }
            }

            ConfigSection {

                header: "RAM"
                size: root.sectionWidth

                SuLabeledComboBox {

                    l: "Power up:"
                    lwidth: root.labelWidth
                    controlWidth: root.comboWidth
                    model: ["Zeroes", "Ones", "Random"]

                    currentIndex: config.MEM_INIT_PATTERN
                    onCurrentIndexChanged: config.MEM_INIT_PATTERN = currentIndex
                }
            }

            ConfigSection {

                header: "YOUR ATARI"
                size: root.sectionWidth

                GridLayout {

                    columns: 2
                    columnSpacing: Style.largeSpacing

                    SuText { text: "- " + config.fps + " frames per second" }
                    SuText { text: "- " + config.scanlines + " scanlines per frame" }
                    SuText { text: "- " + (config.cpuFrequency / 1000000).toFixed(2) + " MHz CPU" }
                    SuText { text: "- " + config.uniqueColors + " unique colors" }
                }
            }

        }

        //
        // Palette (right column)
        //

        ConfigSection {

            header: "COLOR PALETTE"
            size: root.sectionWidth

            // 16 rows (hues) of 8 columns (luminances)
            Grid {

                id: swatches

                readonly property int cell: 32

                columns: 8
                spacing: 0

                Repeater {

                    model: config.colorPalette

                    Rectangle {

                        required property color modelData

                        width: swatches.cell
                        height: swatches.cell / 2
                        color: modelData
                    }
                }
            }
        }
    }
}
