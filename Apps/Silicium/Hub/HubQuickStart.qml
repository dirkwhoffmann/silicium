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
 * dragged onto the canvas. Dropping them anywhere creates a new machine with
 * the files inside and starts it. The machine is set up as the platform's quick
 * start setting says (Settings > Emulators). Holding down the Option key while
 * dragging shows the models instead, so that a different one can be picked for
 * a single drop. Virtual machines are added to the library.
 */
Item {

    id: root

    // The result of QuickStart::classify if nothing useful is being dragged
    readonly property var nothing: ({ amiga: 0, c64: 0, atari: 0, discs: 0, discModel: "", machines: 0, names: [], error: "" })

    // What is being dragged (see QuickStart::classify)
    property var info: root.nothing

    readonly property bool hasMedia: info.amiga + info.c64 + info.atari > 0
    readonly property bool active: dropArea.containsDrag && (hasMedia || info.machines > 0 || failed)

    // Set if there is nothing to use, because an archive or a folder can't be read
    readonly property bool failed: !hasMedia && info.machines === 0 && info.error !== ""

    // Set while the Option key is held down during a drag
    property bool choosing: false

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
            columns: Math.min(repeater.count, root.columns)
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
                    icon.source: root.monitorIcon(entry.platform)
                    text: entry.text
                    hoverEnabled: false
                    checked: !!tiles.target && tiles.target.platform === entry.platform && tiles.target.model === entry.model
                }
            }
        }
    }

    // The tile under the mouse pointer, or null
    property var hovered: null

    // The models a quick start can create (see QuickStart::models)
    function modelsOf(platform, disc = false) {

        return QuickStart.models(platform, disc).map(m => ({ platform: platform, model: m.value, text: m.text }))
    }

    readonly property var amigaModels: modelsOf("amiga")
    readonly property var discModels: modelsOf("amiga", true)
    readonly property var c64Models: modelsOf("c64")
    readonly property var atariModels: modelsOf("atari")

    // The platform a drop starts: the one most of the files belong to
    readonly property string platform: info.amiga > 0 && info.amiga >= info.c64 && info.amiga >= info.atari ? "amiga"
                                       : info.c64 > 0 && info.c64 >= info.atari ? "c64" : "atari"

    // The number of files belonging to other platforms, which a drop skips
    readonly property int skipped: info.amiga + info.c64 + info.atari - info[platform]

    // A compact disc runs on a CD32 or a CDTV only
    readonly property bool hasDisc: platform === "amiga" && info.discs > 0

    // It isn't known yet which one
    readonly property bool unknownModel: hasDisc && !hovered && info.discModel === ""

    // The models to choose from
    readonly property var choices: hasDisc ? discModels
                                   : platform === "amiga" ? amigaModels
                                   : platform === "atari" ? atariModels : c64Models

    // The machine a drop creates (see QuickStart::launchSetting)
    readonly property var setting: {

        QuickStart.revision
        return QuickStart.launchSetting(platform, hovered ? hovered.model : hasDisc ? info.discModel : "", hasDisc)
    }

    // The number of tile columns and rows shown while choosing
    readonly property int columns: choices.length > 8 ? 5 : 4
    readonly property int rows: Math.ceil(choices.length / columns)

    // Tiles shrink if the canvas is too small to show them all at full size.
    // The constant is the room taken by the texts and the spacing around them.
    readonly property real tileSize: Math.max(64, Math.min(136,
        (Math.min(width - 40, 640) - (columns - 1) * 20) / columns,
        (height - 260 - (rows - 1) * 20) / Math.max(rows, 1)))

    function monitorIcon(platform) {

        return Assets.iconUrl(platform === "amiga" ? Assets.AmigaMonitor
                              : platform === "atari" ? Assets.AtariMonitor : Assets.C64Monitor)
    }

    // Describes the machine a drop creates
    function machineText() {

        // A packed disc has to be unpacked to find out
        if (unknownModel) return "a CD32 or CDTV with the original ROMs"

        if (platform === "atari") {

            return setting.model === "auto" ? "an Atari 2600" : "an Atari 2600 (" + setting.modelText + ")"
        }
        return (/^[AEIOU]/.test(setting.modelText) ? "an " : "a ") + setting.modelText + " with the " + setting.romText
    }

    function inside(item, x, y) {

        return item.visible && item.contains(item.mapFromItem(dropArea, x, y))
    }

    // Updates the hovered tile for a drag position
    function track(x, y) {

        choosing = hasMedia && QuickStart.optionKeyDown()
        hovered = null
        if (!choosing) return

        for (let i = 0; i < tiles.repeater.count; i++) {

            const tile = tiles.repeater.itemAt(i)
            if (tile && inside(tile, x, y)) { hovered = tile.entry; return }
        }
    }

    function stopTracking() {

        hovered = null
        choosing = false
    }

    Connections {

        target: QuickStart
        function onCreated(url) { root.start(url) }
    }

    function start(url) {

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
        enabled: !QuickStart.busy

        onEntered: (drag) => {

            root.info = drag.hasUrls ? QuickStart.classify(drag.urls) : root.nothing
            root.stopTracking()

            if (root.hasMedia || root.info.machines > 0 || root.failed) {

                // Original Roms may have been added since the last drop
                if (root.hasMedia) QuickStart.scanRoms()
                drag.accept(Qt.CopyAction)
                root.track(drag.x, drag.y)

            } else {

                drag.accepted = false
            }
        }

        onPositionChanged: (drag) => root.track(drag.x, drag.y)

        onExited: root.stopTracking()

        onDropped: (drop) => {

            // While choosing, media dropped outside of a model are ignored
            if (root.hasMedia && root.choosing && !root.hovered) {
                root.stopTracking()
                drop.accepted = false
                return
            }

            const platform = root.platform
            const model = root.hovered ? root.hovered.model : ""

            // Copied, as the drop event's list is gone once the handler returns
            const urls = []
            for (let i = 0; i < drop.urls.length; i++) urls.push(drop.urls[i].toString())
            root.stopTracking()
            drop.accept(Qt.CopyAction)

            if (root.hasMedia) {

                // Wait for the drop to finish, so the overlay fades out first
                Qt.callLater(QuickStart.createAsync, urls, platform, model)

            } else if (root.info.machines > 0) {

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
                    text: root.failed ? "Can't Be Used" : root.hasMedia ? "Start in a New Machine" : "Add to the Library"
                    font.pixelSize: 24
                    font.bold: true
                    color: "white"
                }

                SuText {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideMiddle
                    text: root.failed ? root.info.error : root.hasMedia ? root.summary(root.info.names) : "Drop the virtual machine to add it to the sidebar."
                    color: "#bbffffff"
                }
            }

            // The drop card: the machine a drop creates
            Rectangle {

                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: Math.min(parent.width, 480)
                Layout.preferredHeight: card.implicitHeight + 48
                visible: root.hasMedia && !root.choosing
                radius: 16
                color: "#22ffffff"
                border.color: "#66ffffff"
                border.width: 2

                ColumnLayout {

                    id: card
                    anchors.centerIn: parent
                    width: parent.width - 48
                    spacing: 12

                    Image {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 96
                        Layout.preferredHeight: 96
                        source: root.monitorIcon(root.platform)
                        sourceSize: Qt.size(192, 192)
                        fillMode: Image.PreserveAspectFit
                    }

                    SuText {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: "Drop to start on " + root.machineText()
                        font.pixelSize: Style.large
                        font.bold: true
                        color: "white"
                    }

                    SuText {
                        Layout.fillWidth: true
                        visible: root.skipped > 0
                        horizontalAlignment: Text.AlignHCenter
                        text: root.skipped === 1 ? "1 file for another platform will be skipped"
                                                 : root.skipped + " files for other platforms will be skipped"
                        color: "#bbffffff"
                    }
                }
            }

            Tiles {
                id: tiles
                visible: root.hasMedia && root.choosing
                header: root.platform === "amiga" ? "COMMODORE AMIGA" : root.platform === "atari" ? "ATARI 2600" : "COMMODORE 64"
                model: root.choices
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
                text: (root.choosing ? "Drop on a model to start " + (root.platform === "atari" ? "the game" : "with the " + root.setting.romText) + "."
                      : root.hasDisc ? (root.unknownModel ? "The machine" : "The " + root.setting.modelText) + " needs its original ROMs. Hold down Option to pick a different model."
                                     : "The machine can be changed in Settings > Emulators. Hold down Option to pick a different model.")
                      + " The machine is saved in " + QuickStart.displayFolder + "."
            }
        }
    }

    // Shown while a disc is unpacked
    SuBusyDialog {

        active: QuickStart.busy
    }
}
