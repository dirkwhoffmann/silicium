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
    required property Si2600Window window

    Action {

        id: cartridgeAction
        text: "Cartridge"
        icon.source: Assets.iconUrl(Assets.DropCrt)
        enabled: root.accepts(root.atari.media.cartridgeSuffixes)
        onTriggered: root.window.chooseMedium(root.path, root.atari.media.cartridgeSuffixes, (url) => root.atari.media.attachCartridge(url))
    }

    actions: [cartridgeAction]
}
