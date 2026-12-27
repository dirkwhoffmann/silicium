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
import QtQuick.Effects
import Silicium.Controllers
import Sulfur

// Slide-down variant of the virtual C64 keyboard. Instead of opening in a
// separate window, the keyboard drops down from the top edge of the
// emulator window. Pressing a key with the left mouse button dismisses the
// sheet; pressing it with the right mouse button (which toggles a key
// without releasing it) leaves the sheet open.

Item {

    id: root

    readonly property SiC64Controller controller: SiC64Controller
    property bool shown: false

    // Top edge the sheet slides down from. Set to the canvas top (below the
    // toolbar / menu bar) so the sheet tucks under them rather than being
    // overlapped by them.
    property real slideTop: 0

    width: panel.implicitWidth + 2 * Style.largeSpacing
    height: panel.implicitHeight + 2 * Style.largeSpacing

    /* How far the sheet has slid out (0 = hidden, 1 = shown). Only this is
     * animated, not y itself: y also follows slideTop, which jumps when the
     * toolbar is shown or hidden, and a hidden sheet must not slide along.
     */
    property real reveal: shown ? 1 : 0

    y: slideTop - height + reveal * (height - 1)
    visible: reveal > 0

    Behavior on reveal {

        NumberAnimation {

            duration: 500
            easing.type: Easing.InOutQuad
        }
    }

    Rectangle {

        anchors.fill: parent
        color: Palette.background
        topLeftRadius: 0
        topRightRadius: 0
        bottomLeftRadius: Style.radius
        bottomRightRadius: Style.radius
        border.width: 1
        border.color: Palette.backgroundBorder

        layer.enabled: true
        layer.effect: MultiEffect {

            shadowEnabled: true
            shadowColor: "#60000000"
            blurMax: 64
            shadowBlur: 1.0
            shadowVerticalOffset: 10
        }

        // Absorb clicks so they don't fall through to the emulator canvas
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.LeftButton | Qt.RightButton }
    }

    SiC64KeyboardPanel {

        id: panel

        anchors.centerIn: parent

        onKeyActivated: function(button) {

            if (button === Qt.LeftButton) root.shown = false
        }
    }
}
