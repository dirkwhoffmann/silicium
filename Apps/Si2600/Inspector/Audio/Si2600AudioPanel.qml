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

    titleText: qsTr("Audio Inspector")
    currentController: controller.audioController

    readonly property var audio: controller.audioController
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3
    readonly property int labelWidth: 90

    // Fetched once per refresh (the getters assemble new lists)
    readonly property var registers: audio.registers
    readonly property var units: audio.units

    // A register with its padlock and its eye
    component Reg: RowLayout {

        id: reg

        required property int nr
        property alias bits: number.bits

        spacing: Style.smallSpacing

        SuLabeledNumberView {

            id: number
            size: Size.small
            font.weight: 500
            labelWidth: root.labelWidth
            controlWidth: 32
            base: root.numBase
            padded: root.numPadded
            label: root.registers[reg.nr].name + ":"
            value: root.registers[reg.nr].value
        }
        Si2600TIAGuards { tia: root.audio; registers: root.registers; nr: reg.nr }
    }

    // A shift register. New bits enter on the left.
    component ShiftReg: RowLayout {

        id: shiftReg

        property int bits: 0
        property int value: 0
        property alias label: labelText.text

        spacing: Style.smallSpacing

        SuLabel {

            id: labelText
            size: Size.small
            Layout.preferredWidth: root.labelWidth
            horizontalAlignment: Text.AlignRight
        }
        Repeater {

            model: shiftReg.bits

            delegate: RowLayout {

                id: cell

                required property int index

                spacing: Style.smallSpacing

                SuSymbol { visible: cell.index > 0; size: Size.small; symbol: "arrow_right_alt" }
                SuLabeledBitView { checked: shiftReg.value >> cell.index & 1 }
            }
        }
    }

    component Unit: SiBox {

        id: unit

        // Number of the unit and its registers
        property int nr: 0
        required property int audv
        required property int audf
        required property int audc

        title: qsTr("Audio Unit %1").arg(nr)
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 310
        spacing: Style.smallSpacing

        Reg { nr: unit.audv; bits: 4 }
        Reg { nr: unit.audf; bits: 5 }
        Reg { nr: unit.audc; bits: 4 }
        ShiftReg { label: qsTr("5-bit shift reg:"); bits: 5; value: root.units[unit.nr].poly5 }
        ShiftReg { label: qsTr("4-bit shift reg:"); bits: 4; value: root.units[unit.nr].poly4 }

        Rectangle {

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 60
            Layout.topMargin: Style.smallSpacing
            color: "black"
            border.color: Palette.surface
            border.width: 1
            radius: Style.radius
            clip: true

            Si2600Waveform {

                anchors.fill: parent
                anchors.margins: 1

                // Channels 0 and 1 are the outputs, 2 and 3 are the audio units
                channel: source.currentIndex === 0 ? 2 + unit.nr : unit.nr
            }
        }
    }

    RowLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        Unit { nr: 0; audv: 0x19; audf: 0x17; audc: 0x15 }
        Unit { nr: 1; audv: 0x1A; audf: 0x18; audc: 0x16 }

        SiBox {

            title: qsTr("Audio Buffer")
            Layout.fillHeight: true
            Layout.preferredWidth: 190
            spacing: Style.smallSpacing

            SuLabel { size: Size.small; text: qsTr("Fill level: %1 %").arg(audio.fillLevel) }
            SuProgressBar {

                Layout.fillWidth: true
                size: Size.small
                from: 0
                to: 100
                value: audio.fillLevel
            }
            SuLabel { size: Size.small; text: qsTr("%1 underflows").arg(audio.underflows) }
            SuLabel { size: Size.small; text: qsTr("%1 overflows").arg(audio.overflows) }

            // Selects what the waveforms show
            SuLabeledComboBox {

                id: source
                Layout.topMargin: Style.mediumSpacing
                size: Size.small
                label: qsTr("Show:")
                model: [qsTr("Audio units"), qsTr("Audio out")]
                currentIndex: 0
            }
            VSpacer { }
        }
    }
}
