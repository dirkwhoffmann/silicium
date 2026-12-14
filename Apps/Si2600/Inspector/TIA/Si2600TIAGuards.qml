// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts
import Sulfur

// Padlock and eye of a TIA register. The padlock write-protects the register, the
// eye pauses the emulator when the register is written.
RowLayout {

    id: root

    required property var tia
    required property var registers
    required property int nr

    readonly property var v: registers[nr]

    spacing: Style.tinySpacing

    SuSymbol {

        enabled: true
        size: Size.small
        symbol: root.v.locked ? "lock" : "lock_open_right"
        color: root.v.locked ? Palette.accent : Palette.disabled
        onClicked: root.tia.toggleLock(root.nr)

        SuToolTip { text: qsTr("Protect %1 from being written").arg(root.v.name) }
    }
    SuSymbol {

        enabled: true
        size: Size.small
        symbol: root.v.watched ? "visibility" : "visibility_off"
        color: root.v.watched ? Palette.accent : Palette.disabled
        onClicked: root.tia.toggleWatch(root.nr)

        SuToolTip { text: qsTr("Pause when %1 is written").arg(root.v.name) }
    }
}
