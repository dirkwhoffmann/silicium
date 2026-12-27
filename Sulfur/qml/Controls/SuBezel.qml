// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Effects
import Sulfur

/* The frame of a push button: a filled area with a bevel and a shadow. Child
 * items are drawn inside the frame, beneath the bevel.
 */
SuFill {

    id: root

    // If false, the bevel and the shadow are omitted
    property bool raised: true

    default property alias content: container.data

    //
    // Drop Shadow
    //

    layer.enabled: raised
    layer.effect: MultiEffect {

        shadowEnabled: true
        shadowColor: "#40000000"
        shadowBlur: 0.1
        shadowVerticalOffset: 1
        shadowHorizontalOffset: 1
    }

    //
    // Content
    //

    Item {

        id: container
        anchors.fill: parent
    }

    //
    // Bevel
    //

    Rectangle {

        visible: root.raised
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 1
        anchors.leftMargin: 4
        anchors.rightMargin: 4
        height: 1
        color: "#80ffffff"
    }
}
