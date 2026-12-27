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

    readonly property int labelWidth: 100
    readonly property int sectionWidth: 320

    // Configuration.swift's ciaIdleSleep wrapper reads/writes both chips at
    // once -- see the class comment.
    function setCiaIdleSleep(v) { config.CIA_A_IDLE_SLEEP = v; config.CIA_B_IDLE_SLEEP = v }

    toolbar: ConfigToolbar {

        heading: "Performance Settings"

        menuContent: [

            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restorePerformanceDefaults()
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
        // Warp Mode
        //

        ConfigSection {

            header: "WARP MODE"
            size: root.sectionWidth

            SuLabeledComboBox {
                label: "Activation:"
                labelWidth: root.labelWidth
                Layout.fillWidth: true
                model: ["During disk activity", "Never", "Always"]
                currentIndex: config.AMIGA_WARP_MODE
                onCurrentIndexChanged: config.AMIGA_WARP_MODE = currentIndex
            }

            SuLabeledNumberInput {
                label: "Boot for"
                labelWidth: root.labelWidth
                Layout.fillWidth: true
                suffix: "seconds in warp mode."
                controlWidth: 48
                value: config.AMIGA_WARP_BOOT
                onValueEdited: (value) => config.AMIGA_WARP_BOOT = value
            }
        }

        //
        // Speed Boosters
        //

        ConfigSection {

            header: "SPEED BOOSTERS"
            size: root.sectionWidth

            SuLabeledCheckBox {
                suffix: "Put idle CIAs to sleep"
                checked: config.CIA_A_IDLE_SLEEP
                onClicked: root.setCiaIdleSleep(checked)
            }

            SuLabeledCheckBox {
                suffix: "Put idle audio backend to sleep"
                checked: config.AUD_FASTPATH
                onClicked: config.AUD_FASTPATH = checked
            }

            SuLabeledCheckBox {
                suffix: "Reduce frame rate in warp mode"
                checked: config.DENISE_FRAME_SKIPPING > 0
                onClicked: config.DENISE_FRAME_SKIPPING = checked ? 16 : 0
            }
        }

        //
        // Threading
        //

        ConfigSection {

            header: "THREADING"
            size: root.sectionWidth

            SuLabeledCheckBox {
                label: "Sync mode:"
                labelWidth: root.labelWidth
                suffix: "VSYNC"
                checked: config.AMIGA_VSYNC
                onClicked: config.AMIGA_VSYNC = checked
            }

            SuLabeledSlider {
                label: "Speed:"
                labelWidth: root.labelWidth
                Layout.fillWidth: true
                suffix: "%1 %".arg(config.AMIGA_SPEED_BOOST)
                enabled: !config.AMIGA_VSYNC
                from: 50
                to: 200
                stepSize: 5
                snapMode: Slider.SnapAlways
                value: config.AMIGA_SPEED_BOOST
                onMoved: (value) => config.AMIGA_SPEED_BOOST = value
            }

            SuLabeledSlider {
                label: config.AMIGA_RUN_AHEAD < 0 ? "Run behind:" : "Run ahead:"
                labelWidth: root.labelWidth
                Layout.fillWidth: true
                suffix: "%1 frames".arg(Math.abs(config.AMIGA_RUN_AHEAD))
                from: -config.maxRunBehind
                to: config.maxRunAhead
                stepSize: 1
                snapMode: Slider.SnapAlways
                value: config.AMIGA_RUN_AHEAD
                onMoved: (value) => config.AMIGA_RUN_AHEAD = value
            }
        }

        //
        // Compression
        //
    }
}
