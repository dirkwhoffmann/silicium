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

/* A bulleted list, used by the Summary panels. Entries are either strings or
 * maps with a 'text' and a 'warning' flag. Warnings are drawn in the status
 * color.
 */
ColumnLayout {

    id: features

    property var items: []

    spacing: Style.mediumSpacing
    Layout.alignment: Qt.AlignTop

    Repeater {

        model: features.items

        RowLayout {

            id: entry

            required property var modelData
            readonly property color color: modelData.warning ? Palette.statusWarning : Palette.primary

            spacing: Style.smallSpacing
            Layout.fillWidth: true

            SuLabel {
                Layout.alignment: Qt.AlignTop
                text: "\u2022"
                color: entry.color
            }
            SuLabel {
                Layout.fillWidth: true
                text: typeof entry.modelData === "string" ? entry.modelData : entry.modelData.text
                color: entry.color
                wrapMode: Text.WordWrap
            }
        }
    }
}
