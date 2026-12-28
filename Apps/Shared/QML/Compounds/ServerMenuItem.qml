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

// A server in the server menu (see ServerMenu)
Rectangle {

    id: root

    required property string label

    // The state of the server
    required property string stateName
    required property url led

    // Emitted when the user wants to switch the server on or off
    signal toggled()

    implicitWidth: Math.max(180, rowLayout.implicitWidth + 2 * Style.mediumSpacing)
    implicitHeight: 28
    radius: Style.radius
    color: rowMouse.containsMouse ? Qt.alpha(Palette.accent, 0.15) : "transparent"

    RowLayout {

        id: rowLayout

        anchors.fill: parent
        anchors.leftMargin: Style.mediumSpacing
        anchors.rightMargin: Style.mediumSpacing
        spacing: Style.smallSpacing

        Image {

            source: root.led
            sourceSize.width: 12 * Screen.devicePixelRatio
            sourceSize.height: 12 * Screen.devicePixelRatio
            Layout.preferredWidth: 12
            Layout.preferredHeight: 12
        }

        SuText {

            text: root.label
            font.pixelSize: Style.small
            color: Palette.primary
            Layout.fillWidth: true
        }

        SuText {

            text: root.stateName
            font.pixelSize: Style.tiny
            color: Palette.tertiary
        }
    }

    MouseArea {

        id: rowMouse

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled()
    }
}
