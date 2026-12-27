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

/* The background of a button that shares its frame with others (see
 * SuSegmentedControl and SuBarGroup). A selected segment is filled with the
 * accent color. The others show the frame behind them and are separated by thin
 * dividers.
 */
Item {

    id: root

    property bool selected: false
    property bool down: false

    // Whether unselected segments get darker while they are pressed
    property bool showPressed: false

    // Position in the frame. Only the outer corners are rounded.
    property bool first: false
    property bool last: false

    // Whether the segment to the right is selected
    property bool nextSelected: false

    // Covers the border of the frame and the adjacent dividers, so that the
    // selection has an accent-colored edge
    SuFill {

        anchors.fill: parent
        visible: root.selected

        color: root.down ? Palette.accentElevated : Palette.accent
        borderColor: root.down ? Palette.accent : Palette.accentElevated

        topLeftRadius: root.first ? Style.radius : 0
        bottomLeftRadius: root.first ? Style.radius : 0
        topRightRadius: root.last ? Style.radius : 0
        bottomRightRadius: root.last ? Style.radius : 0
    }

    // Covers the divider on the left, which belongs to the previous segment
    SuFill {

        anchors.fill: parent
        anchors.leftMargin: root.first ? 0 : -1
        visible: root.showPressed && root.down && !root.selected

        color: Palette.widgetElevated

        topLeftRadius: root.first ? Style.radius : 0
        bottomLeftRadius: root.first ? Style.radius : 0
        topRightRadius: root.last ? Style.radius : 0
        bottomRightRadius: root.last ? Style.radius : 0
    }

    // The divider to the next segment. There is none next to a selected
    // segment, which has its own border.
    Rectangle {

        visible: !root.last && !root.selected && !root.nextSelected
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 1
        color: Palette.widgetBorder
    }
}
