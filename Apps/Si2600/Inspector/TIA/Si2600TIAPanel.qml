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

Si2600InspectorWindow {

    id: root

    titleText: qsTr("TIA Inspector")
    currentController: controller.tiaController

    readonly property var tia: controller.tiaController
    readonly property int lwidth: 60
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3

    // Shared width for every SiBox
    readonly property real columnWidth: Math.max(260,
        (scrollView.availableWidth - Style.largeSpacing * 2) / 3)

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

        title: qsTr("Player %1").arg(index + 1)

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

    ScrollView {

        id: scrollView

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        clip: true
        contentWidth: content.implicitWidth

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

            Dot { title: qsTr("Missile 1"); v: tia.missiles[0]; flag: tia.missiles[0].locked; flagName: qsTr("Locked to player") }
            Dot { title: qsTr("Missile 2"); v: tia.missiles[1]; flag: tia.missiles[1].locked; flagName: qsTr("Locked to player") }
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

            //
            // Row 4
            //

            Box {

                title: qsTr("Sound Channels")

                Repeater {

                    model: tia.channels

                    delegate: RowLayout {

                        required property var modelData
                        required property int index

                        Byte { l: qsTr("Channel %1:").arg(index + 1); lwidth: root.lwidth; bits: 4; value: modelData.control }
                        Byte { l: qsTr("F:"); bits: 5; value: modelData.frequency }
                        Byte { l: qsTr("V:"); bits: 4; value: modelData.volume }
                    }
                }
                VSpacer { }
            }

            Box {

                title: qsTr("Waveform")

                SuLabeledComboBox {

                    id: output
                    l: qsTr("Output:")
                    model: [qsTr("Left"), qsTr("Right")]
                    currentIndex: 0
                }

                Rectangle {

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 80
                    color: "black"
                    border.color: Palette.surface
                    border.width: 1
                    radius: Style.radius
                    clip: true

                    Si2600Waveform {

                        anchors.fill: parent
                        anchors.margins: 1
                        channel: output.currentIndex
                    }
                }
            }

            Box {

                title: qsTr("Audio Buffer")

                SuLabeledProgressBar {

                    size: Size.small
                    l: qsTr("Fill level:")
                    lwidth: root.lwidth
                    rwidth: 32
                    from: 0
                    to: 100
                    r: qsTr("%1 %").arg(tia.audioFill)
                    value: tia.audioFill
                }

                SuLabel { size: Size.small; leftPadding: root.lwidth; text: qsTr("%1 underflows").arg(tia.underflows) }
                SuLabel { size: Size.small; leftPadding: root.lwidth; text: qsTr("%1 overflows").arg(tia.overflows) }
                VSpacer { }
            }

            //
            // Row 5
            //

            Box {

                title: qsTr("Registers")
                Layout.columnSpan: 3

                GridLayout {

                    rows: 9
                    flow: GridLayout.TopToBottom
                    rowSpacing: 0
                    columnSpacing: Style.largeSpacing

                    Repeater {

                        // Iterate over numbers to keep the buttons alive when
                        // the values are refreshed
                        model: tia.registerCount

                        delegate: RowLayout {

                            id: entry

                            required property int index
                            readonly property var v: tia.registers[index]

                            spacing: Style.smallSpacing

                            SuSymbol {

                                enabled: true
                                size: Size.small
                                symbol: entry.v.locked ? "lock" : "lock_open_right"
                                color: entry.v.locked ? Palette.accent : Palette.disabled
                                onClicked: tia.toggleLock(entry.index)

                                ToolTip.visible: hovered
                                ToolTip.delay: 500
                                ToolTip.text: qsTr("Protect %1 from being written").arg(entry.v.name)
                            }
                            SuSymbol {

                                enabled: true
                                size: Size.small
                                symbol: entry.v.watched ? "visibility" : "visibility_off"
                                color: entry.v.watched ? Palette.accent : Palette.disabled
                                onClicked: tia.toggleWatch(entry.index)

                                ToolTip.visible: hovered
                                ToolTip.delay: 500
                                ToolTip.text: qsTr("Pause when %1 is written").arg(entry.v.name)
                            }
                            Byte { l: entry.v.name + ":"; lwidth: 60; value: entry.v.value }
                        }
                    }
                }
            }
        }
    }
}
