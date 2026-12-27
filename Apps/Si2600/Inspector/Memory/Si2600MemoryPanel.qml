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

Si2600InspectorWindow {

    id: root

    titleText: qsTr("Memory Inspector")
    currentController: controller.memoryController

    readonly property var mem: controller.memoryController
    readonly property int numBase: (controller.format === 0 || controller.format === 1) ? 16 : 10

    // All blocks, fetched once per update
    readonly property var blocks: mem.blocks

    // The position of the dump list within the address space, measured in
    // blocks: the displayed block plus the scrolled fraction of it
    readonly property real position: {
        const range = dumpList.contentHeight - dumpList.height
        const scrolled = range > 0 ? (dumpList.contentY - dumpList.originY) / range : 0
        return mem.displayedBlock + Math.max(0, Math.min(1, scrolled))
    }
    onPositionChanged: navSlider.value = position

    component HeaderLabel: SuLabel {

        Layout.fillWidth: true
        topPadding: 2
        bottomPadding: 2
        horizontalAlignment: Text.AlignHCenter
        font.weight: 500
        elide: Text.ElideRight
    }

    component HeaderLine: Rectangle {

        Layout.preferredWidth: 1
        Layout.preferredHeight: 26
        color: Palette.surfaceBorder
    }

    component Value: SuLabel {

        Layout.fillWidth: true
        size: Size.small
        topPadding: 1
        bottomPadding: 1
        horizontalAlignment: Text.AlignHCenter
        font.family: Fonts.data
        font.weight: 500
        elide: Text.ElideRight
    }

    // Explains a color. A click shows the first block of this type
    component TypeInfo: SuLabeled {

        id: typeInfo

        required property int memType

        size: Size.small
        suffixWidth: 60
        hasFlexControl: false
        suffix: root.mem.nameForType(memType)

        control: [

            Rectangle {

                width: Size.controlHeight(typeInfo.size) * 0.8
                height: width
                radius: Style.radius
                color: root.mem.colorForType(typeInfo.memType)
                border.width: 1
                border.color: Qt.alpha(Palette.backdrop, 0.5)

                TapHandler {
                    onTapped: root.mem.jumpToType(typeInfo.memType)
                }
            }
        ]
    }

    // The colors of a block, which consists of four pieces
    component BlockColors: RowLayout {

        id: blockColors

        required property var colors

        spacing: 0

        Repeater {

            model: blockColors.colors

            delegate: Rectangle {

                required property color modelData

                Layout.fillWidth: true
                Layout.fillHeight: true
                color: modelData
            }
        }
    }

    // One box per block, split into pieces if the block is shared
    component MemLayoutStrip: RowLayout {

        Layout.preferredHeight: 22
        Layout.fillHeight: false
        spacing: 0

        Repeater {

            model: 16

            delegate: RowLayout {

                id: box

                required property int index

                readonly property var colors: root.blocks[index].colors

                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1
                spacing: 0

                Repeater {

                    model: 4

                    delegate: Rectangle {

                        required property int index
                        readonly property color light: box.colors[index]

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1

                        gradient: Gradient {

                            orientation: Gradient.Vertical
                            GradientStop { position: 0.0; color: Qt.lighter(light, 1.1) }
                            GradientStop { position: 1.0; color: Qt.darker(light, 1.5) }
                        }
                    }
                }
            }
        }
    }

    ColumnLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        //
        // Selected bank and search field
        //

        RowLayout {

            Layout.fillWidth: true
            spacing: Style.smallSpacing

            SuLabel { text: qsTr("Cartridge bank: %1").arg(root.mem.bank) }

            HSpacer { }

            SuLabeledSearch {

                controlWidth: 160
                base: root.numBase

                onAccepted: {

                    if (!isNaN(value)) root.mem.jumpToAddress(value)
                    text = ""
                }
            }
        }

        //
        // Navigation: memory layout, address slider, color legend
        //

        SiBox {

            Layout.fillWidth: true
            spacing: Style.mediumSpacing

            MemLayoutStrip {

                Layout.fillWidth: true
                Layout.leftMargin: 7
                Layout.rightMargin: 7
            }

            SuSlider {

                id: navSlider

                // Spans the whole address space. Not bound to root.position,
                // because dragging assigns 'value' and would break a binding
                Layout.fillWidth: true
                from: 0; to: 16
                unicolor: true

                onMoved: {

                    const target = value
                    const block = Math.min(Math.floor(target), 15)

                    root.mem.displayedBlock = block
                    const range = Math.max(0, dumpList.contentHeight - dumpList.height)
                    dumpList.contentY = dumpList.originY + (target - block) * range
                }
            }

            RowLayout {

                spacing: Style.smallSpacing

                HSpacer { }

                Repeater {

                    // The values of MemType
                    model: [1, 3, 2, 4]

                    delegate: TypeInfo {

                        required property int modelData
                        memType: modelData
                    }
                }

                HSpacer { }
            }
        }

        RowLayout {

            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Style.mediumSpacing

            //
            // Block list
            //

            Rectangle {

                Layout.preferredWidth: 220
                Layout.fillHeight: true
                color: Palette.inset
                border.color: Palette.insetBorder
                border.width: 1
                radius: Style.radius
                clip: true

                ColumnLayout {

                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    RowLayout {

                        Layout.fillWidth: true
                        HeaderLabel { text: qsTr("Block"); Layout.preferredWidth: 60 }
                        HeaderLine { }
                        HeaderLabel { text: qsTr("Source"); Layout.preferredWidth: 120 }
                        Item { Layout.preferredWidth: 32 }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Palette.surfaceBorder }

                    ListView {

                        id: blockList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        interactive: contentHeight > height

                        // The list is refreshed all the time, so the rows look
                        // up what they show, instead of being created anew
                        model: 16

                        delegate: Rectangle {

                            required property int index

                            readonly property var block: root.blocks[index]
                            readonly property bool selected: index === root.mem.displayedBlock

                            width: ListView.view.width
                            implicitHeight: blockRow.implicitHeight
                            color: selected ? Palette.accent : index % 2 === 0 ? Palette.insetEven : Palette.insetOdd
                            radius: Style.radius

                            RowLayout {

                                id: blockRow
                                width: parent.width
                                spacing: Style.smallSpacing

                                Value {

                                    Layout.preferredWidth: 60
                                    text: block.addr
                                    color: selected ? Palette.accentText : Palette.primary
                                }

                                Value {

                                    Layout.preferredWidth: 120
                                    text: block.name
                                    color: selected ? Palette.accentText : Palette.primary
                                }

                                BlockColors {

                                    Layout.preferredWidth: 32
                                    Layout.fillWidth: false
                                    Layout.fillHeight: true
                                    Layout.margins: 3
                                    colors: block.colors
                                }
                            }

                            TapHandler { onTapped: root.mem.displayedBlock = index }
                        }
                    }
                }
            }

            //
            // Memory dump
            //

            Rectangle {

                Layout.preferredWidth: 512
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Palette.inset
                border.color: Palette.insetBorder
                border.width: 1
                radius: Style.radius
                clip: true

                ColumnLayout {

                    anchors.fill: parent
                    anchors.margins: 1
                    spacing: 0

                    RowLayout {

                        Layout.fillWidth: true
                        spacing: Style.smallSpacing

                        HeaderLabel { text: qsTr("Addr"); Layout.preferredWidth: 60 }
                        HeaderLine { }
                        HeaderLabel { text: qsTr("Data"); Layout.preferredWidth: 360 }
                        HeaderLine { }
                        HeaderLabel { text: qsTr("ASCII"); Layout.preferredWidth: 150 }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Palette.surfaceBorder }

                    ListView {

                        id: dumpList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.mem.rows

                        ScrollBar.vertical: ScrollBar { }

                        delegate: Rectangle {

                            required property int index
                            required property string addr
                            required property string hex
                            required property string ascii

                            readonly property bool selected: index === dumpList.currentIndex

                            width: ListView.view.width
                            implicitHeight: dumpRow.implicitHeight
                            color: selected ? Palette.accent : index % 2 === 0 ? Palette.insetEven : Palette.insetOdd
                            radius: Style.radius

                            RowLayout {

                                id: dumpRow
                                width: parent.width
                                spacing: Style.smallSpacing

                                Value {

                                    Layout.preferredWidth: 60
                                    text: addr
                                    color: selected ? Palette.accentText : Palette.primary
                                }

                                Value {

                                    Layout.preferredWidth: 360
                                    text: hex
                                    color: selected ? Palette.accentText : Palette.primary
                                }

                                Value {

                                    Layout.preferredWidth: 150
                                    text: ascii
                                    textFormat: Text.PlainText
                                    color: selected ? Palette.accentText : Palette.primary
                                }
                            }
                        }

                        currentIndex: -1
                    }
                }
            }
        }
    }

    Connections {

        target: root.mem

        function onSelectionChanged() {

            dumpList.currentIndex = root.mem.selectedRow
            dumpList.positionViewAtIndex(root.mem.selectedRow, ListView.Center)
        }
    }
}
