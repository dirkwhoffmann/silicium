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

    readonly property Si2600Controller atari: Si2600Controller
    readonly property Si2600InfoController info: atari.info
    readonly property Si2600ConfigController config: atari.configController
    readonly property Si2600ActivityController activity: atari.activityController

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
        // Cartridge and TV standard
        //

        StatusImage {

            visible: root.atari.media.cartridgeAttached
            icon.source: Assets.iconUrl(Assets.Cartridge)
        }

        SuLabel {

            size: Size.small
            color: Palette.secondary
            text: root.atari.media.cartridgeAttached ? root.atari.media.typeName : qsTr("No cartridge")
        }

        HSpacer {
            size: Style.mediumSpacing
        }

        SuLabel {

            size: Size.small
            color: Palette.secondary
            text: info.videoStandard
        }

        HSpacer {
        }

        //
        // Icons
        //

        StatusIcon {
            visible: info.blackWhite
            symbol: "filter_b_and_w"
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

        //
        // Activity
        //

        Speedometer {

            visible: !root.atari.isPaused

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
            warpIcon: root.info.warping ? "qrc:/icons/warp-on.png" : "qrc:/icons/warp-off.png"
            onWarpClicked: root.atari.toggleWarp()

            speed: root.config.ATARI_SPEED_BOOST
            onSpeedMoved: (value) => root.config.ATARI_SPEED_BOOST = value
        }

        // Tells what happened (in place of the speedometer)
        SuLabel {

            visible: root.atari.isPaused && root.atari.infoMessage !== ""
            size: Size.small
            text: root.atari.infoMessage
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