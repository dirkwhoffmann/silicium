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
import Sulfur

/* The quick start. Fades in when disks, tapes, cartridges or programs are
 * dragged onto the canvas, and offers a few models to run them on. Dropping
 * the files on a model creates a new machine with the files inside and starts
 * it. Drops elsewhere are ignored.
 */
Item {

    id: root

    // What is being dragged (see QuickStart::classify)
    property var info: ({ amiga: 0, c64: 0, machines: 0, names: [] })

    readonly property bool hasMedia: info.amiga + info.c64 > 0
    readonly property bool active: dropArea.containsDrag && (hasMedia || info.machines > 0)

    /* A row of models. At most three are shown at a time. If there are more,
     * chevrons on both sides scroll the row by one model per second while the
     * files are dragged over them.
     */
    component Tiles : ColumnLayout {

        id: tiles

        property alias model: repeater.model
        property string header

        // The model under the mouse pointer, or null
        property var target

        // The scroll direction (-1, 0, 1), set while hovering over a chevron
        property int scrolling: 0

        // The first visible model
        property int first: 0

        readonly property int tileWidth: 136
        readonly property int tileSpacing: 20
        readonly property int shown: Math.min(repeater.count, 3)
        readonly property int maxFirst: Math.max(0, repeater.count - shown)
        readonly property bool scrollable: maxFirst > 0

        // Exposed for the hit test
        readonly property alias repeater: repeater
        readonly property alias viewport: viewport
        readonly property alias leftChevron: leftChevron
        readonly property alias rightChevron: rightChevron

        Layout.alignment: Qt.AlignHCenter
        spacing: 10

        Timer {
            interval: 1000
            repeat: true
            triggeredOnStart: true
            running: tiles.scrolling !== 0 && tiles.visible
            onTriggered: tiles.first = Math.max(0, Math.min(tiles.maxFirst, tiles.first + tiles.scrolling))
        }

        SuText {
            Layout.alignment: Qt.AlignHCenter
            text: tiles.header
            font.pixelSize: Style.small
            font.bold: true
            color: "#99ffffff"
        }

        RowLayout {

            Layout.alignment: Qt.AlignHCenter
            spacing: tiles.tileSpacing

            Chevron {
                id: leftChevron
                visible: tiles.scrollable
                symbol: "chevron_left"
                enabled: tiles.first > 0
                active: tiles.scrolling < 0
            }

            Item {

                id: viewport

                Layout.preferredWidth: tiles.shown * (tiles.tileWidth + tiles.tileSpacing) - tiles.tileSpacing
                Layout.preferredHeight: row.height
                clip: true

                Row {

                    id: row
                    x: -tiles.first * (tiles.tileWidth + tiles.tileSpacing)
                    spacing: tiles.tileSpacing

                    Behavior on x { NumberAnimation { duration: 300; easing.type: Easing.OutCubic } }

                    Repeater {

                        id: repeater

                        delegate: OnboardingOption {

                            required property var modelData
                            readonly property var entry: modelData

                            implicitWidth: tiles.tileWidth
                            icon.source: Assets.iconUrl(entry.platform === "amiga" ? Assets.AmigaMonitor : Assets.C64Monitor)
                            text: entry.text
                            hoverEnabled: false
                            checked: !!tiles.target && tiles.target.platform === entry.platform && tiles.target.model === entry.model
                        }
                    }
                }
            }

            Chevron {
                id: rightChevron
                visible: tiles.scrollable
                symbol: "chevron_right"
                enabled: tiles.first < tiles.maxFirst
                active: tiles.scrolling > 0
            }
        }
    }

    // A scroll button next to the models
    component Chevron : Rectangle {

        property string symbol
        property bool active

        implicitWidth: 48
        implicitHeight: 136
        radius: 8
        color: active && enabled ? "#44ffffff" : "#11ffffff"
        border.color: active && enabled ? "white" : "#44ffffff"
        border.width: active && enabled ? 3 : 1
        opacity: enabled ? 1.0 : 0.3

        Behavior on opacity { NumberAnimation { duration: 200 } }

        SuText {
            anchors.centerIn: parent
            text: parent.symbol
            font.family: Fonts.symbols
            font.pixelSize: 32
            font.bold: true
            color: "white"
        }
    }

    // The tile under the mouse pointer, or null
    property var hovered: null

    // The scroll direction (-1, 0, 1) and the row it applies to
    property int scrollDir: 0
    property var scrollTiles: null

    // The models offered by the onboarding pages (vAmiga's model presets)
    readonly property var amigaModels: [
        { platform: "amiga", model: "a500",  text: "Amiga 500"  },
        { platform: "amiga", model: "a1000", text: "Amiga 1000" },
        { platform: "amiga", model: "a2000", text: "Amiga 2000" },
        { platform: "amiga", model: "a500+", text: "Amiga 500+" },
        { platform: "amiga", model: "a600",  text: "Amiga 600"  },
        { platform: "amiga", model: "a1200", text: "Amiga 1200" },
        { platform: "amiga", model: "a3000", text: "Amiga 3000" },
        { platform: "amiga", model: "a4000", text: "Amiga 4000" }
    ]

    readonly property var c64Models: [
        { platform: "c64", model: "early", text: "Early C64" },
        { platform: "c64", model: "c64",   text: "C64"       },
        { platform: "c64", model: "c64ii", text: "C64 II"    }
    ]

    // The platform the footer describes
    readonly property string platform: hovered ? hovered.platform : (info.amiga >= info.c64 ? "amiga" : "c64")

    function inside(item, x, y) {

        return item.visible && item.contains(item.mapFromItem(dropArea, x, y))
    }

    // Updates the hovered tile and the scroll direction for a drag position
    function track(x, y) {

        hovered = null
        scrollDir = 0
        scrollTiles = null

        if (!hasMedia) return

        for (const tiles of [amigaTiles, c64Tiles]) {

            if (!tiles.visible) continue

            if (inside(tiles.leftChevron, x, y))  { scrollDir = -1; scrollTiles = tiles; return }
            if (inside(tiles.rightChevron, x, y)) { scrollDir = 1;  scrollTiles = tiles; return }

            // Models scrolled out of the viewport don't count
            if (!inside(tiles.viewport, x, y)) continue

            for (let i = 0; i < tiles.repeater.count; i++) {

                const tile = tiles.repeater.itemAt(i)
                if (tile && inside(tile, x, y)) { hovered = tile.entry; return }
            }
        }
    }

    function stopTracking() {

        hovered = null
        scrollDir = 0
        scrollTiles = null
    }

    function launch(urls, entry) {

        const url = QuickStart.create(urls, entry.platform, entry.model)
        if (url.toString() === "") return

        const uuid = HubController.addVM(url)
        if (uuid === "") return

        HubController.select(uuid)
        HubController.open()
    }

    function summary(names) {

        if (names.length === 0) return ""
        if (names.length === 1) return names[0]
        return names[0] + " and " + (names.length - 1) + " more"
    }

    DropArea {

        id: dropArea
        anchors.fill: parent

        onEntered: (drag) => {

            root.info = drag.hasUrls ? QuickStart.classify(drag.urls) : { amiga: 0, c64: 0, machines: 0, names: [] }
            root.stopTracking()
            amigaTiles.first = 0
            c64Tiles.first = 0

            if (root.hasMedia || root.info.machines > 0) {
                drag.accept(Qt.CopyAction)
            } else {
                drag.accepted = false
            }
        }

        onPositionChanged: (drag) => root.track(drag.x, drag.y)

        onExited: root.stopTracking()

        onDropped: (drop) => {

            // Media dropped outside of a model (e.g., on a chevron) are ignored
            if (root.hasMedia && !root.hovered) {
                root.stopTracking()
                drop.accepted = false
                return
            }

            const entry = root.hovered

            // Copied, as the drop event's list is gone once the handler returns
            const urls = []
            for (let i = 0; i < drop.urls.length; i++) urls.push(drop.urls[i].toString())
            root.stopTracking()
            drop.accept(Qt.CopyAction)

            if (root.hasMedia) {

                // Wait for the drop to finish, so the overlay fades out first
                Qt.callLater(root.launch, urls, entry)

            } else {

                // Machines go to the library, as they do on the sidebar
                for (const url of urls) HubController.addVM(url)
            }
        }
    }

    Rectangle {

        anchors.fill: parent
        color: "transparent"
        opacity: root.active ? 1.0 : 0.0
        visible: opacity > 0

        Behavior on opacity { NumberAnimation { duration: 200; easing.type: Easing.OutCubic } }

        ColumnLayout {

            anchors.centerIn: parent
            width: Math.min(parent.width - 40, 640)
            spacing: 24

            ColumnLayout {

                Layout.fillWidth: true
                spacing: 6

                SuText {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: root.hasMedia ? "Start in a New Machine" : "Add to the Library"
                    font.pixelSize: 24
                    font.bold: true
                    color: "white"
                }

                SuText {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideMiddle
                    text: root.hasMedia ? root.summary(root.info.names) : "Drop the virtual machine to add it to the sidebar."
                    color: "#bbffffff"
                }
            }

            Tiles {
                id: amigaTiles
                visible: root.info.amiga > 0
                header: "COMMODORE AMIGA"
                model: root.amigaModels
                target: root.hovered
                scrolling: root.scrollTiles === amigaTiles ? root.scrollDir : 0
            }

            Tiles {
                id: c64Tiles
                visible: root.info.c64 > 0
                header: "COMMODORE 64"
                model: root.c64Models
                target: root.hovered
                scrolling: root.scrollTiles === c64Tiles ? root.scrollDir : 0
            }

            SuText {
                Layout.fillWidth: true
                visible: root.hasMedia
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: Style.small
                color: "#88ffffff"
                text: (root.platform === "amiga"
                       ? "The machine runs the free AROS Kickstart replacement. Some programs need an original Kickstart, which can be added in the machine's settings."
                       : "The machine runs the free Open ROMs. Some programs need the original ROMs, which can be added in the machine's settings.")
                      + " The machine is saved in " + QuickStart.displayFolder + "."
            }
        }
    }
}
