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

// The frame of a push button: a gradient with a border, a bevel and a shadow
Rectangle {

    id: root

    property color borderColor: Palette.widgetBorder

    color: Palette.widget
    radius: Style.radius

    //
    // Border
    //

    border.color: root.borderColor
    border.width: 1

    //
    // Main Gradient
    //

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

    //
    // Drop Shadow
    //

    layer.enabled: true
    layer.effect: MultiEffect {

        shadowEnabled: true
        shadowColor: "#40000000"
        shadowBlur: 0.1
        shadowVerticalOffset: 1
        shadowHorizontalOffset: 1
    }

    //
    // Bevel
    //

    Rectangle {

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
