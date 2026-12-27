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

    titleText: qsTr("PIA Inspector")
    currentController: controller.piaController

    readonly property var pia: controller.piaController
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3

    // Shared width for every SiBox
    readonly property real columnWidth: Math.max(260,
        (scrollBox.width - Style.largeSpacing * 2) / 3)

    component Binary: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 80
        bits: 8
        base: 2
        padded: true
    }

    component Byte: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 40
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

    // A register, shown in the number format of choice and in binary
    component Register: RowLayout {

        id: register

        property string name: ""
        property int value: 0

        Layout.alignment: Qt.AlignHCenter
        spacing: Style.mediumSpacing

        Byte { label: register.name; labelWidth: 60; value: register.value }
        Binary { value: register.value }
    }

    // A data port: its registers, followed by a table with one row per bit
    component Port: Box {

        id: port

        property string name: ""
        property int reg: 0
        property int dir: 0
        property int ext: 0
        property int value: 0
        property var labels: []

        Register { name: "PR" + port.name; value: port.reg }
        Register { name: "DDR" + port.name; value: port.dir }
        Register { name: qsTr("External"); value: port.ext }

        GridLayout {

            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Style.mediumSpacing
            columns: 4
            columnSpacing: Style.largeSpacing
            rowSpacing: Style.tinySpacing

            SuLabel { Layout.row: 0; Layout.column: 0; size: Size.small; text: qsTr("Register") }
            SuLabel { Layout.row: 0; Layout.column: 1; size: Size.small; text: qsTr("Port") }
            SuLabel { Layout.row: 0; Layout.column: 3; size: Size.small; text: qsTr("External") }

            Repeater {

                model: 8

                delegate: SuLabeledBitView {

                    required property int index

                    Layout.row: index + 1
                    Layout.column: 0
                    Layout.alignment: Qt.AlignRight

                    label: "PR" + port.name + (7 - index)
                    checked: (port.reg & (1 << (7 - index))) !== 0
                }
            }

            Repeater {

                model: 8

                delegate: SuLabeledBitView {

                    required property int index

                    Layout.row: index + 1
                    Layout.column: 1
                    Layout.alignment: Qt.AlignHCenter

                    checked: (port.value & (1 << (7 - index))) !== 0
                }
            }

            Repeater {

                model: 8

                delegate: SuLabel {

                    required property int index

                    Layout.row: index + 1
                    Layout.column: 2

                    size: Size.small
                    text: "\u2194"
                }
            }

            Repeater {

                model: 8

                delegate: SuLabeledBitView {

                    required property int index

                    Layout.row: index + 1
                    Layout.column: 3

                    checked: (port.ext & (1 << (7 - index))) !== 0
                    suffix: port.labels[7 - index]
                }
            }
        }

        VSpacer { }
    }

    // One of the two interrupt registers with its two flags
    component IrqRegister: RowLayout {

        id: irq

        property string name: ""
        property int value: 0

        Layout.alignment: Qt.AlignHCenter
        spacing: Style.largeSpacing

        Byte { Layout.alignment: Qt.AlignTop; label: irq.name; labelWidth: 60; value: irq.value }

        ColumnLayout {

            spacing: Style.tinySpacing

            SuLabeledBitView { checked: (irq.value & 0x80) !== 0; suffix: qsTr("Timer IRQ") }
            SuLabeledBitView { checked: (irq.value & 0x40) !== 0; suffix: qsTr("PA7 IRQ") }
        }
    }

    SiScrollBox {

        id: scrollBox

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        color: "transparent"
        borderColor: "transparent"
        padding: 0

        GridLayout {

            id: content

            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 3
            columnSpacing: Style.largeSpacing
            rowSpacing: Style.largeSpacing

            Port {

                title: qsTr("Data port A")
                name: "A"
                reg: pia.portAReg
                dir: pia.portADir
                ext: pia.portAExt
                value: pia.portAPort
                labels: pia.portALabels
            }

            Port {

                title: qsTr("Data port B")
                name: "B"
                reg: pia.portBReg
                dir: pia.portBDir
                ext: pia.portBExt
                value: pia.portBPort
                labels: pia.portBLabels
            }

            ColumnLayout {

                Layout.fillHeight: true
                spacing: Style.largeSpacing

                Box {

                    title: qsTr("Timers")

                    RowLayout {

                        Layout.alignment: Qt.AlignHCenter
                        spacing: Style.largeSpacing

                        Byte {

                            Layout.alignment: Qt.AlignTop
                            label: qsTr("Clock counter")
                            labelWidth: 90
                            bits: 12
                            controlWidth: 48
                            value: pia.counter
                        }

                        ColumnLayout {

                            spacing: Style.tinySpacing

                            SuLabeledBitView { checked: pia.interval === 1; suffix: "TIM1T" }
                            SuLabeledBitView { checked: pia.interval === 8; suffix: "TIM8T" }
                            SuLabeledBitView { checked: pia.interval === 64; suffix: "TIM64T" }
                            SuLabeledBitView { checked: pia.interval === 1024; suffix: "T1024T" }
                        }
                    }

                    Byte {

                        Layout.alignment: Qt.AlignHCenter
                        label: "INTIM"
                        labelWidth: 90
                        value: pia.intim
                    }

                    VSpacer { }
                }

                Box {

                    title: qsTr("Interrupts")

                    IrqRegister { name: "INTENA"; value: pia.intena }
                    IrqRegister { name: "INSTAT"; value: pia.instat; Layout.topMargin: Style.largeSpacing }

                    VSpacer { }
                }
            }
        }
    }
}
