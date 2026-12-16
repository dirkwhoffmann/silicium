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

SettingsPage {

    id: root

    readonly property AtariController controller: AtariController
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
                title: "Console"
                enabled: !root.locked

                Repeater {
                    model: ["NTSC", "PAL", "SECAM"]
                    PresetItem {
                        required property int index
                        required property string modelData
                        text: modelData
                        current: root.summary.revision === index
                        onTriggered: {
                            config.setupConsole(index)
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
                    model: ["Default", "Gaming"]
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

        ColumnLayout {

            id: content
            anchors.left: parent.left
            anchors.right: parent.right
            spacing: Style.largeSpacing

            GridLayout {

                Layout.fillWidth: true
                columns: 2
                columnSpacing: Style.largeSpacing
                rowSpacing: Style.largeSpacing
                uniformCellWidths: true

                ColumnLayout {

                    SuText {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: "Choose a console, a monitor, and a profile from the preset menu.\n"
                            + "Customize the configuration in the sub panels."
                        color: Palette.secondary
                    }

                    Image {
                        Layout.alignment: Qt.AlignCenter
                        Layout.preferredWidth: 280
                        Layout.preferredHeight: 180
                        source: Assets.iconUrl(Assets.AtariConsole)
                        fillMode: Image.PreserveAspectFit
                        mipmap: true
                    }

                    VSpacer { }
                }

                ColumnLayout {

                    Layout.fillWidth: true

                    ConfigSection {

                        header: "ATARI 2600"
                        // size: root.sectionWidth

                        FeatureList {
                            Layout.fillWidth: true
                            title: "Atari 2600"
                            items: root.summary.features ?? []
                        }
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
}
