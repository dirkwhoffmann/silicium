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

SiWindow {

    id: root

    // Page indices. Must match the order of the sidebar model and the
    // StackLayout children below. SiC64ConfigWindow has no Compatibility
    // page (the C64 core has no counterpart), so this has one more than
    // that -- otherwise the same, and in the same order as vAmiga's own
    // SidebarViewController.swift (Summary/Roms/Hardware/Memory/Peripherals/
    // Performance/Compatibility/Audio/Video/Server).
    enum Page {
        Summary,
        Roms,
        Hardware,
        Memory,
        Devices,
        Performance,
        Compatibility,
        Audio,
        Video,
        Shader,
        Server
    }

    readonly property SiAmController controller: SiAmController
    readonly property var config: controller.configController
    readonly property var cc: controller.configController
    property int currentIndex: 0

    titleText: "Configurator"
    visible: false
    width: 860
    height: 440 + titleBarInset

    // Brings the window to the front, optionally switching to a specific page
    function showPage(page) {

        currentIndex = page
        sidebar.currentIndex = page
        show()
        raise()
        requestActivate()
    }

    Connections {

        target: cc

        function onShowError(title, text) {

            errorDialog.titleText = title
            errorDialog.bodyText = text
            errorDialog.buttons = Dialog.Ok
            errorDialog.open()
        }
    }

    SuUserDialog {

        id: errorDialog
        sound: true
    }

    RowLayout {

        anchors.fill: parent
        spacing: 0

        //
        // Sidebar
        //

        Frame {

            Layout.preferredWidth: 180
            Layout.fillHeight: true
            Layout.topMargin: Style.mediumSpacing
            Layout.bottomMargin: Style.mediumSpacing
            Layout.leftMargin: Style.mediumSpacing
            Layout.rightMargin: 0

            background: Rectangle {
                color: Palette.surface
                radius: Style.borderRadius
            }

            ListView {

                id: sidebar
                anchors.fill: parent
                clip: true
                currentIndex: 0

                model: [

                    {name: "Summary", symbol: "auto_fix_high"},
                    {name: "Roms", symbol: "memory_alt"},
                    {name: "Hardware", symbol: "developer_board"},
                    {name: "Memory", symbol: "stacks"},
                    {name: "Devices", symbol: "flowchart"},
                    {name: "Performance", symbol: "sprint"},
                    {name: "Compatibility", symbol: "tune"},
                    {name: "Audio", symbol: "music_note_2"},
                    {name: "Video", symbol: "monitor"},
                    {name: "Shader", symbol: "blur_on"},
                    {name: "Server", symbol: "nest_remote_comfort_sensor"},
                ]

                delegate: ItemDelegate {

                    required property int index
                    required property string name
                    required property string symbol

                    id: category
                    width: parent?.width ?? 0
                    text: name
                    highlighted: ListView.isCurrentItem

                    background: Rectangle {

                        color: highlighted ? Palette.accent : "transparent"
                        radius: highlighted || hovered ? Style.borderRadius : 0
                    }

                    contentItem: RowLayout {

                        spacing: Style.mediumSpacing

                        SuText {
                            Layout.alignment: Qt.AlignVCenter
                            text: symbol
                            font.family: Fonts.symbols
                            font.pixelSize: Style.iconMedium
                            color: highlighted ? Palette.accentText : Palette.accent
                        }

                        SuText {
                            Layout.alignment: Qt.AlignVCenter
                            Layout.fillWidth: true
                            text: name
                            color: highlighted ? Palette.accentText : Palette.primary
                        }
                    }

                    onClicked: {
                        sidebar.currentIndex = index
                        root.currentIndex = index
                    }
                }
            }
        }

        StackLayout {

            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: 0
            Layout.rightMargin: 0
            Layout.topMargin: 0
            Layout.bottomMargin: 0
            currentIndex: root.currentIndex

            SiAmSummaryConfig {
            }

            SiAmRomConfig {
            }

            SiAmHardwareConfig {
            }

            SiAmMemoryConfig {
            }

            SiAmDevicesConfig {
            }

            SiAmPerformanceConfig {
            }

            SiAmCompatibilityConfig {
            }

            SiAmAudioConfig {
            }

            SiAmVideoConfig {
            }

            SiAmShaderConfig {
            }

            SiAmServerConfig {
            }
        }
    }
}
