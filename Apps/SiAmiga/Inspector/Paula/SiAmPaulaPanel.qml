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
import Silicium.Assets
import Silicium.Controllers
import Sulfur

// Port of vAmiga's own GUI/Inspector/PaulaPanel.swift -- there is no C64
// counterpart to port from (Paula's interrupt controller, disk controller
// and audio DMA state machines have no C64 equivalent). Its own top-level
// window (see SiAmInspectorWindow.qml).
//
// The four "State machine N" diagrams use the same five bitmap assets the
// Swift reference does (Resources/Assets.xcassets/Audio/state0Template.pdf
// .. state5Template.pdf there, registered here as Assets.State0..State5 --
// see Assets.h/.cpp), each already drawing the 5-node graph with one node
// filled in. StateDiagram below just swaps between them by index, keyed
// off SiAmPaulaController::displayState() -- see that controller's class
// comment for the transition table deciding which one shows.
SiAmInspectorWindow {

    id: root

    titleText: qsTr("Paula Inspector")
    currentController: controller.paulaController

    readonly property var paula: controller.paulaController
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3

    // Shared width for every SiBox (see SiAmCIAPanel)
    readonly property real columnWidth: Math.max(260,
        (scrollView.availableWidth - Style.largeSpacing * 2) / 3)

    // SuLabeledByteView/SuLabeledWordView (Apps/Shared/QML/Compounds) hold
    // the structural bits; this panel only adds the width override and the
    // hex/decimal toggle binding. The word-view wrapper is named SiHex16
    // rather than SuLabeledWordView (unlike this panel's previous local
    // version) to avoid colliding with the shared component of that name.
    component SiHex8: SuLabeledByteView {

        // controlWidth: 44
        base: root.numBase
        padded: root.numPadded
    }

    component SiHex16: SuLabeledWordView {

        // controlWidth: 64
        base: root.numBase
        padded: root.numPadded
    }

    // SuLabeledBitView (a single read-only bit-style checkbox) now lives in
    // Apps/Shared/QML/Compounds -- used directly below.

    // Five-node DMA state-machine diagram -- one of five pre-rendered
    // template images (see the class comment), picked by currentState (0,
    // 1, 2, 3 or 5 -- anything else falls back to the idle/state0 image).
    // SuTemplateImage (not a plain Image) so the line art tints with
    // Palette.primary the same way the toolbar's MousePress/MousePush
    // icons already do, instead of showing whatever raw color the PNGs
    // happen to be.
    component StateDiagram: SuTemplateImage {

        property int currentState: 0

        implicitWidth: 0
        implicitHeight: 0
        Layout.fillWidth: true
        Layout.fillHeight: true

        source: Assets.iconUrl(
            currentState === 0 ? Assets.State0 :
            currentState === 1 ? Assets.State1 :
            currentState === 2 ? Assets.State2 :
            currentState === 3 ? Assets.State3 :
            currentState === 5 ? Assets.State5 :
            Assets.State0)
    }

    ScrollView {

        id: scrollView

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing

        clip: true
        contentWidth: content.width
        contentHeight: content.height

        // A single 3-column grid holds all three boxes (see SiAmCIAPanel).
        // GridLayout has no per-column stretch factor, so pin every cell's
        // width to root.columnWidth instead, so all three columns stay
        // equal and track window resizes together.
        //
        // A Flickable's content item always sizes to its own implicitWidth/
        // implicitHeight, so a GridLayout inside a ScrollView never grows
        // past what its children need, even when the window is bigger than
        // that. To have the grid (and every Layout.fillWidth/fillHeight cell
        // in it) actually stretch to fill a bigger window, and only fall
        // back to scrolling once the window gets smaller than the natural
        // content size, both dimensions have to be driven explicitly: the
        // larger of the GridLayout's own implicit size and the ScrollView's
        // available size.
        //
        // width/height are set imperatively (via the handlers below) rather
        // than as plain `width: Math.max(implicitWidth, ...)` bindings.
        // Declaring it as a direct binding makes QtQuick Layouts report a
        // "Binding loop detected for property width/height": setting width
        // re-stretches this GridLayout's Layout.fillWidth/fillHeight
        // children, which re-triggers the internal size-hint recalculation
        // that implicitWidth/Height is read from, so the binding's own
        // dependency gets rewritten while it's still being evaluated. The
        // resulting value is stable (it converges immediately), but the
        // engine's loop detector flags the reentrant evaluation regardless.
        // Doing the same computation from onImplicitWidthChanged/
        // onImplicitHeightChanged instead is a plain, one-shot property
        // assignment rather than a tracked binding, so it isn't subject to
        // that diagnostic (see SiAmBlitterPanel.qml for the original fix).
        GridLayout {

            id: content

            function updateWidth() { width = Math.max(implicitWidth, scrollView.availableWidth) }
            function updateHeight() { height = Math.max(implicitHeight, scrollView.availableHeight) }

            Component.onCompleted: { updateWidth(); updateHeight() }
            onImplicitWidthChanged: updateWidth()
            onImplicitHeightChanged: updateHeight()

            Connections {
                target: scrollView
                function onAvailableWidthChanged() { content.updateWidth() }
                function onAvailableHeightChanged() { content.updateHeight() }
            }

            columns: 3
            columnSpacing: Style.largeSpacing
            rowSpacing: Style.largeSpacing

            //
            // Interrupts
            //

            SiBox {

                title: qsTr("Interrupts")
                Layout.preferredWidth: root.columnWidth
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Style.tinySpacing

                // One row per interrupt bit (14 down to 0) -- listed
                // explicitly rather than via a Repeater, so each row reads
                // directly off the source (see SiC64VICPanel's Interrupts
                // box for the same explicit-grid shape). Column 1 (INTENA)
                // is right-aligned, column 2 (INTREQ) left-aligned.
                GridLayout {

                    Layout.alignment: Qt.AlignHCenter
                    columns: 2
                    columnSpacing: Style.largeSpacing
                    rowSpacing: 0 // Style.tinySpacing

                    // INTENA/INTREQ header, embedded into a single
                    // SiHex16 the same way SiAmCIAPanel's Mask/
                    // Control Register rows embed a second value as an
                    // accessory -- and placed as the grid's own first row
                    // (spanning both columns) rather than a separate
                    // RowLayout above it.
                    SiHex16 {
                        label: qsTr("INTENA"); labelWidth: 55; value: paula.intena; Layout.alignment: Qt.AlignRight
                    }
                    SiHex16 {
                        suffix: qsTr("INTREQ"); suffixWidth: 55; value: paula.intreq; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(14); label: paula.intBitLabel(14); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(14); suffix: paula.intBitLabel(14); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(13); label: paula.intBitLabel(13); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(13); suffix: paula.intBitLabel(13); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(12); label: paula.intBitLabel(12); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(12); suffix: paula.intBitLabel(12); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(11); label: paula.intBitLabel(11); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(11); suffix: paula.intBitLabel(11); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(10); label: paula.intBitLabel(10); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(10); suffix: paula.intBitLabel(10); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(9); label: paula.intBitLabel(9); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(9); suffix: paula.intBitLabel(9); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(8); label: paula.intBitLabel(8); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(8); suffix: paula.intBitLabel(8); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(7); label: paula.intBitLabel(7); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(7); suffix: paula.intBitLabel(7); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(6); label: paula.intBitLabel(6); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(6); suffix: paula.intBitLabel(6); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(5); label: paula.intBitLabel(5); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(5); suffix: paula.intBitLabel(5); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(4); label: paula.intBitLabel(4); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(4); suffix: paula.intBitLabel(4); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(3); label: paula.intBitLabel(3); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(3); suffix: paula.intBitLabel(3); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(2); label: paula.intBitLabel(2); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(2); suffix: paula.intBitLabel(2); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(1); label: paula.intBitLabel(1); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(1); suffix: paula.intBitLabel(1); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }

                    SuLabeledBitView {
                        readOnly: true; checked: paula.intenaBit(0); label: paula.intBitLabel(0); labelWidth: 55; Layout.alignment: Qt.AlignRight
                    }
                    SuLabeledBitView {
                        readOnly: true; checked: paula.intreqBit(0); suffix: paula.intBitLabel(0); suffixWidth: 55; Layout.alignment: Qt.AlignLeft
                    }
                }
            }

            //
            // Disk Controller
            //

            ColumnLayout {

                Layout.preferredWidth: root.columnWidth
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Style.largeSpacing

                SiBox {

                    id: dc

                    readonly property int lw: 80

                    title: qsTr("Disk Controller")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Style.mediumSpacing

                    ColumnLayout {

                        Layout.alignment: Qt.AlignHCenter
                        spacing: Style.tinySpacing

                        RowLayout {
                            spacing: Style.smallSpacing
                            SuLabel {
                                text: qsTr("Selected Drive:")
                            }
                            Repeater {
                                model: 4
                                RowLayout {
                                    required property int index
                                    spacing: 2
                                    SuLabel {
                                        text: index
                                    }
                                    SuLabeledBitView {
                                        readOnly: true; checked: paula.selectedDrive === index
                                    }
                                }
                            }
                        }

                        RowLayout {
                            spacing: Style.smallSpacing
                            SuLabel {
                                text: qsTr("State:")
                            }
                            SuLabel {
                                text: paula.dcStateText; font.weight: 500
                            }
                        }

                        GridLayout {

                            Layout.topMargin: Style.smallSpacing
                            columns: 2
                            columnSpacing: Style.largeSpacing
                            rowSpacing: Style.tinySpacing

                            SiHex16 {
                                label: qsTr("DSKLEN"); labelWidth: dc.lw; value: paula.dsklen
                            }
                            SiHex8 {
                                label: qsTr("ADKCON HI"); labelWidth: dc.lw; value: paula.adkconHi
                            }

                            SuLabeledBitView {
                                checked: paula.dmaen; label: qsTr("DMAEN"); labelWidth: dc.lw
                            }
                            SuLabeledBitView {
                                checked: paula.precomp1; label: qsTr("PRECOMP1"); labelWidth: dc.lw
                            }

                            SuLabeledBitView {
                                checked: paula.write; label: qsTr("WRITE"); labelWidth: dc.lw
                            }
                            SuLabeledBitView {
                                checked: paula.precomp0; label: qsTr("PRECOMP0"); labelWidth: dc.lw
                            }

                            SiHex16 {
                                label: qsTr("DSKBYTE"); labelWidth: dc.lw; value: paula.dskbytr
                            }
                            SuLabeledBitView {
                                checked: paula.mfmprec; label: qsTr("MFMPREC"); labelWidth: dc.lw
                            }

                            SuLabeledBitView {
                                checked: paula.byteready; label: qsTr("BYTEREADY"); labelWidth: dc.lw
                            }
                            SuLabeledBitView {
                                checked: paula.uartbrk; label: qsTr("UARTBRK"); labelWidth: dc.lw
                            }

                            SuLabeledBitView {
                                checked: paula.dmaon; label: qsTr("DMAON"); labelWidth: dc.lw
                            }
                            SuLabeledBitView {
                                checked: paula.wordsync; label: qsTr("WORDSYNC"); labelWidth: dc.lw
                            }

                            SuLabeledBitView {
                                checked: paula.diskwrite; label: qsTr("DISKWRITE"); labelWidth: dc.lw
                            }
                            SuLabeledBitView {
                                checked: paula.msbsync; label: qsTr("MSBSYNC"); labelWidth: dc.lw
                            }

                            SuLabeledBitView {
                                checked: paula.wordequal; label: qsTr("WORDEQUAL"); labelWidth: dc.lw
                            }
                            SuLabeledBitView {
                                checked: paula.fast; label: qsTr("FAST"); labelWidth: dc.lw
                            }

                            SiHex16 {
                                label: qsTr("DSKSYNC"); value: paula.dsksync; labelWidth: dc.lw
                            }
                            SuText {
                                visible: paula.dsksyncWarning
                                text: qsTr("(expected 4489)")
                                color: "#E0A030"
                            }
                        }
                    }
                }

                SiBox {

                Layout.fillWidth: true
                title: qsTr("FIFO Buffer")

                RowLayout {

                    Layout.alignment: Qt.AlignHCenter
                    spacing: Style.tinySpacing

                    SuText {
                        text: "→"
                        DebugRect {}
                    }

                    Repeater {
                        model: 6
                        SiHex8 {
                            required property int index
                            hide: index >= paula.fifoCount
                            value: paula.fifoValueAt(index)
                        }
                    }

                    SuText {
                        text: "→"
                    }
                }
            }
            }

            //
            // Audio
            //

            ColumnLayout {

                Layout.preferredWidth: root.columnWidth
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Style.mediumSpacing

                SiBox {

                    title: qsTr("Audio")
                    Layout.fillWidth: true
                    spacing: Style.mediumSpacing

                    ColumnLayout {

                        Layout.alignment: Qt.AlignHCenter
                        Layout.fillWidth: true
                        spacing: Style.mediumSpacing

                        GridLayout {

                            Layout.alignment: Qt.AlignHCenter
                            columns: 5
                            columnSpacing: Style.mediumSpacing
                            rowSpacing: Style.tinySpacing

                            // Transposed from the register-per-row layout this
                            // used to have: channel index (0-3) down the first
                            // column, register name across the header row --
                            // this way the grid only needs 5 narrow columns
                            // instead of 5 wide ones, saving horizontal space.
                            Item {
                            } // Layout.preferredWidth: 24 }
                            SuLabel {
                                size: Size.small; text: qsTr("AUDxLEN"); horizontalAlignment: Text.AlignHCenter
                            } // ;Layout.preferredWidth: 48 }
                            SuLabel {
                                size: Size.small; text: qsTr("AUDxPER"); horizontalAlignment: Text.AlignHCenter
                            } // ; Layout.preferredWidth: 48 }
                            SuLabel {
                                size: Size.small; text: qsTr("AUDxVOL"); horizontalAlignment: Text.AlignHCenter
                            } // ; Layout.preferredWidth: 48 }
                            SuLabel {
                                size: Size.small; text: qsTr("AUDxDAT"); horizontalAlignment: Text.AlignHCenter
                            } // ; Layout.preferredWidth: 48 }

                            SuLabel {
                                size: Size.small; text: "0"; horizontalAlignment: Text.AlignHCenter
                            }
                            SiHex16 {
                                value: paula.audioLen(0)
                            }
                            SiHex16 {
                                value: paula.audioPer(0)
                            }
                            SiHex16 {
                                value: paula.audioVol(0)
                            }
                            SiHex16 {
                                value: paula.audioDat(0)
                            }

                            SuLabel {
                                size: Size.small; text: "1"; horizontalAlignment: Text.AlignHCenter
                            }
                            SiHex16 {
                                value: paula.audioLen(1)
                            }
                            SiHex16 {
                                value: paula.audioPer(1)
                            }
                            SiHex16 {
                                value: paula.audioVol(1)
                            }
                            SiHex16 {
                                value: paula.audioDat(1)
                            }

                            SuLabel {
                                size: Size.small; text: "2"; horizontalAlignment: Text.AlignHCenter
                            }
                            SiHex16 {
                                value: paula.audioLen(2)
                            }
                            SiHex16 {
                                value: paula.audioPer(2)
                            }
                            SiHex16 {
                                value: paula.audioVol(2)
                            }
                            SiHex16 {
                                value: paula.audioDat(2)
                            }

                            SuLabel {
                                size: Size.small; text: "3"; horizontalAlignment: Text.AlignHCenter
                            }
                            SiHex16 {
                                value: paula.audioLen(3)
                            }
                            SiHex16 {
                                value: paula.audioPer(3)
                            }
                            SiHex16 {
                                value: paula.audioVol(3)
                            }
                            SiHex16 {
                                value: paula.audioDat(3)
                            }
                        }
                    }
                }

                ColumnLayout {

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Style.mediumSpacing

                    RowLayout {

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: Style.mediumSpacing

                        SiBox {
                            title: qsTr("State machine 0")
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            StateDiagram {
                                currentState: paula.displayState(0)
                            }
                        }

                        SiBox {
                            title: qsTr("State machine 1")
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            StateDiagram {
                                currentState: paula.displayState(1)
                            }
                        }
                    }

                    RowLayout {

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: Style.mediumSpacing

                        SiBox {
                            title: qsTr("State machine 2")
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            StateDiagram {
                                currentState: paula.displayState(2)
                            }
                        }

                        SiBox {
                            title: qsTr("State machine 3")
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            StateDiagram {
                                currentState: paula.displayState(3)
                            }
                        }
                    }
                }
            }
        }
    }
}
