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
import Sulfur

// The server icon in the status bar. A click opens a menu with the servers,
// which are declared as child items (see ServerMenuItem).
StatusIcon {

    id: root

    default property alias servers: column.data

    onClicked: popup.open()

    Popup {

        id: popup

        y: -height - Style.smallSpacing
        x: root.width - width
        padding: Style.smallSpacing
        modal: true
        dim: false
        focus: true
        closePolicy: Popup.CloseOnPressOutside | Popup.CloseOnEscape

        background: Rectangle {

            color: Qt.alpha(Palette.background, 0.96)
            radius: Style.radius
            border.color: Palette.surfaceBorder
            border.width: 1
        }

        contentItem: ColumnLayout {

            id: column
            spacing: 0
        }
    }
}
