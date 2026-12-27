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

    readonly property SiAmController controller: SiAmController
    readonly property var config: controller.configController

    readonly property int labelWidth: 70
    readonly property int sectionWidth: 320

    // DiskController::checkOption only accepts -1, 1, 2, 4, 8 for DC_SPEED
    // (-1 = as fast as possible, 1 = real disk speed, 2/4/8 = that many
    // times faster) -- see DiskController.cpp.
    readonly property var driveSpeeds: [-1, 1, 2, 4, 8]
    readonly property var driveSpeedNames: ["Turbo", "Original", "2x", "4x", "8x"]

    // Configuration.swift's todBug/eClockSyncing wrappers read CiaA and
    // write both chips at once -- see the class comment.
    function setCiaTodBug(v) { config.CIA_A_TODBUG = v ? 1 : 0; config.CIA_B_TODBUG = v ? 1 : 0 }
    function setCiaEClockSyncing(v) { config.CIA_A_ECLOCK_SYNCING = v; config.CIA_B_ECLOCK_SYNCING = v }

    toolbar: ConfigToolbar {

        heading: "Compatibility Settings"

        menuContent: [

            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreCompatibilityDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
    }

    ConfigGrid {

        id: grid

        //
        // Floppy Drives
        //

        ConfigSection {

            header: "FLOPPY DRIVES"
            size: root.sectionWidth

            SuLabeledComboBox {

                label: "Speed:"
                labelWidth: root.labelWidth
                Layout.fillWidth: true
                model: root.driveSpeedNames
                currentIndex: root.driveSpeeds.indexOf(config.DC_SPEED)
                onCurrentIndexChanged: config.DC_SPEED = root.driveSpeeds[currentIndex]
            }

            SuLabeledCheckBox {

                labelWidth: root.labelWidth
                suffix: "Emulate mechanical delays"
                checked: config.DRIVE_MECHANICS
                onClicked: config.DRIVE_MECHANICS = checked
            }

            SuLabeledCheckBox {

                label: "Piracy:"
                labelWidth: root.labelWidth
                suffix: "Ignore writes to DSKSYNC"
                checked: config.DC_LOCK_DSKSYNC
                onClicked: config.DC_LOCK_DSKSYNC = checked
            }

            SuLabeledCheckBox {

                labelWidth: root.labelWidth
                suffix: "Always find a SYNC mark"
                checked: config.DC_AUTO_DSKSYNC
                onClicked: config.DC_AUTO_DSKSYNC = checked
            }
        }

        //
        // Chipset Features
        //

        ConfigSection {

            header: "CHIPSET FEATURES"
            size: root.sectionWidth

            SuLabeledCheckBox {

                suffix: "Emulate Slow Ram mirror"
                checked: config.MEM_SLOW_RAM_MIRROR
                onClicked: config.MEM_SLOW_RAM_MIRROR = checked
            }

            SuLabeledCheckBox {

                suffix: "Emulate TOD bug"
                checked: config.CIA_A_TODBUG !== 0
                onClicked: root.setCiaTodBug(checked)
            }

            SuLabeledCheckBox {

                suffix: "Emulate dropped register writes"
                checked: config.AGNUS_PTR_DROPS
                onClicked: config.AGNUS_PTR_DROPS = checked
            }
        }

        //
        // Keyboard
        //

        ConfigSection {

            header: "KEYBOARD"
            size: root.sectionWidth

            SuLabeledCheckBox {

                label: "Protocol:"
                labelWidth: root.labelWidth
                suffix: "Transmit keycodes bit by bit"
                checked: config.KBD_ACCURACY
                onClicked: config.KBD_ACCURACY = checked
            }
        }

        //
        // Timing
        //

        ConfigSection {

            header: "TIMING"
            size: root.sectionWidth

            SuLabeledCheckBox {

                suffix: "Sync CIA accesses with E-clock"
                checked: config.CIA_A_ECLOCK_SYNCING
                onClicked: root.setCiaEClockSyncing(checked)
            }

            SuLabeledCheckBox {
                
                suffix: "Emulate Slow Ram bus delays"
                checked: config.MEM_SLOW_RAM_DELAY
                onClicked: config.MEM_SLOW_RAM_DELAY = checked
            }
        }

        //
        // Blitter Accuracy
        //

        ConfigSection {

            header: "BLITTER ACCURACY"
            size: root.sectionWidth

            // The tick numbers and the two descriptive labels need
            // independent vertical offsets (numbers at 0%/50%/100% of the
            // slider's travel, descriptions at 25%/75%, in between) -- a
            // GridLayout only has whole rows shared by every column, so it
            // can't shift one side against the other. Positioning both
            // sides directly off bltSlider.height instead can.
            RowLayout {

                Layout.fillWidth: true
                spacing: Style.smallSpacing

                Item {

                    Layout.preferredWidth: tick2.implicitWidth
                    Layout.preferredHeight: bltSlider.height
                    Layout.alignment: Qt.AlignVCenter

                    SuLabel { id: tick2; text: "2"; anchors.horizontalCenter: parent.horizontalCenter; y: 0 }
                    SuLabel { text: "1"; anchors.horizontalCenter: parent.horizontalCenter; y: (parent.height - height) / 2 }
                    SuLabel { text: "0"; anchors.horizontalCenter: parent.horizontalCenter; y: parent.height - height }
                }

                SuSlider {

                    id: bltSlider
                    orientation: Qt.Vertical
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredHeight: 60
                    from: 0
                    to: 2
                    stepSize: 1
                    snapMode: Slider.SnapAlways
                    value: config.BLITTER_ACCURACY
                    onMoved: config.BLITTER_ACCURACY = value
                }

                Item {

                    Layout.fillWidth: true
                    Layout.preferredHeight: bltSlider.height
                    Layout.alignment: Qt.AlignVCenter

                    SuLabel {
                        text: "Move data word by word"
                        y: bltSlider.height * 0.25 - height / 2
                        color: config.BLITTER_ACCURACY >= 2 ? Palette.primary : Palette.tertiary
                    }

                    SuLabel {
                        text: "Use up bus cycles"
                        y: bltSlider.height * 0.75 - height / 2
                        color: config.BLITTER_ACCURACY >= 1 ? Palette.primary : Palette.tertiary
                    }
                }
            }
        }

        //
        // Sprites
        //

        ConfigSection {

            header: "SPRITES"
            size: root.sectionWidth

            SuLabeledCheckBox {
                suffix: "Detect Sprite-Sprite collisions"
                checked: config.DENISE_CLX_SPR_SPR
                onClicked: config.DENISE_CLX_SPR_SPR = checked
            }

            SuLabeledCheckBox {
                suffix: "Detect Sprite-Playfield collisions"
                checked: config.DENISE_CLX_SPR_PLF
                onClicked: config.DENISE_CLX_SPR_PLF = checked
            }

            SuLabeledCheckBox {
                suffix: "Detect Playfield-Playfield collisions"
                checked: config.DENISE_CLX_PLF_PLF
                onClicked: config.DENISE_CLX_PLF_PLF = checked
            }
        }
    }
}
