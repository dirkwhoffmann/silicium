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
// four signals that can be selected by the user. Each CPU cycle is shown in
// two columns, one for each clock phase.
SiC64InspectorWindow {

    id: root

    titleText: qsTr("Logic Analyzer")
    currentController: controller.logicAnalyzerController

    // The sample below the mouse pointer
    // Formatted like the beam position in the toolbar: frame:vpos:hpos:phase
    readonly property string hoverInfo: {

        const h = logicView.hovered
        if (h.hpos === undefined) return ""

        let result = "%1:%2:%3:%4".arg(formatNumber(h.frame, 0)).arg(formatNumber(h.vpos, 3))
                                  .arg(formatNumber(h.hpos, 3)).arg(h.phase === 1 ? "φ1" : "φ2")
        // if (h.access !== undefined) result += "   " + h.access
        if (h.value !== undefined) result += qsTr(" Value: %1").arg(h.value)
        else if (h.access !== undefined) result += " " + h.access
        return result
    }

    // Formats a number in the selected format (see SiC64InspectorController::formatNumber)
    function formatNumber(value, digits) {

        const hex = root.controller.format < 2
        const text = value.toString(hex ? 16 : 10).toUpperCase()
        return root.controller.format % 2 === 1 ? text.padStart(digits, "0") : text
    }

    readonly property var analyzer: controller.logicAnalyzerController
    readonly property var cc: controller.configController

    readonly property real minZoom: 1
    readonly property real maxZoom: 32
    property real zoom: 8

    // The factor by which the + and - buttons change the zoom
    readonly property real zoomStep: 1.5

    // The trace always ends at the same beam position while the machine runs.
    // Moving the diagram by up to two cycles shows that it is alive.
    readonly property real jitter: 4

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

                    RowLabel { text: qsTr("Cycle"); Layout.preferredHeight: leftColumn.rowHeight }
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
                        SiC64LogicView {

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

                            HoverHandler {

                                id: hover

                                onPointChanged: logicView.hovered = logicView.sampleAt(point.position.x, point.position.y)

                                // Clear the hover text
                                onHoveredChanged: if (!hovered) logicView.hovered = ({})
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
                spacing: Style.smallSpacing

                // Takes up the space below the labels of the diagram
                SuText {

                    Layout.preferredWidth: leftColumn.width
                    Layout.maximumWidth: leftColumn.width
                    text: root.hoverInfo
                    font.family: Fonts.data
                    color: Palette.secondary
                    elide: Text.ElideRight
                }

                SuLabeledCheckBox {

                    checked: root.cc.LA_CONNECT
                    onClicked: root.cc.LA_CONNECT = checked
                    suffix: qsTr("Connect")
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
                    suffix: qsTr("Symbolic")
                }
            }
        }
    }
}
