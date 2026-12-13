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

Si2600InspectorWindow {

    id: root

    titleText: qsTr("PIA Inspector")
    currentController: controller.piaController

    readonly property var pia: controller.piaController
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

    component Port: Box {

        id: port

        property int reg: 0
        property int dir: 0
        property int ext: 0
        property int value: 0
        property var labels: []

        readonly property int lwidth: 60

        RowLayout {

            spacing: Style.largeSpacing

            ColumnLayout {

                Layout.alignment: Qt.AlignTop

                Byte { l: qsTr("Register:"); lwidth: port.lwidth; value: port.reg }
                Binary { indent: port.lwidth; value: port.reg }
                Byte { l: qsTr("Direction:"); lwidth: port.lwidth; value: port.dir }
                Binary { indent: port.lwidth; value: port.dir }
                Byte { l: qsTr("Devices:"); lwidth: port.lwidth; value: port.ext }
                Binary { indent: port.lwidth; value: port.ext }
            }

            ColumnLayout {

                Layout.alignment: Qt.AlignTop
                spacing: Style.tinySpacing

                Repeater {

                    model: 8

                    delegate: SuLabeledBitView {

                        required property int index
                        readonly property int bitNr: 7 - index

                        checked: (port.value & (1 << bitNr)) !== 0
                        r: port.labels[bitNr]
                    }
                }
            }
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

            Port {

                title: qsTr("Port A (Controllers)")
                reg: pia.portAReg
                dir: pia.portADir
                ext: pia.portAExt
                value: pia.portAPort
                labels: pia.portALabels
            }

            Port {

                title: qsTr("Port B (Console)")
                reg: pia.portBReg
                dir: pia.portBDir
                ext: pia.portBExt
                value: pia.portBPort
                labels: pia.portBLabels
            }

            ColumnLayout {

                spacing: Style.largeSpacing

                Box {

                    title: qsTr("Timer")

                    Byte { l: qsTr("Value:"); lwidth: 60; value: pia.intim }
                    Byte { l: qsTr("Prescaler:"); lwidth: 60; bits: 12; controlWidth: 48; value: pia.counter }
                    Byte { l: qsTr("Interval:"); lwidth: 60; bits: 12; controlWidth: 48; value: pia.interval }
                    VSpacer { }
                }

                Box {

                    title: qsTr("Interrupts")

                    RowLayout {

                        spacing: Style.largeSpacing

                        SuLabeledBitView { checked: pia.timerIrqEnabled; r: qsTr("Timer enabled") }
                        SuLabeledBitView { checked: pia.timerIrqPending; r: qsTr("Timer pending") }
                    }

                    RowLayout {

                        spacing: Style.largeSpacing

                        SuLabeledBitView { checked: pia.edgeIrqEnabled; r: qsTr("Edge enabled") }
                        SuLabeledBitView { checked: pia.edgeIrqPending; r: qsTr("Edge pending") }
                    }

                    SuLabel {

                        size: Size.small
                        text: pia.posEdgeDetect ? qsTr("PA7 triggers on the rising edge.") : qsTr("PA7 triggers on the falling edge.")
                    }
                    VSpacer { }
                }
            }
        }
    }
}
