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

//
// The icon toolbar of the emulator window, handed to the chrome (see Si2600Chrome)
//

Item {

    id: root

    readonly property Si2600Controller atari: Si2600Controller

    // The owning window supplies its single "actions" property (see
    // Si2600Window), which the toolbar buttons drive via window.actions.reset,
    // window.actions.pause, window.actions.config, etc.
    required property Si2600Window window

    // As tall as the row of buttons wants to be, so that the strip this is
    // handed to can take its own height from it.
    implicitHeight: row.implicitHeight

    RowLayout {

        id: row

        anchors.fill: parent
        spacing: Style.toolbarSpacing

        SuBarButton {

            action: root.window.actions.config
            phosphor: "gear"
        }

        SuBarGroup {

            SuBarButton {

                id: inspectButton
                phosphor: "magnifying-glass"
                text: qsTr("Inspector")
                onClicked: inspectMenu.open()

                SuMenu {

                    id: inspectMenu
                    y: inspectButton.height

                    SuMenuItem {
                        action: root.window.actions.openCPUInspector
                    }
                    SuMenuItem {
                        action: root.window.actions.openMemoryInspector
                    }
                    SuMenuItem {
                        action: root.window.actions.openPIAInspector
                    }
                    SuMenuItem {
                        action: root.window.actions.openTIAInspector
                    }
                    SuMenuItem {
                        action: root.window.actions.openAudioInspector
                    }
                    SuMenuItem {
                        action: root.window.actions.openEventsInspector
                    }
                    SuMenuSeparator { }
                    SuMenuItem {
                        action: root.window.actions.openLogicAnalyzer
                    }
                    SuMenuItem {
                        action: root.window.actions.openXRayInspector
                    }
                }
            }

            SuBarButton {

                action: root.window.actions.retroShell
                phosphor: "terminal-window"
                checkable: true
                checked: root.atari.retroShell
            }

            SuBarButton {

                action: root.window.actions.logger
                phosphor: "clipboard"
                checkable: true
                checked: root.window.actions.logger.isOpen
            }
        }

        HSpacer {}

        SuBarGroup {

            SuBarButton {
                phosphor: "folder-open"
                action: root.window.actions.attachCartridge
            }

            SuBarButton {
                phosphor: "database"
                action: root.window.actions.saveWorkspace
            }

            SuBarButton {
                phosphor: "download-simple"
                action: root.window.actions.saveSnapshot
            }

            SuBarButton {
                phosphor: "upload-simple"
                action: root.window.actions.loadSnapshot
            }
        }

        HSpacer {}

        SuBarGroup {

            SuBarMenu {

                id: port0Selector
                port: "Control Port 1"
                deviceModel: AppController.inputManager.deviceList
                currentIndex: AppController.inputManager.port0
                onDeviceSelected: (index) => AppController.inputManager.port0 = index
            }

            SuBarMenu {

                id: port1Selector
                port: "Control Port 2"
                deviceModel: AppController.inputManager.deviceList
                currentIndex: AppController.inputManager.port1
                onDeviceSelected: (index) => AppController.inputManager.port1 = index
            }
        }

        HSpacer {}

        SuBarGroup {

            SuBarButton {
                phosphor: "list"
                action: root.window.actions.pressSelect
            }

            SuBarButton {
                phosphor: "flag-checkered"
                action: root.window.actions.pressReset
            }
        }

        HSpacer {}

        SuBarGroup {

            SuBarButton {
                visible: Preferences.developerMode
                phosphor: "bug-beetle"
                action: root.window.actions.debug
                checkable: true
                checked: root.atari.debugPanel
            }

            SuBarButton {
                phosphor: root.atari.isPaused ? "play-circle" : "pause-circle"
                action: root.window.actions.pause
            }

            SuBarButton {
                phosphor: "arrows-clockwise"
                action: root.window.actions.reset
            }

            SuBarButton {
                phosphor: "power"
                action: root.window.actions.power
            }
        }

        ModelButton {

            models: root.atari.models
            currentIndex: menuOpen ? root.atari.configController.model ?? -1 : -1
            poweredOn: root.atari.isPoweredOn
            onSelected: (index) => root.atari.powerOnModel(index)
        }
    }
}
