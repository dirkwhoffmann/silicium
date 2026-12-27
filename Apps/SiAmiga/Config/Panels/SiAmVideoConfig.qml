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
import Silicium.Preferences
import Sulfur

// Port of vAmiga's own GUI/Settings/ViewControllers/VideoSettings.swift --
// the Monitor section only (palette/brightness/contrast/saturation, zoom,
// center), matching the scope SiC64VideoConfig.qml already settled on for
// the C64 side. VideoSettingsViewController's Effects section (enhancer/
// upscaler/blur/bloom/flicker/dotmask/scanlines/misalignment -- a whole
// shader pipeline) has no counterpart on the C64 side either, so it's left
// out here too rather than introduced as an Amiga-only one-off.
//
// The one real difference from SiC64VideoConfig.qml: vAmiga's Palette enum
// has an extra RGB entry the C64 side doesn't (Core/Peripherals/Monitor/
// MonitorTypes.h: COLOR, RGB, BLACK_WHITE, PAPER_WHITE, GREEN, AMBER, SEPIA)
// -- selecting it bypasses the monitor's color processing entirely, so
// VideoSettingsViewController.refresh() disables the brightness/contrast/
// saturation sliders while it's active ('adjustable = palette != .RGB').
// Reproduced here via the knobs' own 'enabled' binding.
SettingsPage {

    id: root

    readonly property SiAmController controller: SiAmController
    readonly property var config: controller.configController

    readonly property int labelWidth: 100
    readonly property int comboWidth: 220
    readonly property int sectionWidth: 320
    readonly property int knobWidth: 75

    // Palette::RGB, see the class comment.
    readonly property bool colorAdjustable: config.MON_PALETTE !== 1

    toolbar: ConfigToolbar {

        heading: "Video Settings"

        menuContent: [

            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreVideoDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {

            onClicked: controller.powerOnOrOff()
        }
    }

    component VideoKnob: SuKnob {

        id: knob

        // The knob's caption is its bottom label.
        property alias text: knob.b

        Layout.topMargin: 13
        Layout.preferredWidth: root.knobWidth
        Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
    }

    ConfigSection {

        header: "MONITOR"
        size: 2 * root.sectionWidth

        GridLayout {

            // First column holds the combo box; the remaining columns hold
            // the knobs, so knobs line up vertically across the three rows.
            // Empty trailing cells are filled with a spacer to keep the
            // grid flow.
            columns: 4
            columnSpacing: Style.largeSpacing
            rowSpacing: Style.largeSpacing

            //
            // Row 1: Palette
            //

            SuLabeledComboBox {

                Layout.alignment: Qt.AlignVCenter

                label: "Palette:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth

                model: [
                    "Standard Colors",
                    "RGB",
                    "Black and White",
                    "Paper White",
                    "Green",
                    "Amber",
                    "Sepia"
                ]

                currentIndex: config.MON_PALETTE
                onCurrentIndexChanged: config.MON_PALETTE = currentIndex;
            }

            VideoKnob {

                text: "BRIGHTNESS"
                enabled: root.colorAdjustable
                from: 0
                to: 100
                value: config.MON_BRIGHTNESS
                onMoved: (value) => config.MON_BRIGHTNESS = value
            }

            VideoKnob {

                text: "CONTRAST"
                enabled: root.colorAdjustable
                from: 0
                to: 100
                value: config.MON_CONTRAST
                onMoved: (value) => config.MON_CONTRAST = value
            }

            VideoKnob {

                text: "COLOR"
                enabled: root.colorAdjustable
                from: 0
                to: 100
                value: config.MON_SATURATION
                onMoved: (value) => config.MON_SATURATION = value
            }

            //
            // Row 2: Zoom
            //

            SuLabeledComboBox {

                Layout.alignment: Qt.AlignVCenter

                label: "Zoom:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth

                // Tags match MON_ZOOM's raw values 1:1 (0 = Custom, i.e.
                // the H/V Zoom knobs below apply; 1..3 = a fixed preset,
                // same as VideoSettings.swift's zoomAction/refresh).
                model: ["Custom", "Narrow", "Wide", "Extreme"]
                currentIndex: config.MON_ZOOM
                onCurrentIndexChanged: config.MON_ZOOM = currentIndex
            }

            VideoKnob {

                text: "H ZOOM"
                enabled: config.MON_ZOOM === 0
                from: 0
                to: 200
                value: config.MON_HZOOM
                onMoved: (value) => config.MON_HZOOM = value
            }

            VideoKnob {

                text: "V ZOOM"
                enabled: config.MON_ZOOM === 0
                from: 0
                to: 200
                value: config.MON_VZOOM
                onMoved: (value) => config.MON_VZOOM = value
            }

            Item { }

            //
            // Row 3: Center
            //

            SuLabeledComboBox {

                Layout.alignment: Qt.AlignVCenter

                label: "Center:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth

                // Tags match MON_CENTER's raw values 1:1 (0 = Custom, i.e.
                // the H/V Center knobs below apply; 1 = Automatic/AutoShift,
                // same as VideoSettings.swift's centerAction/refresh).
                model: ["Custom", "Automatic"]
                currentIndex: config.MON_CENTER
                onCurrentIndexChanged: config.MON_CENTER = currentIndex
            }

            VideoKnob {

                text: "H CENTER"
                enabled: config.MON_CENTER === 0
                from: 0
                to: 1000
                value: config.MON_HCENTER
                onMoved: (value) => config.MON_HCENTER = value
            }

            VideoKnob {

                text: "V CENTER"
                enabled: config.MON_CENTER === 0
                from: 0
                to: 1000
                value: config.MON_VCENTER
                onMoved: (value) => config.MON_VCENTER = value
            }

            Item { }
        }
    }

    ConfigSection {

        header: "EFFECTS"
        size: 2 * root.sectionWidth

        GridLayout {

            columns: 4
            columnSpacing: Style.largeSpacing
            rowSpacing: Style.largeSpacing

            //
            // Row 1: Flicker fixer
            //

            SuLabeledComboBox {

                Layout.alignment: Qt.AlignVCenter

                label: "Flicker fixer:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth

                model: ["Disabled", "Enabled"]
                currentIndex: config.MON_FLICKER_FIXER ? 1 : 0
                onCurrentIndexChanged: config.MON_FLICKER_FIXER = currentIndex === 1
            }

            VideoKnob {

                text: "JITTER"
                enabled: !config.MON_FLICKER_FIXER
                from: 0
                to: 1000
                value: config.MON_FLICKER_JITTER
                onMoved: (value) => config.MON_FLICKER_JITTER = value
            }

            Item { }
            Item { }

            //
            // Row 2: Off state
            //

            SuLabeledComboBox {

                Layout.alignment: Qt.AlignVCenter

                label: "Off state:"
                labelWidth: root.labelWidth
                controlWidth: root.comboWidth

                model: ["Black", "White noise"]
                currentIndex: config.VID_WHITE_NOISE ? 1 : 0
                onCurrentIndexChanged: config.VID_WHITE_NOISE = currentIndex === 1
            }

            Item { }
            Item { }
            Item { }
        }
    }
}
