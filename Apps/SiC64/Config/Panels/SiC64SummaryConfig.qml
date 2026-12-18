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

// Port of VirtualC64's own GUI/Settings/ViewControllers/SummarySettings.swift.
// Describes the current configuration. The toolbar menu sets up the computer,
// the monitor and the usage profile from the core's presets.
SettingsPage {

    id: root

    readonly property C64Controller controller: C64Controller
    readonly property var config: controller.configController
    readonly property var summary: config.summary

    // Presets can only be applied while the machine is off
    readonly property bool locked: controller.isPoweredOn

    // A preset menu entry, checked if it fits the current configuration
    component PresetItem: SuMenuItem {

        property bool current: false

        checkable: true
        checked: current
    }

    toolbar: ConfigToolbar {

        heading: "Summary"

        menuContent: [
            SuMenuItem {
                text: "Standard Settings"
                enabled: !root.locked
                onTriggered: config.setupStandardConfig()
            },
            SuMenuSeparator { },
            SuMenu {
                title: "Computer"
                enabled: !root.locked

                Repeater {
                    model: ["Early C64", "C64", "C64 II"]
                    PresetItem {
                        required property int index
                        required property string modelData
                        text: modelData
                        current: root.summary.model === index
                        onTriggered: {
                            config.setupModel(index)
                            checked = Qt.binding(() => current)
                        }
                    }
                }
            },
            SuMenu {
                title: "Monitor"
                enabled: !root.locked

                Repeater {
                    model: ["TFT", "CRT"]
                    PresetItem {
                        required property int index
                        required property string modelData
                        text: modelData
                        current: root.summary.monitorPreset === index
                        onTriggered: {
                            config.setupMonitor(index)
                            checked = Qt.binding(() => current)
                        }
                    }
                }
            },
            SuMenu {
                title: "Profile"
                enabled: !root.locked

                Repeater {
                    model: ["Default", "Gaming", "Accelerated"]
                    PresetItem {
                        required property int index
                        required property string modelData
                        text: modelData
                        current: root.summary.profilePreset === index
                        onTriggered: {
                            config.setupProfile(index)
                            checked = Qt.binding(() => current)
                        }
                    }
                }
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
    }

    // A bulleted list. Entries are either strings or maps with a 'text' and a
    // 'warning' flag.
    component FeatureList: ColumnLayout {

        id: features

        property var items: []

        spacing: Style.mediumSpacing
        Layout.alignment: Qt.AlignTop

        Repeater {

            model: features.items

            RowLayout {

                id: entry

                required property var modelData
                readonly property color color: modelData.warning ? Palette.statusWarning : Palette.primary

                spacing: Style.smallSpacing
                Layout.fillWidth: true

                SuLabel {
                    Layout.alignment: Qt.AlignTop
                    text: "\u2022"
                    color: entry.color
                }
                SuLabel {
                    Layout.fillWidth: true
                    text: typeof entry.modelData === "string" ? entry.modelData : entry.modelData.text
                    color: entry.color
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    SuText {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        text: "Choose a computer, a monitor, and a profile from the preset menu.\n"
            + "Customize the configuration in the sub panels."
        color: Palette.secondary
    }

    ConfigGrid {

        ConfigSection {

            header: (root.summary.title ?? "").toUpperCase()
            spacerHeight: 0

            Image {

                // Fill the section's width and keep the aspect ratio. The
                // preferred width is zero so that the size of the source image
                // doesn't widen the column.
                Layout.fillWidth: true
                Layout.leftMargin: Style.largeSpacing
                Layout.rightMargin: Style.largeSpacing
                Layout.preferredWidth: 0
                Layout.preferredHeight: sourceSize.width > 0 ? width * sourceSize.height / sourceSize.width : 0
                source: Assets.iconUrl(root.summary.model === 0 ? Assets.C64Model1 :
                                       root.summary.model === 2 ? Assets.C64Model3 : Assets.C64Model2)
                fillMode: Image.PreserveAspectFit
                mipmap: true
            }
        }

        ColumnLayout {

            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            spacing: 0

            ConfigSection {

                header: "FEATURES"
                spacerHeight: 0

                FeatureList {
                    Layout.fillWidth: true
                    items: root.summary.features ?? []
                }
            }
        }

        ColumnLayout {

            Layout.alignment: Qt.AlignTop

            ConfigSection {

                header: "MONITOR"
                spacerHeight: 0

                FeatureList {
                    Layout.fillWidth: true
                    items: root.summary.monitor ?? []
                }
            }
        }

        ColumnLayout {

            Layout.alignment: Qt.AlignTop

            ConfigSection {

                header: "PROFILE"
                bottomPadding: 0
                spacerHeight: 0

                FeatureList {
                    Layout.fillWidth: true
                    items: root.summary.profile ?? []
                }
            }
        }
    }
}
