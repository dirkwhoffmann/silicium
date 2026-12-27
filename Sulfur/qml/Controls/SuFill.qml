// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import Sulfur

// The filled area of a push button: a gradient with a border
Rectangle {

    id: root

    property color borderColor: Palette.widgetBorder

    color: Palette.widget
    radius: Style.radius

    border.color: root.borderColor
    border.width: 1

    gradient: Gradient {

        GradientStop {
            position: 0.0
            color: root.color.lighter(1.4)
        }
        GradientStop {
            position: 1.0
            color: root.color.darker(1.05)
        }
    }
}
