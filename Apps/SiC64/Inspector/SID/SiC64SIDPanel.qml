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

SiC64InspectorWindow {

    id: root

    titleText: qsTr("SID Inspector")
    currentController: controller.sidController

    readonly property var sid: controller.sidController
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10
    readonly property bool numPadded: controller.format === 1 || controller.format === 3

    // Shared width for every SiBox
    readonly property real columnWidth: Math.max(260,
        (scrollView.availableWidth - Style.largeSpacing * 2) / 3)

    component SuLabeledByteView: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        controlWidth: 32
        bits: 8
        base: root.numBase
        padded: root.numPadded
    }

    // Read-only, combo-box-styled summary of a set of mutually-combinable
    // flags (e.g. the waveform or filter-type bits) -- joins the active
    // flag names with "+", or shows "None" when nothing is set.
    function flagSummary(flags) {

        var parts = []
        for (var i = 0; i < flags.length; i++) {
            if (flags[i][0]) parts.push(flags[i][1])
        }
        return parts.length ? parts.join("+") : qsTr("None")
    }

    // One SID voice: waveform readout, frequency/pulse width, ADSR envelope
    // and the gate/sync/ring/test control bits.
    component Voice: SiBox {

        id: voiceBox

        property var v: ({})
        readonly property int labelWidth: 60
        readonly property string waveformText: root.flagSummary([
            [v.wavTriangle, qsTr("Triangle")],
            [v.wavSawtooth, qsTr("Sawtooth")],
            [v.wavPulse, qsTr("Pulse")],
            [v.wavNoise, qsTr("Noise")]
        ])

        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Style.mediumSpacing

        SuLabeledTextView {

            size: Size.small
            label: qsTr("Waveform:")
            labelWidth: voiceBox.labelWidth
            text: voiceBox.waveformText
        }

        RowLayout {

            Layout.fillWidth: true

            SuLabeledByteView {

                label: qsTr("Frequency:")
                labelWidth: voiceBox.labelWidth
                bits: 16
                value: voiceBox.v.frequency
            }

            HSpacer { }

            SuLabeledByteView {

                label: qsTr("Width:")
                // labelWidth: 80
                bits: 12
                value: voiceBox.v.pulseWidth
            }
        }

        SuLabeled {

            size: Size.small
            label: qsTr("ADSR:")
            labelWidth: voiceBox.labelWidth
            hasFlexControl: false

            control: [

                RowLayout {

                    spacing: Style.smallSpacing

                    SuLabeledByteView { bits: 4; value: voiceBox.v.attackRate }
                    SuText { text: "-"; Layout.leftMargin: 1 }
                    SuLabeledByteView { bits: 4; value: voiceBox.v.decayRate }
                    SuText { text: "-"; Layout.leftMargin: 1 }
                    SuLabeledByteView { bits: 4; value: voiceBox.v.sustainRate }
                    SuText { text: "-"; Layout.leftMargin: 1 }
                    SuLabeledByteView { bits: 4; value: voiceBox.v.releaseRate }
                }
            ]
        }

        SuLabeledCheckBox {

            size: Size.small
            indent: voiceBox.labelWidth
            checked: voiceBox.v.test
            suffix: qsTr("Test")

            SuLabeledCheckBox { size: Size.small; checked: voiceBox.v.gate; suffix: qsTr("Gate") }
            SuLabeledCheckBox { size: Size.small; checked: voiceBox.v.sync; suffix: qsTr("Sync") }
            SuLabeledCheckBox { size: Size.small; checked: voiceBox.v.ring; suffix: qsTr("Ring") }
        }

        VSpacer { }
    }

    ColumnLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        //
        // Top row
        //

        RowLayout {

            Layout.fillWidth: true

            Item { Layout.fillWidth: true }

            SuSegmentedControl {
                model: ["SID 1", "SID 2", "SID 3", "SID 4"]
                currentIndex: sid.selectedSID
                onActivated: (index) => sid.selectedSID = index
            }

            Item { Layout.fillWidth: true }
        }

        //
        // Content area
        //

        ScrollView {

            id: scrollView

            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true
            contentWidth: content.implicitWidth

            GridLayout {

                id: content

                columns: 3
                columnSpacing: Style.largeSpacing
                rowSpacing: Style.largeSpacing

                //
                // Voices
                //

                Repeater {

                    model: sid.voices

                    delegate: Voice {

                        required property var modelData
                        required property int index

                        title: qsTr("Voice %1").arg(index + 1)
                        v: modelData
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: root.columnWidth
                    }
                }

                //
                // Volume/pots/filter, Audio buffer
                //

                SiBox {

                    id: mixerBox

                    readonly property int labelWidth: 60

                    title: qsTr("Volume, Potentiometer, Audio Filter")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: root.columnWidth
                    spacing: Style.mediumSpacing

                    RowLayout {

                        Layout.fillWidth: true
                        spacing: Style.tinySpacing

                        SuLabeledByteView {

                            label: qsTr("Volume:")
                            labelWidth: mixerBox.labelWidth
                            value: sid.volume
                        }

                        HSpacer { }

                        SuLabeledByteView {

                            label: qsTr("PotX:")
                            value: sid.volume
                        }

                        HSpacer { }

                        SuLabeledByteView {

                            label: qsTr("PotY:")
                            value: sid.potY
                        }
                    }

                    SuLabeledTextView {

                        size: Size.small
                        label: qsTr("Filter type:")
                        labelWidth: mixerBox.labelWidth
                        text: root.flagSummary([
                            [sid.filterLowPass, qsTr("Low")],
                            [sid.filterBandPass, qsTr("Band")],
                            [sid.filterHighPass, qsTr("High")]
                        ])
                    }

                    SuLabeledCheckBox {

                        size: Size.small
                        labelWidth: mixerBox.labelWidth
                        label: qsTr("Apply to:")
                        checked: sid.filter1
                        suffix: "1"

                        SuLabeledCheckBox { size: Size.small; checked: sid.filter2; suffix: "2" }
                        SuLabeledCheckBox { size: Size.small; checked: sid.filter3; suffix: "3" }
                    }

                    RowLayout {

                        SuLabeledByteView {

                            size: Size.small
                            labelWidth: mixerBox.labelWidth
                            label: qsTr("Cutoff:")
                            bits: 12
                            value: sid.filterCutoff
                        }

                        HSpacer { }

                        SuLabeledByteView {

                            size: Size.small
                            label: qsTr("Resonance:")
                            bits: 4
                            value: sid.filterResonance
                        }
                    }

                    VSpacer { }
                }

                SiBox {

                    id: waveformBox
                    title: qsTr("Waveform")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: root.columnWidth
                    spacing: Style.mediumSpacing

                    SuLabeledComboBox {

                        label: "Show:"
                        model: [qsTr("Audio out"), qsTr("Selected SID")]
                        currentIndex: sid.waveformSource
                        onCurrentIndexChanged: sid.waveformSource = currentIndex
                    }

                    Rectangle {

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 100
                        color: Palette.background
                        border.color: Palette.surface
                        border.width: 1
                        radius: Style.radius
                        clip: true

                        SiC64Waveform {

                            anchors.fill: parent
                            anchors.margins: 1
                            // -1 draws the combined buffer; otherwise the selected SID
                            sid: root.sid.waveformSource === 1 ? root.sid.selectedSID : -1
                        }
                    }
                }

                SiBox {

                    id: audioBox
                    title: qsTr("Audio Buffer")
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.preferredWidth: root.columnWidth
                    spacing: Style.mediumSpacing

                    SuLabeledProgressBar {

                        size: Size.small
                        label: "Fill level:"
                        labelWidth: 60
                        suffixWidth: 32
                        from: 0
                        to: 100
                        suffix: sid.audioFillText
                        value: sid.audioFill
                    }

                    SuLabel {

                        size: Size.small
                        leftPadding: 60
                        text: qsTr("%1 underflows").arg(sid.underflows)
                    }

                    SuLabel {

                        size: Size.small
                        leftPadding: 60
                        text: qsTr("%1 overflows").arg(sid.overflows)
                    }

                    VSpacer { }
                }
            }
        }
    }
}
