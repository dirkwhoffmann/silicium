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
 * the files on a model (or anywhere else, which picks the recommended one)
 * creates a new machine with the files inside and starts it.
 */
Item {

    id: root

    // What is being dragged (see QuickStart::classify)
    property var info: ({ amiga: 0, c64: 0, machines: 0, names: [] })

    readonly property bool hasMedia: info.amiga + info.c64 > 0
    readonly property bool active: dropArea.containsDrag && (hasMedia || info.machines > 0)

    component Tiles : ColumnLayout {

        id: tiles

        property alias model: repeater.model
        property alias repeater: repeater
        property string header

        // The model the files would go to (see root.target)
        property var target

        Layout.alignment: Qt.AlignHCenter
        spacing: 10

        SuText {
            Layout.alignment: Qt.AlignHCenter
            text: tiles.header
            font.pixelSize: Style.small
            font.bold: true
            color: "#99ffffff"
        }

        RowLayout {

            Layout.alignment: Qt.AlignHCenter
            spacing: 20

            Repeater {

                id: repeater

                delegate: ColumnLayout {

                    required property var modelData
                    readonly property var entry: modelData

                    spacing: 6

                    OnboardingOption {

                        Layout.alignment: Qt.AlignHCenter
                        icon.source: Assets.iconUrl(entry.platform === "amiga" ? Assets.AmigaMonitor : Assets.C64Monitor)
                        text: entry.text
                        hoverEnabled: false
                        checked: tiles.target.platform === entry.platform && tiles.target.model === entry.model
                    }

                    SuText {
                        Layout.alignment: Qt.AlignHCenter
                        text: entry.hint
                        font.pixelSize: Style.small
                        color: "#99ffffff"
                    }
                }
            }
        }
    }

    // The tile under the mouse pointer, or null
    property var hovered: null

    readonly property var amigaModels: [
        { platform: "amiga", model: "a500",  text: "Amiga 500",  hint: "Most games" },
        { platform: "amiga", model: "a500+", text: "Amiga 500+", hint: "ECS games" },
        { platform: "amiga", model: "a1200", text: "Amiga 1200", hint: "AGA games" }
    ]

    readonly property var c64Models: [
        { platform: "c64", model: "c64",   text: "C64",       hint: "Most programs" },
        { platform: "c64", model: "c64ii", text: "C64 II",    hint: "Later board" },
        { platform: "c64", model: "early", text: "Early C64", hint: "First board" }
    ]

    // The model used when the files are dropped outside of a tile
    readonly property var recommended: info.amiga >= info.c64 ? amigaModels[0] : c64Models[0]

    // The model the files would go to if dropped now
    readonly property var target: hovered ?? recommended

    function tileAt(x, y) {

        for (const repeater of [amigaRepeater, c64Repeater]) {
            for (let i = 0; i < repeater.count; i++) {

                const tile = repeater.itemAt(i)
                if (!tile || !tile.visible) continue

                const p = tile.mapFromItem(dropArea, x, y)
                if (tile.contains(p)) return tile.entry
            }
        }
        return null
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
            root.hovered = null

            if (root.hasMedia || root.info.machines > 0) {
                drag.accept(Qt.CopyAction)
            } else {
                drag.accepted = false
            }
        }

        onPositionChanged: (drag) => root.hovered = root.hasMedia ? root.tileAt(drag.x, drag.y) : null

        onExited: root.hovered = null

        onDropped: (drop) => {

            const entry = root.target

            // Copied, as the drop event's list is gone once the handler returns
            const urls = []
            for (let i = 0; i < drop.urls.length; i++) urls.push(drop.urls[i].toString())
            root.hovered = null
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
        color: "#d8101018"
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
                target: root.target
            }

            Tiles {
                id: c64Tiles
                visible: root.info.c64 > 0
                header: "COMMODORE 64"
                model: root.c64Models
                target: root.target
            }

            SuText {
                Layout.fillWidth: true
                visible: root.hasMedia
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: Style.small
                color: "#88ffffff"
                text: (root.target.platform === "amiga"
                       ? "The machine runs the free AROS Kickstart replacement. Some programs need an original Kickstart, which can be added in the machine's settings."
                       : "The machine runs the free Open ROMs. Some programs need the original ROMs, which can be added in the machine's settings.")
                      + " The machine is saved in " + QuickStart.displayFolder + "."
            }
        }
    }

    // Exposed for the hit test
    property alias amigaRepeater: amigaTiles.repeater
    property alias c64Repeater: c64Tiles.repeater
}
