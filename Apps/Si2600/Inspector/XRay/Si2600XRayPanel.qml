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
import Silicium.Components
import Silicium.Controllers
import Sulfur

// The X-Ray inspector: the X-Ray settings and a live preview. The preview
// shows the X-Ray texture, no matter if it is merged into the picture.
Si2600InspectorWindow {

    id: root

    titleText: qsTr("X-Ray Inspector")
    currentController: controller.xrayController

    readonly property var cc: controller.configController
    readonly property int tab: 21

    // Mirrors tiara::XRayMode
    readonly property int xrayNone: 0
    readonly property int xraySignals: 1
    readonly property int xrayLayers: 2

    // Mirrors tiara::XRayCompositor
    readonly property int xrayCompositorCpu: 0
    readonly property int xrayCompositorGpu: 1

    readonly property bool active: cc.XRAY_MODE !== xrayNone
    readonly property bool signalMode: cc.XRAY_MODE === xraySignals
    readonly property bool layerMode: cc.XRAY_MODE === xrayLayers

    // Same order as in tiara::XRayChannel
    readonly property var channelNames: [
        qsTr("Playfield writes"), qsTr("Player writes"), qsTr("Missile and ball writes"),
        qsTr("Color writes"), qsTr("Motion writes"), qsTr("Sound writes"),
        qsTr("CPU wait cycles"), qsTr("HMOVE activity"), qsTr("Blanking areas")
    ]

    // Same order as in tiara::XRayLayer
    readonly property var layerNames: [
        qsTr("Playfield"), qsTr("Ball"), qsTr("Missile 0"), qsTr("Missile 1"),
        qsTr("Player 0"), qsTr("Player 1"), qsTr("Background")
    ]

    RowLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        ColumnLayout {

            // Without fillWidth: false, the column grows beyond its preferred
            // width, because all of its children fill the width
            Layout.preferredWidth: 280
            Layout.fillWidth: false
            Layout.fillHeight: true
            spacing: Style.mediumSpacing

            SiBox {

                title: qsTr("X-Ray Control")
                Layout.fillWidth: true
                spacing: Style.tinySpacing

                SuLabeledComboBox {

                    Layout.fillWidth: true
                    model: [qsTr("Off"), qsTr("Signals"), qsTr("Layers"), qsTr("Crosshairs")]
                    currentIndex: cc.XRAY_MODE
                    onCurrentIndexChanged: cc.XRAY_MODE = currentIndex
                }

                VSpacer {

                    visible: root.active
                    size: Style.smallSpacing
                }

                SuLabeledCheckBox {

                    visible: root.active
                    checked: cc.XRAY_OVERLAY
                    onClicked: cc.XRAY_OVERLAY = checked
                    suffix: qsTr("Show as overlay")
                }

                SuLabeledComboBox {

                    visible: root.active
                    indent: tab
                    Layout.fillWidth: true
                    enabled: cc.XRAY_OVERLAY
                    model: [qsTr("Foreground layer"), qsTr("Background layer"), qsTr("Mixed layers")]
                    currentIndex: cc.XRAY_OVERLAY_STYLE
                    onCurrentIndexChanged: cc.XRAY_OVERLAY_STYLE = currentIndex
                }

                SuLabeledSlider {

                    visible: root.active
                    indent: tab
                    Layout.fillWidth: true
                    enabled: cc.XRAY_OVERLAY
                    from: 0
                    to: 255
                    value: cc.XRAY_OVERLAY_OPACITY
                    onMoved: (value) => cc.XRAY_OVERLAY_OPACITY = value
                }

                SuLabeledCheckBox {

                    visible: root.active
                    indent: tab
                    enabled: cc.XRAY_OVERLAY
                    checked: cc.XRAY_COMPOSITOR === xrayCompositorGpu
                    onClicked: cc.XRAY_COMPOSITOR = checked ? xrayCompositorGpu : xrayCompositorCpu
                    suffix: qsTr("GPU compositing")
                }

                SuLabeledCheckBox {

                    checked: controller.zoomedOut
                    onClicked: controller.zoomedOut = checked
                    suffix: qsTr("Zoom out")
                }
            }

            VSpacer {

                visible: !channelBox.visible
            }

            // The signals that are shown or the layers that are cut out
            SiBox {

                id: channelBox

                title: root.layerMode ? qsTr("Cut Layers") : qsTr("Signals")
                visible: root.signalMode || root.layerMode
                Layout.fillWidth: true
                Layout.fillHeight: true

                ScrollView {

                    id: channelScroll

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: availableWidth
                    contentHeight: channelContent.implicitHeight

                    ColumnLayout {

                        id: channelContent

                        width: channelScroll.availableWidth
                        spacing: Style.tinySpacing

                        Repeater {

                            model: root.layerMode ? root.layerNames : root.channelNames

                            RowLayout {

                                required property string modelData
                                required property int index

                                Layout.fillWidth: true
                                spacing: Style.mediumSpacing

                                SuLabeledCheckBox {

                                    Layout.fillWidth: true
                                    checked: root.layerMode ? (cc.XRAY_CUT_LAYERS >> index) & 1
                                                            : cc.xrayChannels[index]
                                    onClicked: {

                                        if (root.layerMode) {
                                            cc.cutXrayLayer(index, checked)
                                        } else {
                                            cc.enableXrayChannel(index, checked)
                                        }
                                    }
                                    suffix: modelData
                                }

                                HSpacer { }

                                // The layers share the colors of the signals
                                SuColorWell {

                                    value: cc.xrayColors[index]
                                    onPicked: (value) => cc.setXrayColor(index, value)
                                }
                            }
                        }
                    }
                }
            }
        }

        //
        // Live preview
        //

        SiBox {

            title: qsTr("Preview")
            Layout.fillWidth: true
            Layout.fillHeight: true
            padding: 0

            Rectangle {

                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: root.active
                color: "black"
                border.width: 1
                border.color: Palette.surfaceBorder
                radius: Style.radius
                clip: true

                Si2600XRayView {

                    // Keep the texture out of the rounded corners
                    anchors.fill: parent
                    anchors.margins: Style.radius
                }
            }

            // Placeholder shown while X-Ray is off
            Item {

                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: !root.active

                SuSymbol {

                    anchors.centerIn: parent
                    phosphor: "eye"
                    width: Math.min(parent.width, parent.height) * 0.75
                    height: width
                    color: Palette.disabled
                }
            }
        }
    }
}
