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

// The logic analyzer: a timing diagram with the address bus, the data bus, and
// four signals that can be selected by the user
Si2600InspectorWindow {

    id: root

    titleText: qsTr("Logic Analyzer")
    currentController: controller.logicAnalyzerController

    // The sample below the mouse pointer, as shown in the hover box
    toolbarInfo: {

        const h = logicView.hovered
        if (h.hpos === undefined) return ""

        let result = qsTr("Frame: %1   Line: %2   Color clock: %3").arg(h.frame).arg(h.vpos).arg(h.hpos)
        if (h.value !== undefined) result += qsTr("   Value: %1").arg(h.value)
        return result
    }

    readonly property var analyzer: controller.logicAnalyzerController
    readonly property var cc: controller.configController

    readonly property real minZoom: 1
    readonly property real maxZoom: 32
    property real zoom: 8

    // The factor by which the + and - buttons change the zoom
    readonly property real zoomStep: 1.5

    // The trace always ends at the same beam position while the machine runs.
    // Moving the diagram by up to three samples shows that it is alive.
    readonly property real jitter: 3

    // Incremented if the state of the probes may have changed
    property int configVersion: 0

    // Changes the zoom without moving the center of the visible section
    function setZoom(value) {

        const center = (flick.contentX + flick.width / 2) / flick.contentWidth

        root.zoom = Math.max(minZoom, Math.min(maxZoom, value))
        flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width,
                                              center * flick.contentWidth - flick.width / 2))
    }

    // Scrolls to the left end (0) or the right end (1)
    function scrollTo(position) {

        flick.contentX = position * Math.max(0, flick.contentWidth - flick.width)
    }

    // Shows the latest samples. A paused machine can be browsed, so the
    // diagram only moves if something has been added
    function refresh() {

        if (!logicView.refresh()) return

        const distance = controller.isRunning ? Math.random() * jitter * flick.contentWidth / logicView.columnCount : 0
        flick.contentX = Math.max(0, flick.contentWidth - flick.width - distance)
    }

    Connections {

        target: root.analyzer
        function onTraceChanged() { root.refresh() }
    }

    Connections {

        target: root.cc
        function onConfigChanged() { root.configVersion++; logicView.refresh() }
    }

    Connections {

        target: root.controller
        function onStateChanged() {

            if (!root.controller.isPaused) return
            logicView.refresh()
            root.scrollTo(1)
        }
    }

    // Selects the signal of a channel: a menu and the address to probe. Both
    // controls show the state of the core and never store anything.
    component ProbeSelector : RowLayout {

        id: sel

        required property int channel

        // Incremented to discard an invalid address
        property int revert: 0

        readonly property var presets: root.analyzer.presetModel()
        readonly property int presetIndex: (root.configVersion, root.analyzer.presetIndex(channel))

        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Style.smallSpacing

        SuLabeledComboBox {

            id: presetBox

            Layout.fillWidth: true
            model: sel.presets
            textRole: "name"
            onActivated: (index) => root.analyzer.selectPreset(sel.channel, index)

            // The combo box overwrites currentIndex, which would end a
            // normal binding
            Binding {

                target: presetBox
                property: "currentIndex"
                value: sel.presetIndex
                restoreMode: Binding.RestoreNone
            }
        }

        SuTextField {

            id: addressField

            opacity: sel.presets[sel.presetIndex].hasAddress ? 1 : 0
            enabled: opacity > 0
            Layout.preferredWidth: 50
            Layout.alignment: Qt.AlignVCenter
            font.capitalization: Font.AllUppercase
            validator: RegularExpressionValidator { regularExpression: /[0-9A-Fa-f]{0,4}/ }

            onEditingFinished: {

                // Leaving the field without a change must not connect a probe
                if (text !== root.analyzer.probeAddress(sel.channel)) root.analyzer.selectAddress(sel.channel, text)
                sel.revert++
            }

            Binding {

                target: addressField
                property: "text"
                value: (root.configVersion, sel.revert, root.analyzer.probeAddress(sel.channel))
                restoreMode: Binding.RestoreNone
            }
        }
    }

    component RowLabel: SuLabel {

        Layout.fillWidth: true
        Layout.fillHeight: true
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
    }

    component TipKey: SuText {

        font.pixelSize: Style.small
        horizontalAlignment: Text.AlignRight
        Layout.alignment: Qt.AlignRight
    }

    component TipValue: SuText {

        font.pixelSize: Style.small
        leftPadding: 4
        Layout.alignment: Qt.AlignLeft
    }

    SiBox {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.smallSpacing

        ColumnLayout {

            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Style.smallSpacing

            RowLayout {

                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Style.smallSpacing

                // One label or selector per row of the diagram
                ColumnLayout {

                    id: leftColumn

                    Layout.preferredWidth: 220
                    Layout.minimumWidth: 0
                    Layout.maximumWidth: 220
                    Layout.fillHeight: true

                    // Leave out the frame and the scroll bar of the diagram
                    Layout.topMargin: 1
                    Layout.bottomMargin: 1 + hbar.height
                    spacing: 0

                    readonly property real rowHeight: height / 7

                    RowLabel { text: qsTr("Color Clock"); Layout.preferredHeight: leftColumn.rowHeight }
                    RowLabel { text: qsTr("Address Bus"); Layout.preferredHeight: leftColumn.rowHeight }
                    RowLabel { text: qsTr("Data Bus"); Layout.preferredHeight: leftColumn.rowHeight }

                    ProbeSelector { channel: 0; Layout.preferredHeight: leftColumn.rowHeight }
                    ProbeSelector { channel: 1; Layout.preferredHeight: leftColumn.rowHeight }
                    ProbeSelector { channel: 2; Layout.preferredHeight: leftColumn.rowHeight }
                    ProbeSelector { channel: 3; Layout.preferredHeight: leftColumn.rowHeight }
                }

                Rectangle {

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Palette.background
                    border.width: 1
                    border.color: Palette.insetBorder
                    radius: Style.radius
                    clip: true

                    Flickable {

                        id: flick

                        anchors.fill: parent
                        anchors.margins: 1
                        contentWidth: width * root.zoom
                        contentHeight: height
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollBar.horizontal: ScrollBar { id: hbar; policy: ScrollBar.AlwaysOn }

                        // The view follows the visible section
                        Si2600LogicView {

                            id: logicView

                            x: flick.contentX
                            width: flick.width
                            height: flick.height - hbar.height
                            offset: flick.contentX
                            contentWidth: flick.contentWidth
                            hex: root.controller.format < 2
                            padded: root.controller.format % 2 === 1
                            symbolic: symbolicBox.checked
                            textColor: Palette.primary
                            lineColor: Palette.insetBorder

                            // The sample below the mouse pointer
                            property var hovered: ({})

                            // Delays the tooltip. Its own delay has no effect
                            // if 'visible' is bound to an expression
                            Timer {

                                id: dwell

                                property bool elapsed: false

                                interval: 500
                                onTriggered: elapsed = true
                            }

                            HoverHandler {

                                id: hover

                                onPointChanged: logicView.hovered = logicView.sampleAt(point.position.x, point.position.y)
                                onHoveredChanged: {

                                    dwell.elapsed = false
                                    hovered ? dwell.restart() : dwell.stop()

                                    // Clear the line in the toolbar
                                    if (!hovered) logicView.hovered = ({})
                                }
                            }

                            SuToolTip {

                                timeout: -1
                                delay: 0
                                visible: dwell.elapsed && hover.hovered && logicView.hovered.hpos !== undefined
                                /* Placed below and right of the pointer, or above
                                 * and left of it if it doesn't fit into the window.
                                 * Qt would mirror it around the diagram instead,
                                 * which moves it far away from the pointer.
                                 */
                                x: {
                                    const px = hover.point.position.x
                                    const right = logicView.mapToItem(null, px + 16, 0).x + width
                                    return right > logicView.Window.width - 12 ? px - width - 8 : px + 16
                                }
                                y: {
                                    const py = hover.point.position.y
                                    const bottom = logicView.mapToItem(null, 0, py + 16).y + height
                                    return bottom > logicView.Window.height - 12 ? py - height - 8 : py + 16
                                }

                                contentItem: GridLayout {

                                    columns: 2
                                    columnSpacing: 0
                                    rowSpacing: 1

                                    TipKey { text: qsTr("Frame:") }
                                    TipValue { text: logicView.hovered.frame ?? "" }
                                    TipKey { text: qsTr("Line:") }
                                    TipValue { text: logicView.hovered.vpos ?? "" }
                                    TipKey { text: qsTr("Color clock:") }
                                    TipValue { text: logicView.hovered.hpos ?? "" }

                                    TipKey {
                                        text: qsTr("Value:")
                                        visible: logicView.hovered.value !== undefined
                                    }
                                    TipValue {
                                        text: logicView.hovered.value ?? ""
                                        visible: logicView.hovered.value !== undefined
                                    }
                                }
                            }
                        }
                    }
                }
            }

            //
            // Controls
            //

            RowLayout {

                Layout.fillWidth: true
                Layout.leftMargin: leftColumn.width + Style.smallSpacing
                spacing: Style.smallSpacing

                SuLabeledCheckBox {

                    checked: root.cc.LA_CONNECT
                    onClicked: root.cc.LA_CONNECT = checked
                    r: qsTr("Connect")
                }

                HSpacer { size: Style.largeSpacing }

                SuSymbolButton {

                    size: Size.small
                    phosphor: "minus-symbol"
                    enabled: root.zoom > root.minZoom
                    onClicked: root.setZoom(root.zoom / root.zoomStep)
                }

                SuLabeledSlider {

                    Layout.fillWidth: true
                    from: root.minZoom
                    to: root.maxZoom
                    value: root.zoom
                    onMoved: (value) => root.setZoom(value)
                }

                SuSymbolButton {

                    size: Size.small
                    phosphor: "plus-symbol"
                    enabled: root.zoom < root.maxZoom
                    onClicked: root.setZoom(root.zoom * root.zoomStep)
                }

                HSpacer { size: Style.largeSpacing }

                SuSymbolButton {

                    size: Size.small
                    phosphor: "arrow-line-left"
                    onClicked: root.scrollTo(0)
                }

                SuSymbolButton {

                    size: Size.small
                    phosphor: "arrow-line-right"
                    onClicked: root.scrollTo(1)
                }

                HSpacer { size: Style.largeSpacing }

                SuLabeledCheckBox {

                    id: symbolicBox
                    r: qsTr("Symbolic")
                }
            }
        }
    }
}
