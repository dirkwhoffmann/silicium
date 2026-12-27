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

    titleText: qsTr("CPU Inspector")
    currentController: controller.cpuController

    readonly property var cpu: controller.cpuController
    // Register / flag / interrupt state comes from the shared info
    // controller; the CPU controller only owns the disassembly, trace and
    // breakpoint/watchpoint lists.
    readonly property var info: controller.info
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3

    // Which page the main stack shows: 0 = Program (dasm + trace side by
    // side), 1 = Debug (breakpoints + watchpoints side by side).
    property int page: 0

    component SuLabeledByteView: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 32
        bits: 8
        base: root.numBase
        padded: root.numPadded
    }

    component FlagCheck: ColumnLayout {

        property bool on: false
        property string label: ""

        spacing: 1

        SuCheckBox {

            Layout.alignment: Qt.AlignHCenter
            checked: on
            readOnly: true
        }

        SuText {

            Layout.alignment: Qt.AlignHCenter
            text: label
            font.pixelSize: Style.tiny
            color: Palette.primary
        }
    }

    ColumnLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        ScrollView {

            id: scrollView

            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true
            contentWidth: content.implicitWidth

            RowLayout {

                id: content

                // Fill the full viewport height -- unlike the width (which is
                // left to its natural/minimum size so a too-narrow window
                // gets a horizontal scrollbar instead), there's no reason for
                // these panels to ever be shorter than the window.
                height: scrollView.availableHeight
                spacing: Style.largeSpacing

                // The sidebar (Registers/Ports) is narrow and fixed; the
                // stack gets whatever's left, split between its two
                // side-by-side boxes. Freed up by the Program/Debug pages no
                // longer needing to coexist -- previously the disassembly,
                // trace and guard columns all had to share the same row.
                readonly property real sidebarWidth: 260
                readonly property real boxMinWidth: 260
                readonly property real boxWidth: Math.max(boxMinWidth,
                                                           (scrollView.availableWidth - sidebarWidth - spacing * 2) / 2)

                //
                // Program / Debug stack
                //

                Item {

                    Layout.preferredWidth: content.boxWidth * 2 + Style.largeSpacing
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    SiBox {

                        id: stackBox
                        anchors.fill: parent
                        anchors.topMargin: segControl.height / 2
                        spacing: Style.mediumSpacing

                        VSpacer { size: Style.tinySpacing }

                        StackLayout {

                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            currentIndex: root.page

                            RowLayout {

                                spacing: Style.largeSpacing

                                SiC64CPUDasmView {

                                    id: dasmView
                                    cpu: root.cpu
                                    numBase: root.numBase
                                    Layout.preferredWidth: content.boxWidth
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                }

                                SiC64CPUTraceView {

                                    id: traceView
                                    cpu: root.cpu
                                    Layout.preferredWidth: content.boxWidth
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                }
                            }

                            RowLayout {

                                spacing: Style.largeSpacing

                                SiBox {

                                    title: qsTr("Breakpoints")
                                    Layout.preferredWidth: content.boxWidth
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true

                                    SuEditableList {

                                        title: qsTr("Address")
                                        placeholderText: qsTr("Enter Address...")
                                        toggleIcon: "circle-pause"
                                        textRole: "addr"
                                        model: cpu.breakpoints
                                        parse: (text) => Numbers.parse(text, root.numBase)
                                        onToggled: (row) => cpu.toggleBreakpointNr(row)
                                        onRemoved: (row) => cpu.removeBreakpointNr(row)
                                        onEdited: (row, addr) => cpu.moveBreakpointNr(row, addr)
                                        onAdded: (addr) => cpu.addBreakpoint(addr)
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                    }
                                }

                                SiBox {

                                    title: qsTr("Watchpoints")
                                    Layout.preferredWidth: content.boxWidth
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true

                                    SuEditableList {

                                        title: qsTr("Address")
                                        placeholderText: qsTr("Enter Address...")
                                        toggleIcon: "circle-pause"
                                        textRole: "addr"
                                        model: cpu.watchpoints
                                        parse: (text) => Numbers.parse(text, root.numBase)
                                        onToggled: (row) => cpu.toggleWatchpointNr(row)
                                        onRemoved: (row) => cpu.removeWatchpointNr(row)
                                        onEdited: (row, addr) => cpu.moveWatchpointNr(row, addr)
                                        onAdded: (addr) => cpu.addWatchpoint(addr)
                                        Layout.fillWidth: true
                                        Layout.fillHeight: true
                                    }
                                }
                            }
                        }
                    }

                    SuSegmentedControl {

                        id: segControl
                        anchors.horizontalCenter: stackBox.horizontalCenter
                        anchors.verticalCenter: stackBox.top

                        model: [qsTr("Program"), qsTr("Debug")]
                        segmentWidth: 100
                        currentIndex: root.page
                        onActivated: (index) => root.page = index
                    }
                }

                //
                // Registers, Ports
                //

                ColumnLayout {

                    Layout.preferredWidth: content.sidebarWidth
                    Layout.fillHeight: true
                    spacing: Style.largeSpacing

                    SiBox {

                        title: qsTr("Registers")
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: Style.tinySpacing

                        RowLayout {

                            Layout.fillWidth: true

                            SuLabeledByteView { label: qsTr("PC:"); labelWidth: grid.lw; bits: 16; controlWidth: 46; value: info.pc }

                            SuText {

                                Layout.columnSpan: 2
                                // visible: info.pcWarning
                                text: qsTr("PC not in Fetch phase!")
                                color: Palette.statusWarning
                                opacity: info.pcWarning ? 1.0 : 0.0
                                font.pixelSize: Style.small
                            }
                        }

                        GridLayout {

                            id: grid
                            Layout.fillWidth: true
                            // Layout.alignment: Qt.AlignHCenter
                            columns: 3
                            columnSpacing: Style.mediumSpacing
                            rowSpacing: Style.smallSpacing

                            readonly property int lw: 28

                            /*
                            SuLabeledByteView { label: qsTr("PC:"); labelWidth: grid.lw; bits: 16; controlWidth: 46; value: info.pc }

                            SuText {

                                Layout.columnSpan: 2
                                // visible: info.pcWarning
                                text: qsTr("PC not in Fetch phase!")
                                color: Palette.statusWarning
                                opacity: info.pcWarning ? 1.0 : 0.0
                                font.pixelSize: Style.small
                            }

                             */

                            SuLabeledByteView { label: qsTr("A:"); labelWidth: grid.lw; value: info.a }
                            SuLabeledByteView { label: qsTr("X:"); labelWidth: grid.lw; value: info.x }
                            SuLabeledByteView { label: qsTr("Y:"); labelWidth: grid.lw; value: info.y }

                            SuLabeledByteView { label: qsTr("SP:"); labelWidth: grid.lw; value: info.sp }
                            SuLabeledByteView { label: qsTr("PP:"); labelWidth: grid.lw; value: info.portReg }
                            SuLabeledByteView { label: "↔:"; labelWidth: grid.lw; value: info.portDir }

                            Item { }

                            RowLayout {

                                Layout.columnSpan: 3
                                Layout.leftMargin: grid.lw
                                // Layout.alignment: Qt.AlignRight
                                spacing: Style.mediumSpacing

                                FlagCheck { on: info.flagN; label: "N" }
                                FlagCheck { on: info.flagV; label: "V" }
                                FlagCheck { on: info.flagB; label: "B" }
                                FlagCheck { on: info.flagD; label: "D" }
                                FlagCheck { on: info.flagI; label: "I" }
                                FlagCheck { on: info.flagZ; label: "Z" }
                                FlagCheck { on: info.flagC; label: "C" }
                                HSpacer {}
                                FlagCheck { on: info.jammed; label: "JAM" }
                            }
                        }

                        VSpacer { }
                    }

                    SiBox {

                        title: qsTr("Ports")
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: Style.tinySpacing

                        // The IRQ/NMI source breakdown mirrors real C64
                        // wiring: CIA1's IRQ line feeds the CPU's IRQ input,
                        // CIA2's feeds NMI; VICII only raises IRQ, the
                        // keyboard's RESTORE key only raises NMI; the
                        // expansion port can drive either.
                        GridLayout {

                            columns: 4
                            Layout.alignment: Qt.AlignHCenter
                            columnSpacing: Style.mediumSpacing
                            rowSpacing: Style.smallSpacing

                            SuLabeledCheckBox { size: Size.small; readOnly: true; checked: info.irq; suffix: qsTr("IRQ") }
                            SuLabeledCheckBox { size: Size.tiny; indent: 2; readOnly: true; checked: info.irqCIA; suffix: qsTr("CIA 1") }
                            SuLabeledCheckBox { size: Size.tiny; indent: 2; readOnly: true; checked: info.irqVIC; suffix: qsTr("VICII") }
                            SuLabeledCheckBox { size: Size.tiny; indent: 2; readOnly: true; checked: info.irqEXP; suffix: qsTr("EPort") }

                            SuLabeledCheckBox { size: Size.small; readOnly: true; checked: info.nmi; suffix: qsTr("NMI") }
                            SuLabeledCheckBox { size: Size.tiny; indent: 2; readOnly: true; checked: info.nmiCIA; suffix: qsTr("CIA 2") }
                            SuLabeledCheckBox { size: Size.tiny; indent: 2; readOnly: true; checked: info.nmiKBD; suffix: qsTr("Keyboard") }
                            SuLabeledCheckBox { size: Size.tiny; indent: 2; readOnly: true; checked: info.nmiEXP; suffix: qsTr("EPort") }

                            SuLabeledCheckBox { size: Size.small; readOnly: true; checked: info.rdy; suffix: qsTr("RDY") }
                        }

                        VSpacer { }
                    }

                    // Item { Layout.fillHeight: true }
                }
            }
        }
    }

    Connections {

        target: cpu

        function onCpuChanged() {

            if (!controller.isRunning) return

            if (cpu.pcRow >= 0) {
                dasmView.listView.positionViewAtIndex(cpu.pcRow, ListView.Contain)
            }
            traceView.listView.positionViewAtEnd()
        }
    }
}
