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

// Port of vAmiga's own GUI/Inspector/BlitterPanel.swift -- there is no C64
// counterpart to port from (the Blitter is Amiga-only). Its own top-level
// window (see SiAmInspectorWindow.qml).
//
// One deliberate departure from every other ported panel here: number
// formatting does NOT follow controller.inspectorController's shared hex/
// decimal toggle. The Swift reference doesn't have (or want) a shared
// toggle either -- every field has its own fixed formatter (fmt4/fmt8 for
// BLTCON0/1's sub-fields and the barrel shifters' shift amounts, fmt16 hex
// for the Blitter Data box's Hold/Old/New registers, fmt16b *binary* for
// everything in the Mask/Shift/Fill Circuitries and Minterm Generator
// boxes) -- because for a bit-logic circuit view, the actual bit pattern
// matters more than whatever base the user happens to have the rest of
// the Inspector set to. This file reproduces that fixed-format-per-field
// scheme exactly rather than wiring these to root.numBase like
// SiAmCIAPanel/SiAmCopperPanel do.
SiAmInspectorWindow {

    id: root

    titleText: qsTr("Blitter Inspector")
    currentController: controller.blitterController

    readonly property var blitter: controller.blitterController

    // Shared width for every SiBox (see SiAmCIAPanel)
    readonly property real columnWidth: Math.max(260,
        (scrollView.availableWidth - Style.largeSpacing * 2) / 3)

    // Shared label width for every field in this panel
    readonly property int labelWidth: 64

    // BLTCON0/1's ash/bsh + sub-field bytes, and the barrel shifters' shift
    // amounts -- fmt4/fmt8 in the Swift reference (fixed hex, not tied to
    // the shared format setting -- see the class comment).
    component SiHex4: SuLabeledNumberView {
        size: Size.small
        font.weight: 500
        controlWidth: 32
        bits: 4
        base: 16
        padded: true
    }

    // SuLabeledByteView's default width (32) is a bit tight for this
    // panel's sub-byte fields.
    component SiHex8: SuLabeledByteView {
        controlWidth: 44
    }

    // Blitter Data's Hold/Old/New registers -- fmt16 hex in the Swift
    // reference. SuLabeledWordView's own default width fits, so it's used
    // directly (no local alias) everywhere below.

    // Mask/Shift/Fill Circuitry and Minterm Generator values -- fmt16b
    // binary in the Swift reference.
    component SiBin16: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 140
        bits: 16
        base: 2
        padded: true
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
        // that diagnostic.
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
            // Blitter Control + Blitter Data
            //

            ColumnLayout {

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: root.columnWidth
                spacing: Style.mediumSpacing

                SiBox {

                    title: qsTr("Blitter Control")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Style.mediumSpacing

                    ColumnLayout {

                        Layout.alignment: Qt.AlignHCenter
                        spacing: Style.tinySpacing

                        SiHex4 {

                            labelWidth: root.labelWidth
                            label: qsTr("BLTCON0:")
                            value: blitter.bltcon0A

                            SiHex4 { value: blitter.bltcon0B }
                            SiHex8 { value: blitter.bltcon0C }
                        }

                        SiHex4 {

                            labelWidth: root.labelWidth
                            label: qsTr("BLTCON1:")
                            value: blitter.bltcon1A

                            SiHex4 { value: blitter.bltcon1B }
                            SiHex8 { value: blitter.bltcon1C }
                        }

                        SuLabeledCheckBox { size: Size.small; labelWidth: root.labelWidth; readOnly: true; checked: blitter.exclusiveFill; suffix: qsTr("Exclusive Fill") }
                        SuLabeledCheckBox { size: Size.small; labelWidth: root.labelWidth; readOnly: true; checked: blitter.inclusiveFill; suffix: qsTr("Inclusive Fill") }
                        SuLabeledCheckBox { size: Size.small; labelWidth: root.labelWidth; readOnly: true; checked: blitter.fillCarry; suffix: qsTr("Fill Carry") }
                        SuLabeledCheckBox { size: Size.small; labelWidth: root.labelWidth; readOnly: true; checked: blitter.descending; suffix: qsTr("Descending") }
                        SuLabeledCheckBox { size: Size.small; labelWidth: root.labelWidth; readOnly: true; checked: blitter.lineMode; suffix: qsTr("Line Mode") }

                        SuLabeledCheckBox {

                            size: Size.small
                            labelWidth: root.labelWidth
                            label: qsTr("BBUSY:")
                            readOnly: true
                            checked: blitter.bbusy
                        }
                    }
                }

                SiBox {

                    title: qsTr("Blitter Data")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Style.mediumSpacing

                    GridLayout {

                        Layout.alignment: Qt.AlignHCenter
                        columns: 4
                        columnSpacing: Style.smallSpacing
                        rowSpacing: Style.tinySpacing

                        Item { Layout.preferredWidth: 70 }
                        SuLabel { size: Size.small; text: qsTr("Hold"); horizontalAlignment: Text.AlignHCenter; Layout.preferredWidth: 52 }
                        SuLabel { size: Size.small; text: qsTr("Old"); horizontalAlignment: Text.AlignHCenter; Layout.preferredWidth: 52 }
                        SuLabel { size: Size.small; text: qsTr("New"); horizontalAlignment: Text.AlignHCenter; Layout.preferredWidth: 52 }

                        SuLabeledCheckBox { size: Size.small; readOnly: true; checked: blitter.useA; label: qsTr("Channel A") }
                        SuLabeledWordView { value: blitter.aHold }
                        SuLabeledWordView { value: blitter.aOld }
                        SuLabeledWordView { value: blitter.aNew }

                        SuLabeledCheckBox { size: Size.small; readOnly: true; checked: blitter.useB; label: qsTr("Channel B") }
                        SuLabeledWordView { value: blitter.bHold }
                        SuLabeledWordView { value: blitter.bOld }
                        SuLabeledWordView { value: blitter.bNew }

                        SuLabeledCheckBox { size: Size.small; readOnly: true; checked: blitter.useC; label: qsTr("Channel C") }
                        SuLabeledWordView { value: blitter.cHold }
                        Item { }
                        Item { }

                        SuLabeledCheckBox { size: Size.small; readOnly: true; checked: blitter.useD; label: qsTr("Channel D") }
                        SuLabeledWordView { value: blitter.dHold }
                        Item { }
                        SuLabeledCheckBox { size: Size.small; readOnly: true; checked: blitter.bzero; suffix: qsTr("BZERO") }
                    }
                }
            }

            //
            // Mask, Shift, and Fill Circuitries
            //

            ColumnLayout {

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: root.columnWidth
                spacing: Style.mediumSpacing

                SiBox {

                    title: qsTr("Mask")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Style.smallSpacing

                    ColumnLayout {

                        Layout.alignment: Qt.AlignHCenter
                        spacing: Style.tinySpacing

                        SiBin16 { label: qsTr("Unmasked:"); labelWidth: root.labelWidth; value: blitter.unmasked }

                        SiBin16 {

                            label: qsTr("First word:"); labelWidth: root.labelWidth; value: blitter.afwm
                            SuLabeledCheckBox { size: Size.small; readOnly: true; checked: blitter.firstWord }
                        }

                        SiBin16 {

                            label: qsTr("Last word:"); labelWidth: root.labelWidth; value: blitter.alwm
                            SuLabeledCheckBox { size: Size.small; readOnly: true; checked: blitter.lastWord }
                        }

                        SiBin16 { label: qsTr("Masked:"); labelWidth: root.labelWidth; value: blitter.masked }
                    }
                }

                SiBox {

                    title: qsTr("Shift:")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Style.smallSpacing

                    ColumnLayout {

                        Layout.alignment: Qt.AlignHCenter
                        spacing: Style.tinySpacing

                        SiBin16 {
                            label: qsTr("Barrel A In:"); labelWidth: root.labelWidth; value: blitter.barrelAIn
                            SuLabeledCheckBox { size: Size.small; hide: true }
                        }

                        SiHex4 {

                            labelWidth: root.labelWidth
                            label: qsTr("<<")
                            value: blitter.barrelAShift }

                        SiBin16 {

                            labelWidth: root.labelWidth
                            label: "="
                            value: blitter.barrelAOut
                        }

                        SiBin16 { label: qsTr("Barrel B In:"); labelWidth: root.labelWidth; value: blitter.barrelBIn
                        }

                        SiHex4 {

                            labelWidth: root.labelWidth
                            label: qsTr("<<")
                            value: blitter.barrelBShift }

                        SiBin16 {

                            labelWidth: root.labelWidth
                            label: "="
                            value: blitter.barrelBOut
                        }
                    }
                }

                SiBox {

                    title: qsTr("Fill")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: Style.smallSpacing

                    ColumnLayout {

                        Layout.alignment: Qt.AlignHCenter
                        spacing: Style.tinySpacing

                        SiBin16 {
                            label: qsTr("Fill in:"); labelWidth: root.labelWidth; value: blitter.fillIn
                            SuLabeledCheckBox { size: Size.small; hide: true }
                        }
                        SiBin16 {
                            label: qsTr("Fill out:"); labelWidth: root.labelWidth; value: blitter.fillOut
                        }
                    }
                }
            }

            //
            // Minterm Generator
            //

            SiBox {

                title: qsTr("Minterm Generator")
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: root.columnWidth
                spacing: Style.smallSpacing

                ColumnLayout {

                    Layout.alignment: Qt.AlignHCenter
                    spacing: Style.tinySpacing

                    SiBin16 { label: qsTr("A:"); labelWidth: 40; value: blitter.mintermA }
                    SiBin16 { label: qsTr("B:"); labelWidth: 40; value: blitter.mintermB }
                    SiBin16 { label: qsTr("C:"); labelWidth: 40; value: blitter.mintermC }

                    Repeater {

                        model: 8

                        SiBin16 {

                            required property int index
                            labelWidth: 40
                            label: blitter.lfLabel(index) + ":"
                            value: blitter.lfValue(index)

                            SuLabeledCheckBox {

                                size: Size.small
                                readOnly: true
                                checked: blitter.lfEnabled(index)
                            }
                        }
                    }

                    SiBin16 { label: qsTr("Out:"); labelWidth: 40; value: blitter.lfOut }
                }
            }
        }
    }
}
