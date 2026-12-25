// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Shapes
import Sulfur

// A round gauge with a gap at the bottom, which contains the unit
Item {

    id: root

    // The displayed value, ranging from 0 to 1
    property real position: 0

    // Indicates that medium values are best
    property bool centered: false

    property string text: ""
    property string unit: ""

    readonly property var colors: centered
        ? ["#ff3b30", "#ff9500", "#ffcc00", "#34c759", "#ffcc00", "#ff9500", "#ff3b30"]
        : ["#34c759", "#ffcc00", "#ff9500", "#ff3b30"]

    // Geometry. The scale covers 270 degrees, starting at the lower left.
    readonly property real diameter: Math.min(width, height)
    readonly property real thickness: Math.max(4, diameter * 0.1)
    readonly property real ringRadius: (diameter - 1.4 * thickness) / 2

    // The marker moves smoothly between two values
    property real markerPosition: position
    Behavior on markerPosition { NumberAnimation { duration: 200 } }

    // Returns a color of the scale (0 = minimum, 1 = maximum)
    function scaleColor(value: real): color {

        const x = value * (colors.length - 1)
        const i = Math.min(Math.floor(x), colors.length - 2)
        const a = Qt.color(colors[i]), b = Qt.color(colors[i + 1]), t = x - i
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1)
    }

    // Describes the outline of the ring, including the round ends
    function ringPath(radius: real, thickness: real): string {

        const c = Math.SQRT1_2
        const o = radius + thickness / 2, i = radius - thickness / 2, e = thickness / 2

        return `M ${-o * c} ${o * c} A ${o} ${o} 0 1 1 ${o * c} ${o * c} `
             + `A ${e} ${e} 0 0 1 ${i * c} ${i * c} A ${i} ${i} 0 1 0 ${-i * c} ${i * c} `
             + `A ${e} ${e} 0 0 1 ${-o * c} ${o * c} Z`
    }

    Item {

        id: dial

        width: root.diameter
        height: root.diameter
        anchors.centerIn: parent

        Shape {

            // The origin is the center of the gauge
            x: dial.width / 2
            y: dial.height / 2
            preferredRendererType: Shape.CurveRenderer

            ShapePath {

                strokeWidth: -1
                fillGradient: ConicalGradient {

                    // Runs counterclockwise from the middle of the gap
                    angle: 270

                    GradientStop { position: 0.125; color: root.scaleColor(1) }
                    GradientStop { position: 0.250; color: root.scaleColor(5 / 6) }
                    GradientStop { position: 0.375; color: root.scaleColor(4 / 6) }
                    GradientStop { position: 0.500; color: root.scaleColor(3 / 6) }
                    GradientStop { position: 0.625; color: root.scaleColor(2 / 6) }
                    GradientStop { position: 0.750; color: root.scaleColor(1 / 6) }
                    GradientStop { position: 0.875; color: root.scaleColor(0) }
                }

                PathSvg { path: root.ringPath(root.ringRadius, root.thickness) }
            }
        }

        // Marker
        Rectangle {

            readonly property real angle: (135 + 270 * root.markerPosition) * Math.PI / 180

            width: 1.4 * root.thickness
            height: width
            radius: width / 2
            x: dial.width / 2 + root.ringRadius * Math.cos(angle) - radius
            y: dial.height / 2 + root.ringRadius * Math.sin(angle) - radius
            color: Palette.primary
            border.color: Palette.surface
            border.width: Math.max(1.5, root.thickness * 0.2)
            visible: root.text !== ""
        }

        SuLabel {

            anchors.centerIn: parent
            width: 2 * root.ringRadius - 2 * root.thickness
            horizontalAlignment: Text.AlignHCenter
            text: root.text
            font.pixelSize: Math.max(8, root.diameter * 0.26)
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
        }

        SuLabel {

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            text: root.unit
            font.pixelSize: Math.max(8, root.diameter * 0.12)
            color: Palette.secondary
        }
    }
}
