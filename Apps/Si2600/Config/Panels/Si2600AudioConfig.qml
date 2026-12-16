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

    readonly property AtariController controller: AtariController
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
        // Sampling
        //

        ConfigSection {

            header: "SAMPLING"
            size: root.sectionWidth

            SuLabeledComboBox {

                l: "Method:"
                controlWidth: 160
                model: ["Averaging", "Hold", "Nearest", "Linear"]

                tags: [3, 0, 1, 2]
                currentIndex: config.AUD_SAMPLING
                onActivated: (index) => config.AUD_SAMPLING = index
            }
        }

        //
        // Synchronization
        //

        ConfigSection {

            header: "SYNCHRONIZATION"
            size: root.sectionWidth

            SuLabeledCheckBox {

                r: "Adapt the sample rate to the speed of the host"

                checked: config.AUD_ASR
                onClicked: config.AUD_ASR = checked
            }
        }
    }
}
