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
import Sulfur

// Shows the speed of the emulator or the load of the host in the status bar. All
// values are supplied by the app.
Control {

    id: root

    // The displayed value (0 = emulator frequency, 1 = emulator refresh rate,
    // 2 = host CPU load, 3 = host refresh rate, 4 = audio buffer fill level)
    property int metric: 0

    // The measured values, as numbers for the gauge and as texts
    required property real mhz
    required property real fps
    required property real hostLoad
    required property real hostFps
    required property real audioFill
    required property string mhzString
    required property string fpsString
    required property string hostLoadString
    required property string hostFpsString
    required property string audioFillString

    // The frequency at which the gauge is full
    required property real maxMhz

    // Icon of the warp button
    required property url warpIcon

    // Emulation speed in percent, adjustable with the slider
    required property real speed

    // Emitted when the user clicks the warp button
    signal warpClicked()

    // Emitted when the user moves the slider
    signal speedMoved(real value)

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

                    switch (root.metric) {
                        case 0:
                            return root.mhzString
                        case 1:
                            return root.fpsString
                        case 2:
                            return root.hostLoadString
                        case 3:
                            return root.hostFpsString
                        case 4:
                            return root.audioFillString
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
                        checked: root.metric === 0
                        onClicked: root.metric = 0
                    }
                    SuMenuItem {
                        text: "Emulator Refresh Rate"
                        checkable: true
                        checked: root.metric === 1
                        onClicked: root.metric = 1
                    }
                    MenuSeparator {
                    }
                    SuMenuItem {
                        text: "Host CPU Load"
                        checkable: true
                        checked: root.metric === 2
                        onClicked: root.metric = 2
                    }
                    SuMenuItem {
                        text: "Host Refresh Rate"
                        checkable: true
                        checked: root.metric === 3
                        onClicked: root.metric = 3
                    }
                    MenuSeparator {
                    }
                    SuMenuItem {
                        text: "Audio Buffer Fill Level"
                        checkable: true
                        checked: root.metric === 4
                        onClicked: root.metric = 4
                    }
                }
            }
        }

        StatusImage {

            icon.source: root.warpIcon
            onClicked: root.warpClicked()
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

                    visible: root.metric === 0
                    maxValue: root.maxMhz
                    value: root.mhz
                }

                SuBarGauge {

                    visible: root.metric === 1
                    maxValue: 120
                    value: root.fps
                }

                SuBarGauge {

                    visible: root.metric === 2
                    value: root.hostLoad
                    stops: [
                        { pos: 0.00, color: "#009900" },
                        { pos: 0.50, color: "#CCCC00" },
                        { pos: 1.00, color: "#990000" }
                    ]
                }

                SuBarGauge {

                    visible: root.metric === 3
                    maxValue: 120
                    value: root.hostFps
                    stops: [
                        { pos: 0.00, color: "#990000" },
                        { pos: 0.25, color: "#CCCC00" },
                        { pos: 0.50, color: "#009900" },
                        { pos: 1.00, color: "#009900" }
                    ]
                }

                SuBarGauge {

                    visible: root.metric === 4
                    maxValue: 1.0
                    value: root.audioFill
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

                        boundValue: root.speed
                        onMoved: root.speedMoved(value)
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
