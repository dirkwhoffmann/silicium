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

Item {

    id: root

    readonly property SiC64Controller c64: SiC64Controller
    readonly property SiC64InfoController info: c64.info
    readonly property SiC64ConfigController config: c64.configController
    readonly property SiC64ActivityController activity: c64.activityController
    readonly property SiC64KeyboardController keyboard: c64.keyboardController

    // Status icons
    readonly property string ledRed:    "qrc:/images/led-round-red.png"
    readonly property string ledGreen:  "qrc:/images/led-round-green.png"
    readonly property string ledGray:   "qrc:/images/led-round-gray.png"
    readonly property string disk525:   "qrc:/icons/disk-525.png"
    readonly property string disk525wp: "qrc:/icons/disk-525-wp.png"

    readonly property url redIcon8:   info.redLED8 ? ledRed : ledGray
    readonly property url greenIcon8: info.greenLED8 ? ledGreen : ledGray
    readonly property url diskIcon8:  info.hasDisk8 ? (info.hasProtectedDisk8 ? disk525wp : disk525) : ""

    readonly property url redIcon9:   info.redLED9 ? ledRed : ledGray
    readonly property url greenIcon9: info.greenLED9 ? ledGreen : ledGray
    readonly property url diskIcon9:  info.hasDisk9 ? (info.hasProtectedDisk9 ? disk525wp : disk525) : ""

    //
    // Tape / cartridge icons, computed from the info controller's media
    // state -- shown only while the media is inserted / attached.
    //

    readonly property url tapeIcon: info.hasTape ? "qrc:/icons/tape.png" : ""
    readonly property url crtIcon:  info.hasCrt ? "qrc:/icons/cartridge.png" : ""

    //
    // Floppy observer
    //

    component LED: ToolButton {

        implicitHeight: 22
        implicitWidth: 22
        padding: 0
        icon.width: 16
        icon.height: 16
        background: Rectangle { color: "transparent" }
    }

    component FloppyObserver: Control {

        id: root

        required property url redIcon
        required property url greenIcon
        required property url diskIcon
        required property int track
        required property bool spinning

        implicitWidth: layout.implicitWidth
        implicitHeight: layout.implicitHeight

        RowLayout {

            id: layout

            Layout.alignment: Qt.AlignVCenter
            spacing: Style.smallSpacing

            Row {

                spacing: 0

                LED {

                    padding: 0
                    icon.source: redIcon ? redIcon : ""
                }

                LED {

                    padding: 0
                    icon.source: greenIcon ? greenIcon : ""
                }
            }

            SuText {

                text: track ? track : ""
                font.pixelSize: Style.small
                Layout.preferredWidth: 20
                horizontalAlignment: Text.AlignHCenter
                color: Palette.tertiary
                DebugRect{}
            }

            StatusImage {

                visible: diskIcon !== ""
                icon.source: diskIcon ? diskIcon : ""
            }

            SuBusyIndicator {

                implicitHeight: 22
                implicitWidth: 22
                padding: 3
                running: root.spinning
            }
        }
    }

    //
    // Tape observer
    //

    component TapeObserver: Control {

        id: root

        required property string counter
        required property url icon
        required property bool busy

        implicitWidth: layout.implicitWidth
        implicitHeight: layout.implicitHeight

        RowLayout {

            id: layout

            Layout.alignment: Qt.AlignVCenter
            spacing: Style.smallSpacing

            SuText {

                text: counter
                font.pixelSize: Style.tiny
                color: Palette.secondary
            }

            StatusImage {

                visible: root.icon !== ""
                icon.source: root.icon
            }

            SuBusyIndicator {

                implicitHeight: 22
                implicitWidth: 22
                padding: 3
                running: busy
            }
        }
    }

    //
    // Cartridge observer
    //

    component CartridgeObserver: Control {

        id: root

        required property url icon

        implicitWidth: layout.implicitWidth
        implicitHeight: layout.implicitHeight

        RowLayout {

            id: layout

            Layout.alignment: Qt.AlignVCenter
            spacing: Style.smallSpacing

            StatusImage {

                visible: root.icon !== ""
                icon.source: root.icon
            }
        }
    }

    //
    // Main
    //

    implicitHeight: 26

    RowLayout {

        anchors.fill: parent
        Layout.alignment: Qt.AlignVCenter

        HSpacer {
            size: Style.smallSpacing
        }

        //
        // Status of the running job
        //

        RowLayout {

            visible: root.c64.status !== ""
            Layout.fillWidth: true

            SuLabel {

                Layout.fillWidth: true
                size: Size.small
                elide: Text.ElideRight
                text: root.c64.status
            }
        }

        //
        // Peripherals and icons, while there is no status to show
        //

        RowLayout {

            visible: root.c64.status === ""
            Layout.fillWidth: true

            //
            // Peripherals
            //

            FloppyObserver {

                visible: config.DRIVE8_CONNECTED
                redIcon: root.redIcon8
                greenIcon: root.greenIcon8
                diskIcon: root.diskIcon8
                track: info.track8 ?? 0
                spinning: root.c64.isRunning && info.spinning8
            }

            HSpacer {
                size: Style.mediumSpacing
            }

            FloppyObserver {

                visible: config.DRIVE9_CONNECTED
                redIcon: root.redIcon9
                greenIcon: root.greenIcon9
                diskIcon: root.diskIcon9
                track: info.track9 ?? 0
                spinning: root.c64.isRunning && info.spinning9
            }

            HSpacer {
                size: Style.mediumSpacing
            }

            TapeObserver {

                visible: root.config.DAT_CONNECT && root.info.hasTape
                counter: info.tapeCounter
                icon: root.tapeIcon
                busy: info.tapeSpinning
            }

            HSpacer {
            }

            CartridgeObserver {

                visible: root.info.hasCrt
                icon: root.crtIcon
            }

            HSpacer {
            }

            //
            // Icons
            //

            StatusImage {
                visible: keyboard.commodore
                icon.source: "qrc:/icons/chicken-lips.svg"
            }
            StatusIcon {
                visible: info.jammed
                symbol: "back_hand"
            }

            StatusIcon {
                visible: info.tracking
                symbol: "bug_report"
            }
            StatusIcon {
                visible: info.mute
                symbol: "volume_off"
            }

            HSpacer {
            }
        }

        //
        // Activity
        //

        Speedometer {

            visible: !root.c64.isPaused

            mhz: root.activity.machineMhz
            fps: root.activity.machineFps
            hostLoad: root.activity.hostLoad
            hostFps: root.activity.hostFps
            audioFill: root.activity.audioFill
            mhzString: root.activity.machineMhzString
            fpsString: root.activity.machineFpsString
            hostLoadString: root.activity.hostLoadString
            hostFpsString: root.activity.hostFpsString
            audioFillString: root.activity.audioFillString
            maxMhz: 2.0

            // In AUTO mode the hourglass reflects whether the emulator is
            // currently warping; otherwise the warp on/off icon mirrors the
            // fixed NEVER / ALWAYS setting. Clicking cycles the warp mode
            // (AUTO -> NEVER -> ALWAYS -> AUTO).
            warpIcon: root.config.C64_WARP_MODE === 0 // 0 = Warp.AUTO
                ? (root.info.warping ? "qrc:/icons/hourglass-90.png" : "qrc:/icons/hourglass.png")
                : (root.info.warping ? "qrc:/icons/warp-on.png" : "qrc:/icons/warp-off.png")
            onWarpClicked: root.c64.toggleWarp()

            speed: root.config.C64_SPEED_BOOST
            onSpeedMoved: (value) => root.config.C64_SPEED_BOOST = value
        }

        // Tells what happened (in place of the speedometer)
        SuLabel {

            visible: root.c64.isPaused && root.c64.infoMessage !== ""
            size: Size.small
            text: root.c64.infoMessage
        }

        //
        // Server status
        //

        ServerMenu {

            phosphor: root.info.serverStateIcon(root.info.serverState)

            ServerMenuItem {

                label: "RPC Server"
                stateName: root.info.serverStateName(root.info.rpcServerState)
                led: root.info.serverStateLed(root.info.rpcServerState)
                onToggled: root.config.SRV_RPC_ENABLE = !root.config.SRV_RPC_ENABLE
            }

            ServerMenuItem {

                label: "Remote Shell"
                stateName: root.info.serverStateName(root.info.rshServerState)
                led: root.info.serverStateLed(root.info.rshServerState)
                onToggled: root.config.SRV_RSH_ENABLE = !root.config.SRV_RSH_ENABLE
            }

            ServerMenuItem {

                label: "Prometheus Server"
                stateName: root.info.serverStateName(root.info.promServerState)
                led: root.info.serverStateLed(root.info.promServerState)
                onToggled: root.config.SRV_PROM_ENABLE = !root.config.SRV_PROM_ENABLE
            }

            ServerMenuItem {

                label: "MCP Server"
                stateName: root.info.serverStateName(root.info.mcpServerState)
                led: root.info.serverStateLed(root.info.mcpServerState)
                onToggled: root.config.SRV_MCP_ENABLE = !root.config.SRV_MCP_ENABLE
            }
        }

        HSpacer {
            size: Style.smallSpacing
        }
    }
}