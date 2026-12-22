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
import Silicium.Assets
import Silicium.Controllers

DropOverlay {

    id: root

    readonly property Si2600Controller atari: Si2600Controller

    Action {

        id: cartridgeAction
        text: "Cartridge"
        icon.source: Assets.iconUrl(Assets.DropCrt)
        enabled: ["a26", "bin"].includes(root.extension)
        onTriggered: root.atari.media.attachCartridge(root.path)
    }

    Action {

        id: snapshotAction
        text: "Snapshot"
        icon.source: Assets.iconUrl(Assets.DropMem)
        enabled: root.extension === "tiasnap"
        onTriggered: root.atari.media.loadSnapshot(root.path)
    }

    actions: [cartridgeAction, snapshotAction]
}
