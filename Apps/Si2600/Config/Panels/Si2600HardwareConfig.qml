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

    readonly property Si2600Controller controller: Si2600Controller
    readonly property var config: controller.configController

    readonly property int labelWidth: 100
    readonly property int comboWidth: 200
    readonly property int sectionWidth: 320

    toolbar: ConfigToolbar {

        heading: "Hardware Settings"

        menuContent: [

            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreHardwareDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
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

                    label: "Revision:"
                    labelWidth: root.labelWidth
                    controlWidth: root.comboWidth
                    enabled: !config.TIA_AUTO_DETECT
                    model: ["NTSC", "PAL", "SECAM", "NTSC colors, 50 Hz", "PAL colors, 60 Hz", "SECAM colors, 60 Hz"]

                    currentIndex: config.TIA_REVISION
                    onCurrentIndexChanged: config.TIA_REVISION = currentIndex
                }

                SuLabeledCheckBox {

                    labelWidth: root.labelWidth
                    suffix: "Auto-detect"

                    checked: config.TIA_AUTO_DETECT
                    onClicked: config.TIA_AUTO_DETECT = checked
                }
            }

            ConfigSection {

                header: "PIA"
                size: root.sectionWidth

                // There is only one PIA model
                SuLabeledComboBox {

                    label: "Revision:"
                    labelWidth: root.labelWidth
                    controlWidth: root.comboWidth
                    // enabled: true
                    model: ["MOS 6532"]

                    currentIndex: 0
                }
            }

            ConfigSection {

                header: "RAM"
                size: root.sectionWidth

                SuLabeledComboBox {

                    label: "Power up:"
                    labelWidth: root.labelWidth
                    controlWidth: root.comboWidth
                    model: ["Zeroes", "Ones", "Random"]

                    currentIndex: config.MEM_INIT_PATTERN
                    onCurrentIndexChanged: config.MEM_INIT_PATTERN = currentIndex
                }
            }

        }

        //
        // Palette (right column)
        //

        ConfigSection {

            header: "COLOR PALETTE"
            size: root.sectionWidth

            // Stretch to the height of the page's row, without a trailing spacer
            spacerHeight: 0
            Layout.fillHeight: true

            // 16 rows (hues) of 8 columns (luminances). The rows share the
            // available height.
            GridLayout {

                id: swatches

                readonly property int cell: 32

                Layout.fillHeight: true
                Layout.fillWidth: true
                columns: 8
                columnSpacing: 0
                rowSpacing: 0
                uniformCellHeights: true

                Repeater {

                    model: config.colorPalette

                    Rectangle {

                        required property color modelData

                        // Layout.preferredWidth: swatches.cell
                        Layout.fillWidth: true
                        Layout.preferredHeight: swatches.cell / 2
                        Layout.fillHeight: true
                        color: modelData
                    }
                }
            }
        }
    }
}
