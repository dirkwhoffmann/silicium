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

SiC64InspectorWindow {

    id: root

    titleText: qsTr("CIA Inspector")
    currentController: controller.ciaController

    readonly property var cia: controller.ciaController
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3

    // Shared width for every SiBox
    readonly property real columnWidth: Math.max(260,
        (scrollView.availableWidth - Style.largeSpacing * 2) / 3)

    component SuLabeledBinaryView: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 66
        bits: 8
        base: 2
        padded: true
    }

    component SuLabeledByteView: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 32
        bits: 8
        base: root.numBase
        padded: root.numPadded
    }

    component SuLabeledWordView: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 48
        bits: 16
        base: root.numBase
        padded: root.numPadded
    }

    // A labeled row of the four TOD fields (hours, minutes, seconds,
    // tenths), each shown as a SuLabeledByteView.
    component SiLabeledTOD: SuLabeled {

        id: todControl

        property int hours: 0
        property int minutes: 0
        property int seconds: 0
        property int tenths: 0

        size: Size.small
        hasFlexControl: false

        control: [

            RowLayout {

                spacing: Style.smallSpacing

                SuLabeledByteView { value: todControl.hours }
                SuText { text: ":"; Layout.leftMargin: 1 }
                SuLabeledByteView { value: todControl.minutes }
                SuText { text: ":"; Layout.leftMargin: 1 }
                SuLabeledByteView { value: todControl.seconds }
                SuText { text: ":"; Layout.leftMargin: 1 }
                SuLabeledByteView { value: todControl.tenths }
            }
        ]
    }

    //
    // Timer
    //

    component Timer: ColumnLayout {

        id: timer

        property string label: ""
        property int countValue: 0
        property int latchValue: 0
        property bool running: false
        property bool toggle: false
        property bool pbout: false
        property bool oneShot: false

        spacing: Style.tinySpacing

        RowLayout {

            spacing: Style.largeSpacing

            ColumnLayout {

                SuLabeledWordView {

                    label: qsTr("Timer %1:").arg(timer.label)
                    labelWidth: 50
                    value: countValue
                }

                SuLabeledWordView {

                    label: qsTr("Latch %1:").arg(timer.label)
                    labelWidth: 50
                    value: latchValue
                }

                VSpacer { }
            }

            ColumnLayout {

                spacing: Style.tinySpacing

                SuLabeledBitView { checked: running; suffix: qsTr("Running") }
                SuLabeledBitView { checked: toggle; suffix: qsTr("Toggle") }
                SuLabeledBitView { checked: pbout; suffix: qsTr("PB out") }
                SuLabeledBitView { checked: oneShot; suffix: qsTr("One shot") }
            }
        }
    }

    //
    // Data Port
    //

    component Port: SiBox {

        id: portBox

        property int regValue: 0
        property int dirValue: 0
        property int portValue: 0
        property var labels: []

        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Style.tinySpacing

        RowLayout {

            spacing: Style.largeSpacing

            ColumnLayout {

                SuLabeledByteView {

                    size: Size.small
                    labelWidth: 60
                    label: qsTr("Register:")
                    value: portBox.regValue
                }

                SuLabeledBinaryView {

                    size: Size.small
                    indent: 60
                    value: portBox.regValue
                }

                SuLabeledByteView {

                    size: Size.small
                    labelWidth: 60
                    label: qsTr("Direction:")
                    value: portBox.dirValue
                }

                SuLabeledBinaryView {

                    size: Size.small
                    indent: 60
                    value: portBox.dirValue
                }

                VSpacer { }
            }

            ColumnLayout {

                spacing: Style.tinySpacing

                Repeater {

                    model: 8
                    delegate: SuLabeledBitView {

                        required property int index
                        readonly property int bitNr: 7 - index
                        checked: (portBox.portValue & (1 << bitNr)) !== 0
                        suffix: portBox.labels[bitNr]
                    }
                }
            }
        }
    }

    //
    // Main
    //

    ColumnLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        //
        // Top row
        //

        RowLayout {

            Layout.fillWidth: true
            spacing: Style.mediumSpacing

            SuLabel {

                Layout.fillWidth: true
                Layout.preferredWidth: 200
                horizontalAlignment: Text.AlignLeft
                text: qsTr("Idle for %1 cycles.").arg(cia.idleCycles)
            }

            SuSegmentedControl {

                model: [qsTr("CIA 1"), qsTr("CIA 2")]
                currentIndex: cia.selectedCia
                onActivated: (index) => cia.selectedCia = index
            }

            RowLayout {

                Layout.fillWidth: true
                Layout.preferredWidth: 200
                spacing: 0

                HSpacer { }

                SuLabel {

                    Layout.alignment: Qt.AlignVCenter
                    text: qsTr("Overall active time:")
                }

                SuLabeledProgressBar {

                    label: qsTr("%1 %").arg(100 - cia.idlePercentage)
                    labelWidth: 48
                    controlWidth: 80
                    from: 0
                    to: 100
                    value: 100 - cia.idlePercentage
                }
            }
        }

        //
        // Main
        //

        ScrollView {

            id: scrollView

            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true
            contentWidth: content.implicitWidth

            // A single 3-column grid holds all six boxes, wrapping into two
            // rows of three automatically. GridLayout has no per-column
            // stretch factor, so pin every cell's width to root.columnWidth
            // instead, so all three columns stay equal and track window
            // resizes together (see SiC64SIDPanel / SiC64VICPanel).
            GridLayout {

                id: content

                columns: 3
                columnSpacing: Style.largeSpacing
                rowSpacing: Style.largeSpacing

                //
                // Timers and Ports
                //

                    SiBox {

                        id: timersBox
                        title: qsTr("Timers")
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: root.columnWidth
                        spacing: Style.mediumSpacing

                        Timer {

                            label: qsTr("A")
                            Layout.alignment: Qt.AlignHCenter
                            countValue: cia.timerACount
                            latchValue: cia.timerALatch
                            running: cia.timerARunning
                            toggle: cia.timerAToggle
                            pbout: cia.timerAPbout
                            oneShot: cia.timerAOneShot
                        }

                        Timer {

                            label: qsTr("B")
                            Layout.alignment: Qt.AlignHCenter
                            countValue: cia.timerBCount
                            latchValue: cia.timerBLatch
                            running: cia.timerBRunning
                            toggle: cia.timerBToggle
                            pbout: cia.timerBPbout
                            oneShot: cia.timerBOneShot
                        }
                    }

                    Port {

                        id: portABox
                        title: qsTr("Data port A")
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: root.columnWidth
                        regValue: cia.portAReg
                        dirValue: cia.portADir
                        portValue: cia.portAPort
                        labels: cia.portALabels
                    }

                    Port {

                        id: portBBox
                        title: qsTr("Data port B")
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: root.columnWidth
                        regValue: cia.portBReg
                        dirValue: cia.portBDir
                        portValue: cia.portBPort
                        labels: cia.portBLabels
                    }

                //
                // Interrupts, TOD clock, Serial shift register
                //

                    SiBox {

                        id: interruptsBox
                        title: qsTr("Interrupts")
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: root.columnWidth
                        spacing: Style.tinySpacing

                        ColumnLayout {

                            Layout.alignment: Qt.AlignHCenter

                            SuLabeledByteView {

                                size: Size.small
                                labelWidth: 100
                                label: qsTr("Mask Register:")
                                value: cia.imr

                                SuLabeledBinaryView {

                                    size: Size.small
                                    value: cia.imr
                                }

                                HSpacer {}
                            }

                            SuLabeledByteView {

                                size: Size.small
                                labelWidth: 100
                                label: qsTr("Control Register:")
                                value: cia.icr

                                SuLabeledBinaryView {

                                    size: Size.small
                                    value: cia.icr
                                }
                            }

                            SuLabeledCheckBox {

                                indent: 100
                                size: Size.small
                                checked: cia.intLineLow
                                suffix: cia.intLineLabel
                            }
                        }
                    }

                    SiBox {

                        id: todBox
                        title: qsTr("Time of Day Clock")
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: root.columnWidth
                        spacing: Style.tinySpacing

                        ColumnLayout {

                            Layout.alignment: Qt.AlignHCenter

                            SiLabeledTOD {

                                label: qsTr("TOD:")
                                labelWidth: 48
                                hours: cia.todHour
                                minutes: cia.todMin
                                seconds: cia.todSec
                                tenths: cia.todTenth
                            }

                            SiLabeledTOD {

                                label: qsTr("Alarm:")
                                labelWidth: 48
                                hours: cia.todAlarmHour
                                minutes: cia.todAlarmMin
                                seconds: cia.todAlarmSec
                                tenths: cia.todAlarmTenth
                            }

                            SuLabeledCheckBox {

                                size: Size.small
                                indent: 48
                                checked: cia.todIntEnable
                                suffix: qsTr("IRQ Enabled")
                            }
                        }
                    }

                    SiBox {

                        id: sdrBox
                        title: qsTr("Serial Shift Register")
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: root.columnWidth
                        spacing: Style.tinySpacing

                        ColumnLayout {

                            Layout.alignment: Qt.AlignHCenter

                            SuLabeledByteView {

                                size: Size.small
                                labelWidth: 90
                                label: qsTr("Shift Register:")
                                value: cia.ssr

                                SuLabeledBinaryView {

                                    size: Size.small
                                    value: cia.ssr
                                }
                            }

                            SuLabeledByteView {

                                size: Size.small
                                labelWidth: 90
                                label: qsTr("Data Register:")
                                value: cia.sdr
                            }
                        }
                    }
            }
        }
    }
}
