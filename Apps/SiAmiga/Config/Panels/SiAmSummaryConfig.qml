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

// Port of vAmiga's own GUI/Settings/ViewControllers/SummarySettings.swift.
// Describes the current configuration. The toolbar menu sets up the computer,
// the monitor and the usage profile from the core's presets.
SettingsPage {

    id: root

    readonly property SiAmController controller: SiAmController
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
                    model: ["Amiga 500", "Amiga 1000", "Amiga 2000", "Amiga 500+",
                            "Amiga 600", "Amiga 1200", "Amiga 3000", "Amiga 4000"]
                    PresetItem {
                        required property int index
                        required property string modelData
                        text: modelData
                        current: root.summary.modelPreset === index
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
                    model: ["Default", "Gaming", "Productivity"]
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

    // A headline followed by a bulleted list. Entries are either strings or
    // maps with a 'text' and a 'warning' flag.
    component FeatureList: ColumnLayout {

        id: features

        property string title: ""
        property var items: []

        spacing: 2
        Layout.alignment: Qt.AlignTop

        SuText {
            Layout.bottomMargin: Style.smallSpacing
            text: features.title
            font.bold: true
            font.pixelSize: 18
            color: Palette.primary
        }

        Repeater {

            model: features.items

            RowLayout {

                id: entry

                required property var modelData
                readonly property color color: modelData.warning ? Palette.statusWarning : Palette.primary

                spacing: Style.smallSpacing
                Layout.fillWidth: true

                SuText {
                    Layout.alignment: Qt.AlignTop
                    text: "\u2022"
                    color: entry.color
                }
                SuText {
                    Layout.fillWidth: true
                    text: typeof entry.modelData === "string" ? entry.modelData : entry.modelData.text
                    color: entry.color
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    Item {

        Layout.fillWidth: true
        implicitHeight: content.implicitHeight

        // Watermark
        Image {
            anchors.fill: parent
            source: Assets.iconUrl(Assets.AmigaLogo)
            fillMode: Image.PreserveAspectFit
            opacity: 0.1
        }

        ColumnLayout {

            id: content
            anchors.left: parent.left
            anchors.right: parent.right
            spacing: Style.largeSpacing

            SuText {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: "Choose a computer, a monitor, and a profile from the preset menu.\n"
                    + "Customize the configuration in the sub panels."
                color: Palette.secondary
            }

            GridLayout {

                Layout.fillWidth: true
                columns: 2
                columnSpacing: Style.largeSpacing
                rowSpacing: Style.largeSpacing
                uniformCellWidths: true

                Image {
                    Layout.alignment: Qt.AlignCenter
                    Layout.preferredWidth: 220
                    Layout.preferredHeight: 220
                    source: Assets.iconUrl(Assets.AmigaMonitor)
                    fillMode: Image.PreserveAspectFit
                    mipmap: true
                }

                FeatureList {
                    Layout.fillWidth: true
                    title: root.summary.title ?? ""
                    items: root.summary.features ?? []
                }

                FeatureList {
                    Layout.fillWidth: true
                    title: "Monitor"
                    items: root.summary.monitor ?? []
                }

                FeatureList {
                    Layout.fillWidth: true
                    title: "Profile"
                    items: root.summary.profile ?? []
                }
            }
        }
    }
}
