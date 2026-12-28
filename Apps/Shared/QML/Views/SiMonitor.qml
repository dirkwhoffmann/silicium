// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import Silicium.Assets

/* A picture of a monitor that shows the logo of a platform.
 *
 * The monitor and the logos are separate images. All logos have been drawn for
 * the monitor image in its original size, so both are scaled by the same factor.
 */
Item {

    id: root

    // The platform whose logo is shown ("amiga", "atari", or "c64")
    property string platform: ""

    implicitWidth: monitor.implicitWidth
    implicitHeight: monitor.implicitHeight

    // Draws both images into a single layer. Otherwise, the monitor would shine
    // through the logo if the item is translucent.
    layer.enabled: true

    Image {

        id: monitor
        anchors.fill: parent
        source: Assets.iconUrl(Assets.Monitor)
        fillMode: Image.PreserveAspectFit
        mipmap: true
    }

    Image {

        readonly property real factor: monitor.implicitWidth > 0 ? monitor.paintedWidth / monitor.implicitWidth : 0

        // The center of the screen, relative to the center of the monitor image
        anchors.centerIn: monitor
        anchors.horizontalCenterOffset: 14 * factor
        anchors.verticalCenterOffset: -54 * factor

        width: implicitWidth * factor
        height: implicitHeight * factor
        source: root.platform === "amiga" ? Assets.iconUrl(Assets.OverlayAmiga) :
                root.platform === "atari" ? Assets.iconUrl(Assets.OverlayAtari) :
                root.platform === "c64"   ? Assets.iconUrl(Assets.OverlayC64) : ""
        mipmap: true
    }
}
