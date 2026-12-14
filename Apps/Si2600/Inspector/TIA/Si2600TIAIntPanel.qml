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
ScrollView {

    id: root

    required property var tia
    required property int numBase
    required property bool numPadded

    readonly property int lwidth: 60

    // Shared width for every SiBox
    readonly property real columnWidth: Math.max(260,
        (root.availableWidth - Style.largeSpacing * 2) / 3)

    clip: true
    contentWidth: content.implicitWidth

    component Binary: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 66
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

    // A number that may be negative
    component Motion: SuLabeledText {

        property int value: 0

        size: Size.small
        l: qsTr("Motion:")
        lwidth: root.lwidth
        text: value > 0 ? qsTr("%1 left").arg(value) : value < 0 ? qsTr("%1 right").arg(-value) : qsTr("None")
    }

    component Player: Box {

        id: player

        required property var modelData
        required property int index

        title: qsTr("Player %1").arg(index)

        RowLayout {

            Byte { l: qsTr("Graphics:"); lwidth: root.lwidth; value: player.modelData.graphics }
            Binary { value: player.modelData.graphics }
        }
        Motion { value: player.modelData.motion }
        SuLabeledText { size: Size.small; l: qsTr("Copies:"); lwidth: root.lwidth; text: player.modelData.copies }

        RowLayout {

            Layout.leftMargin: root.lwidth
            spacing: Style.mediumSpacing

            SuLabeledBitView { checked: player.modelData.reflect; r: qsTr("Reflected") }
            SuLabeledBitView { checked: player.modelData.delay; r: qsTr("Delayed") }
        }
        VSpacer { }
    }

    // Shows a missile or the ball
    component Dot: Box {

        id: dot

        property var v: ({})
        property bool flag: false
        property string flagName: ""

        SuLabeledText { size: Size.small; l: qsTr("Size:"); lwidth: root.lwidth; text: qsTr("%1 px").arg(dot.v.size) }
        Motion { value: dot.v.motion }

        RowLayout {

            Layout.leftMargin: root.lwidth
            spacing: Style.mediumSpacing

            SuLabeledBitView { checked: dot.v.enabled; r: qsTr("Enabled") }
            SuLabeledBitView { checked: dot.flag; r: dot.flagName }
        }
        VSpacer { }
    }

    GridLayout {

        id: content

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

            RowLayout { Byte { l: "PF0:"; lwidth: root.lwidth; value: tia.playfield.pf0 } Binary { value: tia.playfield.pf0 } }
            RowLayout { Byte { l: "PF1:"; lwidth: root.lwidth; value: tia.playfield.pf1 } Binary { value: tia.playfield.pf1 } }
            RowLayout { Byte { l: "PF2:"; lwidth: root.lwidth; value: tia.playfield.pf2 } Binary { value: tia.playfield.pf2 } }

            RowLayout {

                Layout.leftMargin: root.lwidth
                spacing: Style.mediumSpacing

                SuLabeledBitView { checked: tia.playfield.reflect; r: qsTr("Reflected") }
                SuLabeledBitView { checked: tia.playfield.score; r: qsTr("Score") }
                SuLabeledBitView { checked: tia.playfield.priority; r: qsTr("Priority") }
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

                    Byte { l: modelData.name + ":"; lwidth: 72; value: modelData.value }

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

            GridLayout {

                columns: 3
                rowSpacing: Style.tinySpacing
                columnSpacing: Style.mediumSpacing

                Repeater {

                    model: tia.collisions

                    delegate: SuLabeledBitView {

                        required property var modelData
                        checked: modelData.state
                        r: modelData.name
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
                        r: modelData.name
                    }
                }
                SuLabeledBitView { checked: tia.vsync; r: "VSYNC" }
                SuLabeledBitView { checked: tia.vblank; r: "VBLANK" }
            }
            VSpacer { }
        }
    }
}
