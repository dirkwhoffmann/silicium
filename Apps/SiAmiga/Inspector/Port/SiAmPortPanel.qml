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

// Port of vAmiga's own GUI/Inspector/PortPanel.swift: the two control ports
// (joystick/mouse quadrature signals + the shared POTGO/POTGOR
// paddle-control bits) and the serial port (UART shift registers/buffers,
// modem control lines, and the outgoing/incoming byte logs). Its own
// top-level window (see SiAmInspectorWindow.qml).
SiAmInspectorWindow {

    id: root

    titleText: qsTr("Ports Inspector")
    currentController: controller.portController

    readonly property var po: controller.portController
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3

    // Which serial log the log box shows: 0 = Outgoing, 1 = Incoming.
    property int logPage: 0

    //
    // Subcomponents
    //

    component Si1: SuLabeledBitView {

        size: Size.tiny
    }

    component Si8: SuLabeledByteView {

        size: Size.small
        controlWidth: 36
        base: root.numBase
        padded: root.numPadded
    }

    component Si16: SuLabeledWordView {

        size: Size.small
        controlWidth: 44
        base: root.numBase
        padded: root.numPadded
    }


    // SuLabeledWordView (Apps/Shared/QML/Compounds) holds the structural
    // bits; this panel only adds the width override and the hex/decimal
    // toggle binding.
    component SiHex16: SuLabeledWordView {

        controlWidth: 64
        base: root.numBase
        padded: root.numPadded
    }

    // A single potgo/potgor bit -- a bare, unlabeled checkbox (the row's own
    // SuLabel carries the name), matching PortPanel.swift's compact
    // OUTxy/DATxy/DATxyR triplets.
    component Bit: SuLabeledCheckBox {

        readOnly: true
        implicitWidth: Size.controlHeight(Size.regular)
    }

    RowLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        //
        // Control Ports
        //

        SiBox {

            title: qsTr("Control Ports")
            // Layout.preferredWidth: 340
            Layout.fillHeight: true
            spacing: Style.mediumSpacing

            GridLayout {

                Layout.topMargin: Style.smallSpacing
                columns: 2
                columnSpacing: Style.largeSpacing
                rowSpacing: Style.largeSpacing

                //
                // JOY0DAT
                //

                ColumnLayout {

                    Si16 {
                        label: qsTr("JOY0DAT"); labelWidth: 64; value: (po.revision, po.joydat(0))
                    }
                    Si1 {
                        checked: (po.revision, po.m0v(0)); label: qsTr("M0V"); labelWidth: 34
                    }
                    Si1 {
                        checked: (po.revision, po.m1v(0)); label: qsTr("M1V"); labelWidth: 34
                    }
                    Si1 {
                        checked: (po.revision, po.m0h(0)); label: qsTr("M0H"); labelWidth: 34
                    }
                    Si1 {
                        checked: (po.revision, po.m1h(0)); label: qsTr("M1H"); labelWidth: 34
                    }
                }

                //
                // JOY1DAT
                //

                ColumnLayout {

                    Si16 {
                        label: qsTr("JOY1DAT"); labelWidth: 64; value: (po.revision, po.joydat(1))
                    }
                    Si1 {
                        checked: (po.revision, po.m0v(1)); label: qsTr("M0V"); labelWidth: 34
                    }
                    Si1 {
                        checked: (po.revision, po.m1v(1)); label: qsTr("M1V"); labelWidth: 34
                    }
                    Si1 {
                        checked: (po.revision, po.m0h(1)); label: qsTr("M0H"); labelWidth: 34
                    }
                    Si1 {
                        checked: (po.revision, po.m1h(1)); label: qsTr("M1H"); labelWidth: 34
                    }
                }

                //
                // POTGO
                //

                ColumnLayout {

                    Si16 {
                        label: qsTr("POTGO"); labelWidth: 55; value: po.potgo
                    }
                    Si1 {
                        label: qsTr("OUTRY"); labelWidth: 55; checked: po.outry
                        Si1 {
                            suffix: qsTr("DATRY"); checked: po.datry
                        }
                    }
                    Si1 {
                        label: qsTr("OUTRX"); labelWidth: 55; checked: po.outrx
                        Si1 {
                            suffix: qsTr("DATRX"); checked: po.datrx
                        }
                    }
                    Si1 {
                        label: qsTr("OUTLY"); labelWidth: 55; checked: po.outly
                        Si1 {
                            suffix: qsTr("DATLY"); checked: po.datly
                        }
                    }
                    Si1 {
                        label: qsTr("OUTLX"); labelWidth: 55; checked: po.outlx
                        Si1 {
                            suffix: qsTr("DATLX"); checked: po.datlx
                        }
                    }
                }

                //
                // POTGOR
                //

                ColumnLayout {

                    Si16 {
                        label: qsTr("POTGOR"); labelWidth: 55; value: po.potgor
                    }
                    Si1 {
                        label: qsTr("DATRY"); labelWidth: 55; checked: po.datryr
                    }
                    Si1 {
                        label: qsTr("DATRX"); labelWidth: 55; checked: po.datrxr
                    }
                    Si1 {
                        label: qsTr("DATLY"); labelWidth: 55; checked: po.datlyr
                    }
                    Si1 {
                        label: qsTr("DATLX"); labelWidth: 55; checked: po.datlxr
                    }
                }

                //
                // POT0DAT, POT1DAT
                //

                Si16 {
                    label: qsTr("POT0DAT"); labelWidth: 60; value: (po.revision, po.potdat(0))
                }
                Si16 {
                    label: qsTr("POT1DAT"); labelWidth: 60; value: (po.revision, po.potdat(1))
                }
            }

            VSpacer { }
        }

        //
        // Serial Port
        //

        SiBox {

            title: qsTr("Serial Port")
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Style.mediumSpacing

            ColumnLayout {

                Layout.fillWidth: true
                spacing: Style.smallSpacing

                RowLayout {

                    Si16 {
                        size: Size.small; label: qsTr("SERPER"); labelWidth: 128; value: po.serper
                    }
                    SuText {
                        text: ""; Layout.preferredWidth: 32
                    }
                    SuLabeledCheckBox {
                        size: Size.small; readOnly: true; checked: po.long_; suffix: qsTr("LONG, %1 Baud").arg(po.baudRate)
                    }
                    HSpacer {
                    }
                    Si1 {
                        size: Size.small; checked: po.txd; labelWidth: 48; label: qsTr("TXD")
                    }
                    Si1 {
                        size: Size.small; checked: po.dsr; labelWidth: 48; label: qsTr("DSR")
                    }
                }

                RowLayout {

                    Si16 {
                        size: Size.small; label: qsTr("Receive shift register"); labelWidth: 128; value: po.receiveShiftReg
                    }
                    SuText {
                        text: "→"; Layout.preferredWidth: 32
                    }
                    Si16 {
                        size: Size.small; suffix: qsTr("Receive buffer"); value: po.receiveBuffer
                    }
                    HSpacer {
                    }
                    Si1 {
                        size: Size.small; checked: po.rxd; labelWidth: 48; label: qsTr("RXD")
                    }
                    Si1 {
                        size: Size.small; checked: po.cd; labelWidth: 48; label: qsTr("CD")
                    }
                }

                RowLayout {

                    Si16 {
                        size: Size.small; label: qsTr("Transmit shift register"); labelWidth: 128; value: po.transmitShiftReg
                    }
                    SuText {
                        text: "→"; Layout.preferredWidth: 32
                    }
                    Si16 {
                        size: Size.small; suffix: qsTr("Transmit buffer"); value: po.transmitBuffer
                    }
                    HSpacer {
                    }
                    Si1 {
                        size: Size.small; checked: po.cts; labelWidth: 48; label: qsTr("CTS")
                    }
                    Si1 {
                        size: Size.small; checked: po.dtr; labelWidth: 48; label: qsTr("DTR")
                    }
                }
            }

            SuSegmentedControl {

                Layout.topMargin: Style.smallSpacing
                Layout.alignment: Qt.AlignHCenter // Left
                model: [qsTr("Outgoing"), qsTr("Incoming")]
                segmentWidth: 110
                currentIndex: root.logPage
                onActivated: (index) => root.logPage = index
            }

            Rectangle {

                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Palette.inset
                border.width: 1
                border.color: Palette.insetBorder
                radius: Style.radius
                clip: true

                ScrollView {

                    anchors.fill: parent
                    anchors.topMargin: Style.tinySpacing
                    anchors.leftMargin: Style.tinySpacing
                    anchors.rightMargin: Style.tinySpacing
                    anchors.bottomMargin: Style.tinySpacing

                    clip: true

                    TextArea {

                        readOnly: true
                        wrapMode: TextArea.Wrap
                        text: root.logPage === 0 ? po.serialOut : po.serialIn
                        font.family: Fonts.terminal
                        color: Palette.primary
                        selectByMouse: true
                        background: null

                        onTextChanged: cursorPosition = length
                    }
                }
            }
        }
    }
}
