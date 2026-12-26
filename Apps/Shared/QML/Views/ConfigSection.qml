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
import Silicium.Preferences
import Sulfur

Pane {

    id: root

    property bool debug: Preferences.qtDebug
    property alias header: category.text
    property int size: 0

    // Height of the spacer below the content. With the default value of -1, the
    // section and the spacer take up all the remaining vertical space. With 0,
    // the spacer is hidden, which also removes the layout spacing before it.
    property int spacerHeight: -1
    property bool checkable: false
    property alias checked: checkbox.checked
    // Whether the check box can be clicked
    property bool checkEnabled: true
    // If set, a warning symbol with this tooltip is shown next to the header
    property string warning: ""
    property alias layout: mainLayout
    property alias rowSpacing: accessoryContainer.spacing
    default property alias content: accessoryContainer.data

    implicitWidth: mainLayout.implicitWidth
    implicitHeight: mainLayout.implicitHeight + topPadding + bottomPadding
    Layout.preferredWidth: root.implicitWidth
    Layout.preferredHeight: root.implicitHeight
    Layout.fillWidth: true
    Layout.fillHeight: root.spacerHeight < 0
    Layout.alignment: Qt.AlignTop

    clip: true

    background: Rectangle {
        color: debug ? "#3000ff00" : "transparent"
    }

    signal clicked()

    ColumnLayout {

        id: mainLayout
        anchors.fill: parent
        anchors.topMargin: 0
        spacing: Style.mediumTextSpacing

        //
        // Header
        //

        RowLayout {

            spacing: Style.smallSpacing
            Layout.preferredHeight: category.implicitHeight
            Layout.fillHeight: false

            SuCheckBox {

                id: checkbox
                visible: root.checkable
                enabled: root.enabled && root.checkEnabled
                Layout.fillWidth: false
                Layout.alignment: Qt.AlignVCenter
                onClicked: root.clicked()
            }

            SuText {

                id: category
                Layout.alignment: Qt.AlignVCenter
                color: Palette.tertiary
                font.bold: true
                font.pixelSize: Style.regular
                horizontalAlignment: Text.AlignLeft
                elide: Text.ElideRight
            }

            // The symbol is higher than the text. The wrapper has no height, which
            // keeps the symbol from enlarging the header.
            Item {

                Layout.preferredWidth: warningSymbol.implicitWidth
                Layout.alignment: Qt.AlignVCenter

                SuWarning {

                    id: warningSymbol
                    anchors.centerIn: parent
                    active: root.warning !== ""
                    text: root.warning
                }
            }

            HSpacer {}
        }

        //
        // Injected children
        //

        ColumnLayout {

            id: accessoryContainer
            visible: children.length > 0
            spacing: Style.smallSpacing
        }

        VSpacer {
            size: root.spacerHeight
            visible: root.spacerHeight !== 0
        }
    }
}