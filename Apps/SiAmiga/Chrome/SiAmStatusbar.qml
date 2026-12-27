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

    readonly property SiAmController amiga: SiAmController
    readonly property SiAmConfigController config: amiga.configController
    readonly property SiAmActivityController activity: amiga.activityController
    readonly property SiAmInfoController info: amiga.info

    // Status icons
    readonly property string ledRed:   "qrc:/images/led-red.png"
    readonly property string ledGreen: "qrc:/images/led-green.png"
    readonly property string ledGray:  "qrc:/images/led-gray.png"
    readonly property string ledBlack: "qrc:/images/led-black.png"
    readonly property string disk35:   "qrc:/icons/disk-35.png"
    readonly property string disk35wp: "qrc:/icons/disk-35-wp.png"
    readonly property string hardDisk: "qrc:/icons/hd.png"
    readonly property string disc:     "qrc:/icons/disc.png"

    /* Drive state comes from the info controller, which the core tells when
     * something moves (Msg::DRIVE_MOTOR and friends) and which samples the
     * machine the way it is safe to: a snapshot taken by the emulator thread,
     * not a reading made on this one (see SiAmInfoController::grab).
     *
     * Each of these is a NOTIFY-backed property per drive, named rather than
     * indexed, so the switch is what registers the binding on the one drive
     * that matters -- the same reason the 'visible' switch below spells out
     * DF0_CONNECTED..DF3_CONNECTED.
     */
    function spinning(nr) {

        switch (nr) {
            case 0: return info.spinning0
            case 1: return info.spinning1
            case 2: return info.spinning2
            case 3: return info.spinning3
        }
        return false
    }

    function writing(nr) {

        switch (nr) {
            case 0: return info.writing0
            case 1: return info.writing1
            case 2: return info.writing2
            case 3: return info.writing3
        }
        return false
    }

    function hasDisk(nr) {

        switch (nr) {
            case 0: return info.hasDisk0
            case 1: return info.hasDisk1
            case 2: return info.hasDisk2
            case 3: return info.hasDisk3
        }
        return false
    }

    function diskProtected(nr) {

        switch (nr) {
            case 0: return info.hasProtectedDisk0
            case 1: return info.hasProtectedDisk1
            case 2: return info.hasProtectedDisk2
            case 3: return info.hasProtectedDisk3
        }
        return false
    }

    function track(nr) {

        switch (nr) {
            case 0: return info.track0
            case 1: return info.track1
            case 2: return info.track2
            case 3: return info.track3
        }
        return 0
    }

    /* Which drives are there. DF0_CONNECTED..DF3_CONNECTED are named rather
     * than indexed for the same reason the getters above are: reading
     * driveConnected(nr) as a Q_INVOKABLE would not register as a binding
     * dependency, so 'visible' would go stale (see SiAmConfigController.h).
     */
    function connected(nr) {

        switch (nr) {
            case 0: return config.DF0_CONNECTED
            case 1: return config.DF1_CONNECTED
            case 2: return config.DF2_CONNECTED
            case 3: return config.DF3_CONNECTED
        }
        return false
    }

    // One LED per drive: red on write, green while the motor runs, else gray
    function ledIcon(nr)   { return writing(nr) ? ledRed : spinning(nr) ? ledGreen : ledGray }
    function diskIcon(nr)  { return hasDisk(nr) ? (diskProtected(nr) ? disk35wp : disk35) : "" }

    /* The same again for the hard drives. A hard drive has no motor, and the
     * number beside its LED is the cylinder the head sits on rather than a
     * track (see HardDriveState).
     */
    function hdConnected(nr) {

        switch (nr) {
            case 0: return info.hdConnected0
            case 1: return info.hdConnected1
            case 2: return info.hdConnected2
            case 3: return info.hdConnected3
        }
        return false
    }

    function hdReading(nr) {

        switch (nr) {
            case 0: return info.hdReading0
            case 1: return info.hdReading1
            case 2: return info.hdReading2
            case 3: return info.hdReading3
        }
        return false
    }

    function hdWriting(nr) {

        switch (nr) {
            case 0: return info.hdWriting0
            case 1: return info.hdWriting1
            case 2: return info.hdWriting2
            case 3: return info.hdWriting3
        }
        return false
    }

    function hdCylinder(nr) {

        switch (nr) {
            case 0: return info.hdCylinder0
            case 1: return info.hdCylinder1
            case 2: return info.hdCylinder2
            case 3: return info.hdCylinder3
        }
        return 0
    }

    function hdHasDisk(nr) {

        switch (nr) {
            case 0: return info.hdHasDisk0
            case 1: return info.hdHasDisk1
            case 2: return info.hdHasDisk2
            case 3: return info.hdHasDisk3
        }
        return false
    }

    // One LED per drive: red on write, green on read, else gray
    function hdLedIcon(nr)   { return hdWriting(nr) ? ledRed : hdReading(nr) ? ledGreen : ledGray }
    function hdIcon(nr)      { return hdHasDisk(nr) ? hardDisk : "" }

    //
    // Floppy observer
    //

    component LED: ToolButton {

        implicitWidth: 28
        implicitHeight: 22
        padding: 0
        icon.width: 24
        icon.height: 20
        background: Rectangle { color: "transparent" }
        opacity: 0.7
    }

    component FloppyObserver: Control {

        id: root

        required property url ledIcon
        required property url diskIcon
        required property int track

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
                    icon.source: ledIcon ? ledIcon : ""
                }
            }

            SuText {

                text: track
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
        }
    }

    //
    // HardDriveObserver
    //

    component HardDriveObserver: Control {

        id: root

        required property url ledIcon
        required property url hdIcon
        required property int cylinder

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
                    icon.source: ledIcon ? ledIcon : ""
                }
            }

            SuText {

                text: cylinder ? cylinder : ""
                font.pixelSize: Style.small
                Layout.preferredWidth: 20
                horizontalAlignment: Text.AlignHCenter
                color: Palette.tertiary
            }

            StatusImage {

                visible: hdIcon !== ""
                icon.source: hdIcon ? hdIcon : ""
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

            visible: root.amiga.status !== ""
            Layout.fillWidth: true

            SuLabel {

                Layout.fillWidth: true
                size: Size.small
                elide: Text.ElideRight
                text: root.amiga.status
            }
        }

        //
        // LEDs / Peripherals
        //

        RowLayout {

            visible: root.amiga.status === ""

            //
            // Power LED
            //

            LED {

                padding: 0
                icon.source: amiga.powerLed === 2 ? ledRed : amiga.powerLed === 1 ? ledBlack : ledGray
            }

            //
            // Floppy drives
            //

            Repeater {

                model: 4

                RowLayout {

                    required property int index

                    visible: root.connected(index)

                    FloppyObserver {

                        ledIcon: root.ledIcon(index)
                        diskIcon: root.diskIcon(index)
                        track: root.track(index)
                    }

                    HSpacer {
                        size: Style.mediumSpacing
                    }
                }
            }

            //
            // Hard drives
            //

            Repeater {

                model: 4

                RowLayout {

                    required property int index

                    visible: root.hdConnected(index)

                    HardDriveObserver {

                        ledIcon: root.hdLedIcon(index)
                        hdIcon: root.hdIcon(index)
                        cylinder: root.hdCylinder(index)
                    }

                    HSpacer {
                        size: Style.mediumSpacing
                    }
                }
            }

            //
            // CD-ROM drive
            //

            // The number is the track being read or played
            HardDriveObserver {

                visible: root.info.cdConnected
                ledIcon: root.info.cdLed ? root.ledGreen : root.ledGray
                hdIcon: root.info.cdHasDisc ? root.disc : ""
                cylinder: root.info.cdTrack
            }

            //
            // Icons
            //

            StatusIcon {
                visible: info.halt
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
        }

        HSpacer {
        }

        //
        // Activity
        //

        Speedometer {

            visible: !root.amiga.isPaused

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
            maxMhz: 2.0 * 7.0 * root.activity.overclocking
            warpIcon: root.config.AMIGA_WARP_MODE === 0
                ? (root.amiga.warping ? "qrc:/icons/hourglass-90.png" : "qrc:/icons/hourglass.png")
                : (root.amiga.warping ? "qrc:/icons/warp-on.png" : "qrc:/icons/warp-off.png")
            onWarpClicked: root.amiga.toggleWarp()

            speed: root.config.AMIGA_SPEED_BOOST
            onSpeedMoved: (value) => root.config.AMIGA_SPEED_BOOST = value
        }

        // Tells what happened (in place of the speedometer)
        SuLabel {

            visible: root.amiga.isPaused && root.amiga.infoMessage !== ""
            size: Size.small
            text: root.amiga.infoMessage
        }

        //
        // Server status
        //

        ServerMenu {

            phosphor: root.info.serverStateIcon(root.info.serverState)

            ServerMenuItem {

                label: "Remote Shell"
                stateName: root.info.serverStateName(root.info.rshServerState)
                led: root.info.serverStateLed(root.info.rshServerState)
                onToggled: root.config.SRV_RSH_ENABLE = !root.config.SRV_RSH_ENABLE
            }

            ServerMenuItem {

                label: "RPC Server"
                stateName: root.info.serverStateName(root.info.rpcServerState)
                led: root.info.serverStateLed(root.info.rpcServerState)
                onToggled: root.config.SRV_RPC_ENABLE = !root.config.SRV_RPC_ENABLE
            }

            ServerMenuItem {

                label: "Prometheus Server"
                stateName: root.info.serverStateName(root.info.promServerState)
                led: root.info.serverStateLed(root.info.promServerState)
                onToggled: root.config.SRV_PROM_ENABLE = !root.config.SRV_PROM_ENABLE
            }

            ServerMenuItem {

                label: "Serial Port Server"
                stateName: root.info.serverStateName(root.info.serServerState)
                led: root.info.serverStateLed(root.info.serServerState)
                onToggled: root.config.SRV_SER_ENABLE = !root.config.SRV_SER_ENABLE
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
