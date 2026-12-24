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

DropOverlay {

    id: root

    readonly property SiC64Controller controller: SiC64Controller
    required property SiC64Window window

    readonly property SiC64ConfigController config: controller.configController

    function insertDroppedDisk(driveNr, url) {

        window.chooseMedium(url, controller.media.diskSuffixes, function (medium) {
            window.actions.proceedWithUnsavedFloppyDisk(driveNr, function () {
                controller.media.insertDisk(driveNr, medium)
            })
        })
    }

    Action {

        id: drive8Action
        text: "Drive 8"
        icon.source: Assets.iconUrl(Assets.Drop525)
        enabled: accepts(controller.media.diskSuffixes) &&
                 root.config.DRIVE8_CONNECTED
        onTriggered: {
            console.log("Drop zone 1 action triggered")
            root.insertDroppedDisk(8, path)
        }
    }

    Action {

        id: drive9Action
        text: "Drive 9"
        enabled: accepts(controller.media.diskSuffixes) &&
                 root.config.DRIVE9_CONNECTED
        icon.source: Assets.iconUrl(Assets.Drop525)

        onTriggered: {
            console.log("Drop zone 2 action triggered")
            root.insertDroppedDisk(9, path)
        }
    }

    Action {

        id: memoryAction
        text: "Memory"
        enabled: accepts(controller.media.programSuffixes)
        icon.source: Assets.iconUrl(Assets.DropMem)

        onTriggered: {
            console.log("Drop zone 3 action triggered")
            window.chooseMedium(path, controller.media.programSuffixes, (url) => controller.media.flash(url))
        }
    }

    Action {

        id: expansionAction
        text: "Expansion"
        enabled: accepts(controller.media.cartridgeSuffixes)
        icon.source: Assets.iconUrl(Assets.DropCrt)

        onTriggered: {
            console.log("Drop zone 4 action triggered")
            window.chooseMedium(path, controller.media.cartridgeSuffixes, (url) => controller.media.attachCartridge(url))
        }
    }

    Action {

        id: datasetteAction
        text: "Datasette"
        enabled: accepts(controller.media.tapeSuffixes) && root.config.DAT_CONNECT
        icon.source: Assets.iconUrl(Assets.DropTape)

        onTriggered: {
            console.log("Drop zone 5 action triggered")
            window.chooseMedium(path, controller.media.tapeSuffixes, (url) => controller.media.insertTape(url))
        }
    }

    actions: [drive8Action, drive9Action, memoryAction, expansionAction, datasetteAction]
}
