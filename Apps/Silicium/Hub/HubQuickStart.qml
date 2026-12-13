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
    property var info: ({ amiga: 0, c64: 0, atari: 0, machines: 0, names: [] })

    readonly property bool hasMedia: info.amiga + info.c64 + info.atari > 0
    readonly property bool active: dropArea.containsDrag && (hasMedia || info.machines > 0)

    // A grid of models, laid out as on the onboarding pages
    component Tiles : ColumnLayout {

        id: tiles

        property alias model: repeater.model
        property string header

        // The model under the mouse pointer, or null
        property var target

        // The edge length of a tile (see root.tileSize)
        property real tileSize: 136

        // Exposed for the hit test
        readonly property alias repeater: repeater

        Layout.alignment: Qt.AlignHCenter
        spacing: 10

        SuText {
            Layout.alignment: Qt.AlignHCenter
            text: tiles.header
            font.pixelSize: Style.small
            font.bold: true
            color: "#99ffffff"
        }

        GridLayout {

            Layout.alignment: Qt.AlignHCenter
            columns: Math.min(repeater.count, 4)
            columnSpacing: 20
            rowSpacing: 20

            Repeater {

                id: repeater

                delegate: OnboardingOption {

                    required property var modelData
                    readonly property var entry: modelData

                    Layout.preferredWidth: tiles.tileSize
                    Layout.preferredHeight: tiles.tileSize
                    labelSize: Math.max(9, Math.round(Style.large * tiles.tileSize / 136))
                    icon.source: Assets.iconUrl(entry.platform === "amiga" ? Assets.AmigaMonitor
                                                : entry.platform === "atari" ? Assets.AtariMonitor : Assets.C64Monitor)
                    text: entry.text
                    hoverEnabled: false
                    checked: !!tiles.target && tiles.target.platform === entry.platform && tiles.target.model === entry.model
                }
            }
        }
    }

    // The tile under the mouse pointer, or null
    property var hovered: null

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

    // The Atari consoles differ in the TV standard only
    readonly property var atariModels: [
        { platform: "atari", model: "auto",  text: "Automatic" },
        { platform: "atari", model: "ntsc",  text: "NTSC"      },
        { platform: "atari", model: "pal",   text: "PAL"       },
        { platform: "atari", model: "secam", text: "SECAM"     }
    ]

    // The number of tile rows shown
    readonly property int rows: (info.amiga > 0 ? Math.ceil(amigaModels.length / 4) : 0)
                                + (info.c64 > 0 ? Math.ceil(c64Models.length / 4) : 0)
                                + (info.atari > 0 ? Math.ceil(atariModels.length / 4) : 0)

    // Tiles shrink if the canvas is too small to show them all at full size.
    // The constant is the room taken by the texts and the spacing around them.
    readonly property real tileSize: Math.max(64, Math.min(136,
        (Math.min(width - 40, 640) - 3 * 20) / 4,
        (height - 220 - (rows - 1) * 20) / Math.max(rows, 1)))

    // The platform the footer describes
    readonly property string platform: hovered ? hovered.platform : (info.amiga > 0 && info.amiga >= info.c64 ? "amiga" : info.c64 > 0 ? "c64" : "atari")

    function inside(item, x, y) {

        return item.visible && item.contains(item.mapFromItem(dropArea, x, y))
    }

    // Updates the hovered tile for a drag position
    function track(x, y) {

        hovered = null
        if (!hasMedia) return

        for (const tiles of [amigaTiles, c64Tiles, atariTiles]) {

            if (!tiles.visible) continue

            for (let i = 0; i < tiles.repeater.count; i++) {

                const tile = tiles.repeater.itemAt(i)
                if (tile && inside(tile, x, y)) { hovered = tile.entry; return }
            }
        }
    }

    function stopTracking() {

        hovered = null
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

            root.info = drag.hasUrls ? QuickStart.classify(drag.urls) : { amiga: 0, c64: 0, atari: 0, machines: 0, names: [] }
            root.stopTracking()

            if (root.hasMedia || root.info.machines > 0) {
                drag.accept(Qt.CopyAction)
            } else {
                drag.accepted = false
            }
        }

        onPositionChanged: (drag) => root.track(drag.x, drag.y)

        onExited: root.stopTracking()

        onDropped: (drop) => {

            // Media dropped outside of a model are ignored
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
                tileSize: root.tileSize
            }

            Tiles {
                id: c64Tiles
                visible: root.info.c64 > 0
                header: "COMMODORE 64"
                model: root.c64Models
                target: root.hovered
                tileSize: root.tileSize
            }

            Tiles {
                id: atariTiles
                visible: root.info.atari > 0
                header: "ATARI 2600"
                model: root.atariModels
                target: root.hovered
                tileSize: root.tileSize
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
                       : root.platform === "atari"
                       ? "By default, the TV standard is detected from the game."
                       : "The machine runs the free Open ROMs. Some programs need the original ROMs, which can be added in the machine's settings.")
                      + " The machine is saved in " + QuickStart.displayFolder + "."
            }
        }
    }
}
