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
import Silicium.Preferences
import Sulfur

SuMenuBar {

    id: root

    readonly property Si2600Controller atari: Si2600Controller
    required property Si2600Window window
    readonly property Si2600ConfigController config: atari.configController

    //
    // Machine menu
    //

    SuMenu {
        title: qsTr("Machine")

        SuMenuItem { action: window.actions.showAbout }
        SuMenuSeparator { }
        SuMenuItem {
            action: window.actions.config
            text: qsTr("Settings...")
        }
        SuMenuItem {
            action: window.actions.saveWorkspace
            text: qsTr("Save")
        }
        SuMenuItem { action: window.actions.saveAs }

        SuMenu {
            title: qsTr("Inspector")

            SuMenuItem { action: window.actions.openCPUInspector }
            SuMenuItem { action: window.actions.openMemoryInspector }
            SuMenuItem { action: window.actions.openPIAInspector }
            SuMenuItem { action: window.actions.openTIAInspector }
            SuMenuItem { action: window.actions.openAudioInspector }
            SuMenuItem { action: window.actions.openEventsInspector }
            SuMenuSeparator { }
            SuMenuItem { action: window.actions.openLogicAnalyzer }
            SuMenuItem { action: window.actions.openXRayInspector }
        }

        SuMenuSeparator { }
        SuMenuItem { action: window.actions.retroShell }
        SuMenuItem { action: window.actions.logger }
        SuMenuSeparator { }
        SuMenuItem { action: window.actions.quit }
    }

    //
    // Edit menu
    //

    SuMenu {
        title: qsTr("&Edit")

        SuMenuItem { action: window.actions.captureOrReleaseMouse }
        SuMenuSeparator { }
        SuMenuItem { action: window.actions.pause }
        SuMenuItem { action: window.actions.hardReset }
        SuMenuItem { action: window.actions.softReset }
        SuMenuItem { action: window.actions.power }
        SuMenuItem { action: window.actions.brk }
        SuMenuSeparator { }
        SuMenuItem { action: window.actions.stepOver }
        SuMenuItem { action: window.actions.stepInto }
        SuMenuItem { action: window.actions.finishLine }
        SuMenuItem { action: window.actions.finishFrame }
        SuMenuSeparator { }
        SuMenuItem { action: window.actions.toggleWarp }
        SuMenuSeparator { }
        SuMenuItem { action: window.actions.saveSnapshot }
        SuMenuItem { action: window.actions.loadSnapshot }
        SuMenuItem { action: window.actions.browseSnapshots }
    }

    //
    // View menu
    //

    SuMenu {
        title: qsTr("&View")

        SuMenuItem {
            action: window.actions.toggleCommandBar
            onTriggered: window.showToolbarHint()
        }
        SuMenuItem { action: window.actions.toggleStatusBar }
        SuMenuSeparator { }
        SuMenuItem {
            text: qsTr("Adjust window size")
            enabled: window.visibility === Window.Windowed
            onTriggered: window.adjustWindowSize()
        }
    }

    //
    // Console menu
    //

    SuMenu {
        title: qsTr("&Console")

        SuMenuItem { action: window.actions.pressSelect }
        SuMenuItem { action: window.actions.pressReset }
        SuMenuSeparator { }
        SuMenuItem { action: window.actions.toggleColor }
        SuMenuItem { action: window.actions.toggleDifficultyA }
        SuMenuItem { action: window.actions.toggleDifficultyB }
    }

    //
    // Cartridge menu
    //

    SuMenu {
        title: qsTr("Car&tridge")

        SuMenuItem { action: window.actions.attachCartridge }

        SuMenu {

            id: recentMenu
            title: qsTr("Attach Recent")
            enabled: atari.media.recentCartridges.length > 0

            Instantiator {
                model: atari.media.recentCartridges
                delegate: SuMenuItem {

                    required property string modelData
                    required property int index

                    text: decodeURIComponent(modelData.substring(modelData.lastIndexOf("/") + 1))
                    onTriggered: window.actions.attachRecentCartridgeAction(index)
                }
                onObjectAdded: (index, object) => recentMenu.insertDynamicItem(index, object)
                onObjectRemoved: (index, object) => recentMenu.removeItem(object)
            }

            SuMenuSeparator { }
            SuMenuItem {
                text: qsTr("Clear Menu")
                onTriggered: atari.media.clearRecentlyAttachedCartridges()
            }
        }
        SiMediaMenu {
            title: qsTr("Included Cartridges")
            files: atari.media.includedCartridges
            readOnly: atari.readOnly
            onSelected: (url) => atari.media.attachCartridge(url)
            onAdd: window.actions.addIncludedCartridgesAction()
            onBrowse: atari.media.browseIncludedMedia()
        }

        SuMenuSeparator { }
        SuMenuItem { action: window.actions.detachCartridge }
    }

    //
    // Controllers menu
    //

    component PortMenu: SuMenu {

        id: portMenu

        required property int port

        readonly property bool automatic: port === 0 ? config.PORT_AUTO_DETECT0 : config.PORT_AUTO_DETECT1
        readonly property int device: port === 0 ? config.PORT_DEVICE0 : config.PORT_DEVICE1

        function select(value) {

            if (port === 0) {
                config.PORT_AUTO_DETECT0 = false
                config.PORT_DEVICE0 = value
            } else {
                config.PORT_AUTO_DETECT1 = false
                config.PORT_DEVICE1 = value
            }
        }

        SuMenuItem {
            text: qsTr("Match the Game")
            checkable: true
            checked: portMenu.automatic
            onTriggered: {
                if (portMenu.port === 0) config.PORT_AUTO_DETECT0 = checked
                else config.PORT_AUTO_DETECT1 = checked
            }
        }
        SuMenuSeparator { }
        SuMenuItem { text: qsTr("None"); checkable: true; checked: portMenu.device === 0; onTriggered: portMenu.select(0) }
        SuMenuItem { text: qsTr("Joystick"); checkable: true; checked: portMenu.device === 1; onTriggered: portMenu.select(1) }
        SuMenuItem { text: qsTr("Paddles"); checkable: true; checked: portMenu.device === 2; onTriggered: portMenu.select(2) }
        SuMenuItem { text: qsTr("Keypad"); checkable: true; checked: portMenu.device === 3; onTriggered: portMenu.select(3) }
    }

    SuMenu {
        title: qsTr("Contr&ollers")

        PortMenu { title: qsTr("Control Port 1"); port: 0 }
        PortMenu { title: qsTr("Control Port 2"); port: 1 }
        SuMenuSeparator { }
        SuMenuItem {
            text: qsTr("Auto-fire")
            checkable: true
            checked: config.AUTOFIRE
            onTriggered: config.AUTOFIRE = checked
        }
    }
}
