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
import Silicium.Components
import Silicium.Controllers
import Sulfur

// "Internals" page of the TIA inspector. It shows the decoded state of the
// graphics objects, the collisions, and the inputs.
SiScrollBox {

    id: root

    required property var tia
    required property int numBase
    required property bool numPadded

    readonly property int labelWidth: 56

    // Shared width for every SiBox
    readonly property real columnWidth: Math.max(260,
        (root.width - Style.largeSpacing * 2) / 3)

    color: "transparent"
    borderColor: "transparent"
    padding: 0

    component Binary: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 60
        bits: 8
        base: 2
        padded: true
    }

    component Byte: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 32
        bits: 8
        base: root.numBase
        padded: root.numPadded
    }

    component Box: SiBox {

        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: root.columnWidth
        spacing: Style.smallSpacing
    }

    // The values of an object on the left, its flags in a column on the right
    component Values: ColumnLayout {

        Layout.alignment: Qt.AlignTop
        spacing: Style.smallSpacing
    }

    component Flags: ColumnLayout {

        Layout.alignment: Qt.AlignTop
        spacing: Style.tinySpacing
    }

    // A number that may be negative
    component Motion: SuLabeledTextView {

        property int value: 0

        size: Size.small
        label: qsTr("Motion:")
        labelWidth: root.labelWidth
        text: value > 0 ? qsTr("%1 left").arg(value) : value < 0 ? qsTr("%1 right").arg(-value) : qsTr("None")
    }

    component Player: Box {

        id: player

        required property var modelData
        required property int index

        title: qsTr("Player %1").arg(index)

        RowLayout {

            Values {

                RowLayout {

                    Byte { label: qsTr("Graphics:"); labelWidth: root.labelWidth; value: player.modelData.graphics }
                    Binary { value: player.modelData.graphics }
                }
                Motion { value: player.modelData.motion }
                SuLabeledTextView { size: Size.small; label: qsTr("Copies:"); labelWidth: root.labelWidth; text: player.modelData.copies }
            }

            HSpacer { }

            Flags {

                SuLabeledBitView { checked: player.modelData.reflect; suffix: qsTr("Reflected") }
                SuLabeledBitView { checked: player.modelData.delay; suffix: qsTr("Delayed") }
            }
        }
        VSpacer { }
    }

    // Shows a missile or the ball
    component Dot: Box {

        id: dot

        property var v: ({})
        property bool flag: false
        property string flagName: ""

        RowLayout {

            Values {

                SuLabeledTextView { size: Size.small; label: qsTr("Size:"); labelWidth: root.labelWidth; text: qsTr("%1 px").arg(dot.v.size) }
                Motion { value: dot.v.motion }
            }

            HSpacer { }

            Flags {

                SuLabeledBitView { checked: dot.v.enabled; suffix: qsTr("Enabled") }
                SuLabeledBitView { checked: dot.flag; suffix: dot.flagName }
            }
        }
        VSpacer { }
    }

    GridLayout {

        id: content

        Layout.fillWidth: true
        Layout.fillHeight: true
        columns: 3
        columnSpacing: Style.largeSpacing
        rowSpacing: Style.largeSpacing

        //
        // Row 1
        //

        Repeater {

            model: tia.players
            delegate: Player { }
        }

        Box {

            title: qsTr("Playfield")

            RowLayout {

                Values {

                    RowLayout { Byte { label: "PF0:"; labelWidth: root.labelWidth; value: tia.playfield.pf0 } Binary { value: tia.playfield.pf0 } }
                    RowLayout { Byte { label: "PF1:"; labelWidth: root.labelWidth; value: tia.playfield.pf1 } Binary { value: tia.playfield.pf1 } }
                    RowLayout { Byte { label: "PF2:"; labelWidth: root.labelWidth; value: tia.playfield.pf2 } Binary { value: tia.playfield.pf2 } }
                }

                HSpacer { }

                Flags {

                    SuLabeledBitView { checked: tia.playfield.reflect; suffix: qsTr("Reflected") }
                    SuLabeledBitView { checked: tia.playfield.score; suffix: qsTr("Score") }
                    SuLabeledBitView { checked: tia.playfield.priority; suffix: qsTr("Priority") }
                }
            }
            VSpacer { }
        }

        //
        // Row 2
        //

        Dot { title: qsTr("Missile 0"); v: tia.missiles[0]; flag: tia.missiles[0].locked; flagName: qsTr("Locked to player") }
        Dot { title: qsTr("Missile 1"); v: tia.missiles[1]; flag: tia.missiles[1].locked; flagName: qsTr("Locked to player") }
        Dot { title: qsTr("Ball"); v: tia.ball; flag: tia.ball.delay; flagName: qsTr("Delayed") }

        //
        // Row 3
        //

        Box {

            title: qsTr("Colors")

            Repeater {

                model: tia.colors

                delegate: RowLayout {

                    required property var modelData

                    Byte { label: modelData.name + ":"; labelWidth: 72; value: modelData.value }

                    Rectangle {

                        Layout.preferredWidth: 66
                        Layout.preferredHeight: 18
                        radius: Style.radius
                        color: modelData.color
                        border.color: Palette.surfaceBorder
                        border.width: 1
                    }
                }
            }
            VSpacer { }
        }

        Box {

            title: qsTr("Collisions")

            // The same matrix as on the Performance panel of the configurator
            GridLayout {

                id: matrix

                readonly property var rowNames: ["P0", "P1", "M0", "M1", "BL"]
                readonly property var columnNames: ["P1", "M0", "M1", "BL", "PF"]

                // The state of all pairs, stored under both orders of the names
                readonly property var states: {
                    const result = {}
                    for (const c of root.tia.collisions) {
                        const [first, second] = c.name.split(" - ")
                        result[first + second] = result[second + first] = c.state
                    }
                    return result
                }

                Layout.alignment: Qt.AlignHCenter
                columns: 6
                columnSpacing: Style.largeSpacing
                rowSpacing: Style.tinySpacing

                // Header
                Item { Layout.row: 0; Layout.column: 0 }

                Repeater {

                    model: matrix.columnNames

                    SuLabel {

                        required property string modelData
                        required property int index

                        Layout.row: 0
                        Layout.column: index + 1
                        Layout.alignment: Qt.AlignHCenter
                        size: Size.small
                        text: modelData
                    }
                }

                // Row names
                Repeater {

                    model: matrix.rowNames

                    SuLabel {

                        required property string modelData
                        required property int index

                        Layout.row: index + 1
                        Layout.column: 0
                        Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                        size: Size.small
                        text: modelData
                    }
                }

                // Flags. The pairs below the diagonal don't exist
                Repeater {

                    model: 25

                    SuLabeledBitView {

                        required property int index

                        readonly property int matrixRow: Math.floor(index / 5)
                        readonly property int matrixColumn: index % 5

                        Layout.row: matrixRow + 1
                        Layout.column: matrixColumn + 1
                        Layout.alignment: Qt.AlignCenter

                        visible: matrixColumn >= matrixRow
                        checked: matrix.states[matrix.rowNames[matrixRow] + matrix.columnNames[matrixColumn]] === true
                    }
                }
            }
            VSpacer { }
        }

        Box {

            title: qsTr("Inputs, Beam")

            GridLayout {

                columns: 2
                rowSpacing: Style.tinySpacing
                columnSpacing: Style.largeSpacing

                Repeater {

                    model: tia.inputs

                    delegate: SuLabeledBitView {

                        required property var modelData
                        checked: modelData.state
                        suffix: modelData.name
                    }
                }
                SuLabeledBitView { checked: tia.vsync; suffix: "VSYNC" }
                SuLabeledBitView { checked: tia.vblank; suffix: "VBLANK" }
            }
            VSpacer { }
        }
    }
}
