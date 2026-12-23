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

// Port of SiC64ServerConfig.qml for vAmiga's own remote-server set: RSH,
// RPC, Prometheus and MCP, plus SerServer (the emulated serial/UART port's
// network bridge -- unique to vAmiga, no C64 counterpart). vAmiga's own DAP
// server slot is a GDB Remote Serial Protocol server instead (GdbServer),
// matching the Core's ServerType{RSH,RPC,GDB,PROM,SER,MCP} set. It is not
// offered in this panel. See SiAmConfigController's SRV_*_ENABLE,
// SRV_*_TRANSPORT, and SRV_*_PORT properties and SiAmInfoController's
// matching *ServerState properties (mirroring SiC64InfoController's
// serverState machinery, now that vAmiga's Core has the same
// Transport-based RemoteServers architecture C64 does).
//
// Each server's transport support matches what it's actually built on
// (TcpTransport for RSH/RPC/GDB/SER, HttpTransport for PROM, all of them for
// MCP -- see RemoteServer::isSupported() in Core/RemoteServers), so the STDIO
// entry is disabled for the other servers the same way SiC64ServerConfig
// disables it for its own TCP-only servers.
SettingsPage {

    id: root

    readonly property SiAmController controller: SiAmController
    readonly property var config: controller.configController
    readonly property var info: controller.info

    readonly property int labelWidth: 100
    readonly property int comboWidth: 220
    readonly property int sectionWidth: 320

    toolbar: ConfigToolbar {

        heading: "Server Settings"
        menuContent: [

            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreServerDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {

            onClicked: controller.powerOnOrOff()
        }
    }

    component Server: GridLayout {

        id: server

        required property string name
        required property string description
        required property int serverState
        property string endPoint

        property alias enable: checkBox.checked
        property alias transport: comboBox.currentIndex
        property alias model: comboBox.model
        property alias port: numberBox.intValue
        property alias isItemEnabled: comboBox.isItemEnabled

        // Forwarded from the port field. Write the port back from here rather
        // than from onPortChanged: 'port' is bound to a config option, and
        // assigning it would destroy that binding (see SuLabeledNumberInput).
        signal portEdited(int value)

        columns: 2
        columnSpacing: Style.mediumSpacing

        //
        // Row 1
        //

        SuLabeledCheckBox {

            id: checkBox
            Layout.alignment: Qt.AlignVCenter
            r: name
            rwidth: 150
        }

        RowLayout {

            SuLabeledComboBox {

                id: comboBox
                controlWidth: 96
                model: [ "STDIO", "TCP", "HTTP" ]
            }

            SuLabeledNumberInput {

                id: numberBox
                Layout.alignment: Qt.AlignVCenter
                l: "Port:"
                controlWidth: 48

                onValueEdited: (value) => server.portEdited(value)
            }

            SuText {

                visible: comboBox.model[comboBox.currentIndex] === "HTTP"
                text: "/ " + endPoint
            }

            HSpacer {}
        }

        //
        // Row 2
        //

        RowLayout {

            Layout.alignment: Qt.AlignTop

            SuSymbolButton {

                Layout.leftMargin: 20
                Layout.fillWidth: false
                Layout.alignment: Qt.AlignVCenter
                phosphor: info.serverStateIcon(serverState)
                font.pixelSize: Style.large
            }

            SuText {

                Layout.fillWidth: false
                Layout.alignment: Qt.AlignVCenter
                text: info.serverStateName(serverState)
                font.bold: true
            }
        }

        TextArea {

            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            Layout.leftMargin: 0
            leftInset: 0
            padding: 0
            readOnly: true
            background: null
            text: description
            color: Palette.secondary
            wrapMode: TextEdit.Wrap
        }
    }

    ConfigSection {

        header: "REMOTE SERVERS"
        size: 2 * root.sectionWidth

        Server {

            name: "RPC Server"
            description: "Enables structured communication with RetroShell using RPC packages. Ideal for automation, scripting, or integrating external tools with the emulator’s internal APIs."
            isItemEnabled: function(itemText, index) {
                return itemText === "TCP";
            }
            serverState: info.rpcServerState

            enable: config.SRV_RPC_ENABLE
            onEnableChanged: config.SRV_RPC_ENABLE = enable
            transport: config.SRV_RPC_TRANSPORT
            onTransportChanged: config.SRV_RPC_TRANSPORT = transport
            port: config.SRV_RPC_PORT
            onPortEdited: (value) => config.SRV_RPC_PORT = value
        }

        VSpacer { size: Style.largeSpacing }

        Server {

            name: "Remote Shell Server"
            description: "Provides TCP access to RetroShell for interactive command execution. Connect easily using Telnet or Netcat to control and monitor the emulator remotely."
            isItemEnabled: function(itemText, index) {
                return itemText === "TCP";
            }
            serverState: info.rshServerState

            enable: config.SRV_RSH_ENABLE
            onEnableChanged: config.SRV_RSH_ENABLE = enable
            transport: config.SRV_RSH_TRANSPORT
            onTransportChanged: config.SRV_RSH_TRANSPORT = transport
            port: config.SRV_RSH_PORT
            onPortEdited: (value) => config.SRV_RSH_PORT = value
        }

        VSpacer { size: Style.largeSpacing }

        Server {

            name: "Prometheus Server"
            description: "Exposes real-time emulation metrics for Prometheus-compatible clients, allowing performance monitoring, visualization, and analysis through Grafana or similar tools."
            isItemEnabled: function(itemText, index) {
                return itemText === "HTTP";
            }
            endPoint: "metrics"
            serverState: info.promServerState

            enable: config.SRV_PROM_ENABLE
            onEnableChanged: config.SRV_PROM_ENABLE = enable
            transport: config.SRV_PROM_TRANSPORT
            onTransportChanged: config.SRV_PROM_TRANSPORT = transport
            port: config.SRV_PROM_PORT
            onPortEdited: (value) => config.SRV_PROM_PORT = value
        }

        VSpacer { size: Style.largeSpacing }

        Server {

            name: "Serial Port Server"
            description: "Bridges the emulated serial/UART port to a real network connection, letting a null-modem-configured guest exchange bytes with a real terminal or another machine."
            isItemEnabled: function(itemText, index) {
                return itemText === "TCP";
            }
            serverState: info.serServerState

            enable: config.SRV_SER_ENABLE
            onEnableChanged: config.SRV_SER_ENABLE = enable
            transport: config.SRV_SER_TRANSPORT
            onTransportChanged: config.SRV_SER_TRANSPORT = transport
            port: config.SRV_SER_PORT
            onPortEdited: (value) => config.SRV_SER_PORT = value
        }

        VSpacer { size: Style.largeSpacing }

        Server {

            name: "MCP Server"
            description: "Speaks the Model Context Protocol, so AI assistants can operate the emulator. They can run RetroShell commands, take screenshots, inspect and modify memory, and insert media."
            isItemEnabled: function(itemText, index) {
                return true;
            }
            endPoint: "mcp"
            serverState: info.mcpServerState

            enable: config.SRV_MCP_ENABLE
            onEnableChanged: config.SRV_MCP_ENABLE = enable
            transport: config.SRV_MCP_TRANSPORT
            onTransportChanged: config.SRV_MCP_TRANSPORT = transport
            port: config.SRV_MCP_PORT
            onPortEdited: (value) => config.SRV_MCP_PORT = value
        }
    }
}
