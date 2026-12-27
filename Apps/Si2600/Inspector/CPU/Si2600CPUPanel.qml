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

                // The sidebar (Registers/Lines) is narrow and fixed; the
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

                                Si2600CPUDasmView {

                                    id: dasmView
                                    cpu: root.cpu
                                    numBase: root.numBase
                                    Layout.preferredWidth: content.boxWidth
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                }

                                Si2600CPUTraceView {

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
                // Registers, Lines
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

                        GridLayout {

                            id: grid
                            Layout.fillWidth: true
                            columns: 3
                            columnSpacing: Style.mediumSpacing
                            rowSpacing: Style.smallSpacing

                            readonly property int lw: 28

                            SuLabeledByteView { label: qsTr("PC:"); labelWidth: grid.lw; bits: 16; controlWidth: 46; value: info.pc }
                            SuLabeledByteView { label: qsTr("SP:"); labelWidth: grid.lw; value: info.sp }
                            Item { }
                            SuLabeledByteView { label: qsTr("A:"); labelWidth: grid.lw; value: info.a }
                            SuLabeledByteView { label: qsTr("X:"); labelWidth: grid.lw; value: info.x }
                            SuLabeledByteView { label: qsTr("Y:"); labelWidth: grid.lw; value: info.y }

                            RowLayout {

                                Layout.columnSpan: 3
                                Layout.leftMargin: grid.lw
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

                        title: qsTr("Active Lines")
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: Style.tinySpacing

                        // The 6507 of the console has no pins for both interrupts
                        RowLayout {

                            Layout.alignment: Qt.AlignHCenter
                            spacing: Style.largeSpacing

                            SuLabeledBitView { checked: info.rdyLine; suffix: qsTr("RDY") }
                            SuLabeledBitView { checked: info.irqLine; suffix: qsTr("IRQ") }
                            SuLabeledBitView { checked: info.nmiLine; suffix: qsTr("NMI") }
                        }

                        VSpacer { }
                    }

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
