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

    property int metric: 0

    //
    // Pictogram
    //

    component Pictogram: SuSymbolButton {

        property bool state: true

        visible: state
        color: Palette.tertiary
    }

    component PictogramIcon: SuImageButton {

        property bool state: true

        visible: state
        icon.color: Palette.tertiary
    }

    //
    // Server status
    //

    component ServerRow: Rectangle {

        required property string label
        property int srvState: 0

        signal toggled()

        implicitWidth: Math.max(180, rowLayout.implicitWidth + 2 * Style.mediumSpacing)
        implicitHeight: 28
        radius: Style.radius
        color: rowMouse.containsMouse ? Qt.alpha(Palette.accent, 0.15) : "transparent"

        RowLayout {

            id: rowLayout

            anchors.fill: parent
            anchors.leftMargin: Style.mediumSpacing
            anchors.rightMargin: Style.mediumSpacing
            spacing: Style.smallSpacing

            Image {

                source: info.serverStateLed(srvState)
                sourceSize.width: 12
                sourceSize.height: 12
                Layout.preferredWidth: 12
                Layout.preferredHeight: 12
            }

            SuText {

                text: label
                font.pixelSize: Style.small
                color: Palette.primary
                Layout.fillWidth: true
            }

            SuText {

                text: info.serverStateName(srvState)
                font.pixelSize: Style.tiny
                color: Palette.tertiary
            }
        }

        MouseArea {

            id: rowMouse

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: toggled()
        }
    }

    //
    // Speedometer
    //

    component Speedometer: Control {

        implicitWidth: layout.implicitWidth
        implicitHeight: layout.implicitHeight

        RowLayout {

            id: layout

            Layout.alignment: Qt.AlignVCenter


            RowLayout {

                spacing: 0

                SuText {

                    Layout.preferredWidth: 64
                    horizontalAlignment: Text.AlignRight
                    font.pixelSize: Style.tiny
                    color: Palette.secondary
                    DebugRect {}

                    text: {

                        switch (metric) {
                            case 0:
                                return activity.atariMhzString
                            case 1:
                                return activity.atariFpsString
                            case 2:
                                return activity.hostLoadString
                            case 3:
                                return activity.hostFpsString
                            case 4:
                                return activity.audioFillString
                            default:
                                return "";
                        }
                    }
                }

                SuSymbolButton {

                    id: menuButton
                    implicitWidth: 16
                    implicitHeight: 22
                    padding: 0
                    symbol: "unfold_more"
                    color: Palette.secondary
                    font.bold: true
                    onClicked: contextMenu.open()
                    background: Rectangle { color: "transparent" }

                    SuMenu {

                        id: contextMenu
                        y: menuButton.height

                        SuMenuItem {
                            text: "Emulator Frequency"
                            checkable: true
                            checked: metric === 0
                            onClicked: metric = 0
                        }
                        SuMenuItem {
                            text: "Emulator Refresh Rate"
                            checkable: true
                            checked: metric === 1
                            onClicked: metric = 1
                        }
                        MenuSeparator {
                        }
                        SuMenuItem {
                            text: "Host CPU Load"
                            checkable: true
                            checked: metric === 2
                            onClicked: metric = 2
                        }
                        SuMenuItem {
                            text: "Host Refresh Rate"
                            checkable: true
                            checked: metric === 3
                            onClicked: metric = 3
                        }
                        MenuSeparator {
                        }
                        SuMenuItem {
                            text: "Audio Buffer Fill Level"
                            checkable: true
                            checked: metric === 4
                            onClicked: metric = 4
                        }
                    }
                }
            }

            PictogramIcon {

                icon.source: info.warping ? "qrc:/icons/warp-on.png" : "qrc:/icons/warp-off.png"
                onClicked: atari.toggleWarp()
            }

            Item {

                id: gaugeArea

                Layout.alignment: Qt.AlignVCenter
                implicitWidth: gaugeRow.implicitWidth
                implicitHeight: gaugeRow.implicitHeight

                RowLayout {

                    id: gaugeRow
                    anchors.fill: parent

                    SuBarGauge {

                        visible: metric === 0
                        maxValue: 2.0
                        value: activity.atariMhz
                    }

                    SuBarGauge {

                        visible: metric === 1
                        maxValue: 120
                        value: activity.atariFps
                    }

                    SuBarGauge {

                        visible: metric === 2
                        value: activity.hostLoad
                        stops: [
                            { pos: 0.00, color: "#009900" },
                            { pos: 0.50, color: "#CCCC00" },
                            { pos: 1.00, color: "#990000" }
                        ]
                    }

                    SuBarGauge {

                        visible: metric === 3
                        maxValue: 120
                        value: activity.hostFps
                        stops: [
                            { pos: 0.00, color: "#990000" },
                            { pos: 0.25, color: "#CCCC00" },
                            { pos: 0.50, color: "#009900" },
                            { pos: 1.00, color: "#009900" }
                        ]
                    }

                    SuBarGauge {

                        visible: metric === 4
                        maxValue: 1.0
                        value: activity.audioFill
                    }
                }

                MouseArea {

                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onPressed: speedPopup.open()
                }

                Popup {

                    id: speedPopup

                    y: -height - Style.smallSpacing
                    x: (gaugeArea.width - width) / 2
                    padding: Style.mediumSpacing
                    modal: true
                    dim: false
                    focus: true
                    closePolicy: Popup.CloseOnPressOutside | Popup.CloseOnEscape

                    background: Rectangle {

                        color: Qt.alpha(Palette.background, 0.96)
                        radius: Style.radius
                        border.color: Palette.surfaceBorder
                        border.width: 1
                    }

                    contentItem: ColumnLayout {

                        spacing: Style.smallSpacing

                        SuSlider {

                            id: speedSlider

                            orientation: Qt.Vertical
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredHeight: 180
                            from: 50
                            to: 200
                            stepSize: 5
                            snapMode: Slider.SnapAlways

                            boundValue: config.ATARI_SPEED_BOOST
                            onMoved: config.ATARI_SPEED_BOOST = value
                        }

                        SuText {
                            // Fixed width -- and centered within it -- so the
                            // digit count changing (e.g. "50" vs "200") doesn't
                            // reflow the popup and jitter the slider under the
                            // cursor while dragging.
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: 72
                            horizontalAlignment: Text.AlignHCenter
                            font.pixelSize: Style.tiny
                            text: `Speed: ${speedSlider.value} %`
                        }
                    }
                }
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
        // Cartridge and TV standard
        //

        PictogramIcon {

            state: root.atari.media.cartridgeAttached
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

        Pictogram {
            state: info.blackWhite
            symbol: "filter_b_and_w"
        }
        Pictogram {
            state: info.jammed
            symbol: "back_hand"
        }
        Pictogram {
            state: info.tracking
            symbol: "bug_report"
        }
        Pictogram {
            state: info.mute
            symbol: "volume_off"
        }

        HSpacer {
        }

        //
        // Activity
        //

        Speedometer {

            visible: !root.atari.isPaused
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

        Pictogram {

            id: serverButton

            state: true
            phosphor: info.serverStateIcon(info.serverState)
            onClicked: serverPopup.open()

            Popup {

                id: serverPopup

                y: -height - Style.smallSpacing
                x: serverButton.width - width
                padding: Style.smallSpacing
                modal: true
                dim: false
                focus: true
                closePolicy: Popup.CloseOnPressOutside | Popup.CloseOnEscape

                background: Rectangle {

                    color: Qt.alpha(Palette.background, 0.96)
                    radius: Style.radius
                    border.color: Palette.surfaceBorder
                    border.width: 1
                }

                contentItem: ColumnLayout {

                    spacing: 0

                    ServerRow {
                        label: "RPC Server"
                        srvState: info.rpcServerState
                        onToggled: config.SRV_RPC_ENABLE = !config.SRV_RPC_ENABLE
                    }
                    ServerRow {
                        label: "Remote Shell"
                        srvState: info.rshServerState
                        onToggled: config.SRV_RSH_ENABLE = !config.SRV_RSH_ENABLE
                    }
                    ServerRow {
                        label: "Prometheus Server"
                        srvState: info.promServerState
                        onToggled: config.SRV_PROM_ENABLE = !config.SRV_PROM_ENABLE
                    }
                    ServerRow {
                        label: "MCP Server"
                        srvState: info.mcpServerState
                        onToggled: config.SRV_MCP_ENABLE = !config.SRV_MCP_ENABLE
                    }
                }
            }
        }

        HSpacer {
            size: Style.smallSpacing
        }
    }
}