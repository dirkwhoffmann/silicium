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

        ColumnLayout {

            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            spacing: Style.largeSpacing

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

                    label: "Sync mode:"
                    suffix: "VSYNC"
                    labelWidth: root.labelWidth

                    checked: config.ATARI_VSYNC
                    onClicked: config.ATARI_VSYNC = checked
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

                    enabled: !config.ATARI_VSYNC
                    value: config.ATARI_SPEED_BOOST
                    onMoved: (value) => config.ATARI_SPEED_BOOST = value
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

                    value: config.ATARI_RUN_AHEAD
                    onMoved: (value) => config.ATARI_RUN_AHEAD = value
                }
            }
        }

        //
        // Collisions
        //

        ConfigSection {

            header: "COLLISION DETECTION"
            size: root.sectionWidth
            
            // The section's content column is only as wide as its widest child
            // unless a child fills the width. This item does, and the grid is
            // centered inside of it.
            Item {

                Layout.fillWidth: true
                implicitWidth: matrix.implicitWidth
                implicitHeight: matrix.implicitHeight

                GridLayout {

                    id: matrix

                    readonly property var columnNames: ["P1", "M0", "M1", "BL", "PF"]

                    /* The collision bit of each pair, row by row. A negative value
                     * marks a pair that doesn't exist.
                     */
                    readonly property var pairs: [
                        { name: "P0", bits: [15, 0, 3, 4, 5] },
                        { name: "P1", bits: [-1, 1, 2, 6, 7] },
                        { name: "M0", bits: [-1, -1, 14, 8, 9] },
                        { name: "M1", bits: [-1, -1, -1, 10, 11] },
                        { name: "BL", bits: [-1, -1, -1, -1, 13] }
                    ]

                    anchors.horizontalCenter: parent.horizontalCenter

                    columns: 6
                    columnSpacing: Style.largeSpacing
                    rowSpacing: Style.largeSpacing

                    // Header
                    Item { Layout.row: 0; Layout.column: 0 }

                    Repeater {

                        model: matrix.columnNames

                        SuText {

                            required property string modelData
                            required property int index

                            Layout.row: 0
                            Layout.column: index + 1
                            Layout.alignment: Qt.AlignHCenter
                            text: modelData
                        }
                    }

                    // Row names
                    Repeater {

                        model: matrix.pairs

                        SuText {

                            required property var modelData
                            required property int index

                            Layout.row: index + 1
                            Layout.column: 0
                            Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                            text: modelData.name
                        }
                    }

                    // Check boxes
                    Repeater {

                        model: 25

                        SuCheckBox {

                            required property int index

                            readonly property int matrixRow: Math.floor(index / 5)
                            readonly property int matrixColumn: index % 5
                            readonly property int bit: matrix.pairs[matrixRow].bits[matrixColumn]

                            Layout.row: matrixRow + 1
                            Layout.column: matrixColumn + 1
                            Layout.alignment: Qt.AlignCenter

                            visible: bit >= 0
                            checked: bit >= 0 && (config.TIA_COLLISIONS & (1 << bit)) !== 0
                            onClicked: config.setCollision(bit, checked)
                        }
                    }
                }
            }
        }
    }
}
