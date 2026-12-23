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

SettingsPage {

    id: root

    readonly property Si2600Controller controller: Si2600Controller
    readonly property var config: controller.configController

    readonly property int labelWidth: 100
    readonly property int comboWidth: 200
    readonly property int sectionWidth: 320

    toolbar: ConfigToolbar {

        heading: "Audio Settings"

        menuContent: [

            MenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreAudioDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
    }

    ConfigGrid {

        //
        // Audio In
        //

        ConfigSection {

            header: "AUDIO IN"
            size: root.sectionWidth
            implicitHeight: 180

            RowLayout {

                Layout.leftMargin: Style.largeSpacing
                Layout.rightMargin: Style.largeSpacing

                HSpacer { }

                AudioControl {

                    label: "Channel 1"
                    Layout.fillWidth: true

                    sliderValue: config.AUD_VOL0
                    onSliderMoved: (value) => config.AUD_VOL0 = Math.round(value)

                    // The pan factor ranges from -100 to 100, the knob from 0 to 100
                    knobValue: 50 + config.AUD_PAN0 / 2
                    onKnobMoved: (value) => config.AUD_PAN0 = Math.round(2 * (value - 50))
                }

                AudioControl {

                    label: "Channel 2"
                    Layout.fillWidth: true

                    sliderValue: config.AUD_VOL1
                    onSliderMoved: (value) => config.AUD_VOL1 = Math.round(value)

                    // The pan factor ranges from -100 to 100, the knob from 0 to 100
                    knobValue: 50 + config.AUD_PAN1 / 2
                    onKnobMoved: (value) => config.AUD_PAN1 = Math.round(2 * (value - 50))
                }

                HSpacer { }
            }
        }

        //
        // Audio Out
        //

        ConfigSection {

            header: "AUDIO OUT"
            size: root.sectionWidth
            implicitHeight: 180

            RowLayout {

                Layout.leftMargin: Style.largeSpacing
                Layout.rightMargin: Style.largeSpacing

                HSpacer { }

                AudioControl {

                    label: "Left"
                    Layout.fillWidth: true
                    knob: false

                    sliderValue: config.AUD_VOL_L
                    onSliderMoved: (value) => config.AUD_VOL_L = Math.round(value)
                }

                AudioControl {

                    label: "Right"
                    Layout.fillWidth: true
                    knob: false

                    sliderValue: config.AUD_VOL_R
                    onSliderMoved: (value) => config.AUD_VOL_R = Math.round(value)
                }

                HSpacer { }
            }
        }

        //
        // Audio Synthesis
        //

        ConfigSection {

            header: "AUDIO SYNTHESIS"
            size: root.sectionWidth

            SuLabeledComboBox {

                l: "Sampling:"
                lwidth: 100
                controlWidth: 160
                model: ["Averaging", "Hold", "Nearest", "Linear"]

                tags: [3, 0, 1, 2]
                currentIndex: config.AUD_SAMPLING
                onActivated: (index) => config.AUD_SAMPLING = index
            }

            SuLabeledComboBox {

                l: "Sample rate:"
                lwidth: 100
                controlWidth: 160
                model: ["Constant", "Adaptive (ASR)"]
                currentIndex: config.AUD_ASR ? 1 : 0
                onActivated: (index) => config.AUD_ASR = index === 1

                HoverHandler {
                    id: asrHover
                }
                ToolTip.visible: asrHover.hovered
                ToolTip.delay: 500
                ToolTip.text: config.AUD_ASR
                    ? "ASR (Adaptive Sample Rate) dynamically adjusts the sampling rate to maintain audio sync, preventing buffer underflows and overflows caused by drift between emulated and real-time playback rates."
                    : "Synthesizes audio at a constant sampling rate, ignoring drift between emulated and real-time playback rates. This may cause buffer underflows and overflows over time, leading to audio stutter or glitches."
            }

            SuLabeledSlider {

                id: capacity

                l: "Capacity:"
                lwidth: root.labelWidth
                controlWidth: 160
                Layout.fillWidth: true
                from: 4096
                to: 65536
                value: config.AUD_BUFFER_SIZE
                onMoved: (value) => config.AUD_BUFFER_SIZE = Math.round(value)
            }

            // The slider starts right after the left label and is controlWidth
            // wide. A label of the same width and offset, right-aligned, ends
            // exactly where the slider ends.
            SuLabel {

                text: "%1 samples".arg(config.AUD_BUFFER_SIZE)
                horizontalAlignment: Text.AlignRight
                Layout.leftMargin: capacity.lwidth
                Layout.preferredWidth: capacity.controlWidth
            }
        }
    }
}
