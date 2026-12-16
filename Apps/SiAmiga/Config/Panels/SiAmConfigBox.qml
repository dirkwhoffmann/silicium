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
import Silicium.Assets
import Sulfur

// A label+combo(s) row (the row's own contents go in via the default
// property) paired with an info line describing the current selection.
ColumnLayout {

    id: box

    // Width of the row's label, to indent the InfoBox accordingly
    property int labelWidth: 70

    property string title: ""
    property string subtitle: ""

    // Lets a caller hide the InfoBox on its own (e.g. Slow/Fast Ram,
    // whose row stays visible at 0 KB but whose info line shouldn't).
    property bool showInfo: title !== ""

    default property alias content: row.data

    spacing: Style.mediumSpacing
    opacity: enabled ? 1.0 : 0.4

    RowLayout {
        id: row
        spacing: Style.smallSpacing
    }

    InfoBox {
        title: box.title
        subtitle: box.subtitle
        visible: box.showInfo
    }

    component InfoBox: RowLayout {

        property string title: ""
        property string subtitle: ""

        Layout.leftMargin: box.labelWidth + Style.smallSpacing
        spacing: Style.smallSpacing
        visible: title !== ""

        Image {
            source: Assets.iconUrl(Assets.RomPlain)
            Layout.preferredWidth: 36
            Layout.preferredHeight: 36
            fillMode: Image.PreserveAspectFit
        }

        ColumnLayout {
            spacing: 0
            SuLabel { text: title; color: Palette.primary; size: Size.regular; font.bold: false }
            SuLabel { text: subtitle; color: Palette.secondary; size: Size.small; visible: subtitle !== "" }
        }
    }
}
