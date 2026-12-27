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
import Silicium.Assets
import Silicium.Preferences
import Sulfur

/* Shows the most important components of the app and their licenses. The list on
 * the left is taken from Assets/licenses/credits.json. The license text of the
 * selected item is shown on the right.
 *
 * The complete list of all components is located in THIRD-PARTY.md.
 */
SiWindow {

    id: root

    // All items in a flat list. Each item knows the title of its section.
    property var items: []

    readonly property var item: items[list.currentIndex] ?? {}

    // Follow the user's theme, even if opened from the About window (always dark)
    Palette.appearance: Preferences.appearance
    Palette.theme: Preferences.colorTheme

    titleText: qsTr("Credits")
    visible: false
    width: 760
    height: 480 + titleBarInset
    minimumWidth: 560
    minimumHeight: 320

    // Brings the window to the front
    function open() {

        show()
        raise()
        requestActivate()
    }

    // The files are not read before the window is opened for the first time
    onVisibleChanged: {

        if (!visible || items.length > 0) return

        const result = []
        for (const section of JSON.parse(Assets.license("credits.json"))) {
            for (const item of section.items) result.push(Object.assign({ section: section.title }, item))
        }
        items = result
        list.currentIndex = 0
    }

    Shortcut {

        sequences: ["Escape", StandardKey.Close]
        onActivated: root.close()
    }

    RowLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.mediumSpacing

        //
        // List
        //

        Rectangle {

            Layout.preferredWidth: 220
            Layout.fillHeight: true
            color: Palette.surface
            radius: Style.radius

            ListView {

                id: list

                anchors.fill: parent
                anchors.margins: Style.smallSpacing
                clip: true
                focus: true
                model: root.items
                boundsBehavior: Flickable.StopAtBounds
                highlightMoveDuration: 0
                keyNavigationEnabled: true

                ScrollBar.vertical: ScrollBar { }

                delegate: Column {

                    id: entry

                    required property int index
                    required property var modelData
                    readonly property bool selected: ListView.isCurrentItem

                    width: ListView.view.width

                    // The title of the section is shown above its first item
                    SuText {

                        visible: entry.index === 0 ||
                            root.items[entry.index - 1].section !== entry.modelData.section
                        topPadding: entry.index === 0 ? Style.smallSpacing : Style.largeSpacing
                        bottomPadding: Style.smallSpacing
                        leftPadding: Style.mediumSpacing
                        text: entry.modelData.section
                        font.bold: true
                        color: Palette.secondary
                    }

                    ItemDelegate {

                        width: parent.width
                        height: 26
                        leftPadding: Style.mediumSpacing
                        rightPadding: Style.mediumSpacing

                        background: Rectangle {

                            color: entry.selected ? Palette.accent : "transparent"
                            radius: Style.radius
                        }

                        contentItem: SuText {

                            text: entry.modelData.name
                            color: entry.selected ? Palette.accentText : Palette.primary
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }

                        onClicked: {

                            list.currentIndex = entry.index
                            list.forceActiveFocus()
                        }
                    }
                }
            }
        }

        //
        // Details
        //

        ColumnLayout {

            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Style.mediumSpacing

            SiBox {

                Layout.fillWidth: true
                spacing: Style.smallSpacing

                SuText {

                    Layout.fillWidth: true
                    text: root.item.name ?? ""
                    font.pixelSize: Style.large
                    font.bold: true
                    elide: Text.ElideRight
                }

                SuText {

                    Layout.fillWidth: true
                    text: root.item.copyright ?? ""
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                }

                SuText {

                    Layout.fillWidth: true
                    visible: text !== ""
                    text: root.item.license ? qsTr("License: %1").arg(root.item.license) : ""
                    wrapMode: Text.WordWrap
                }

                SuText {

                    Layout.fillWidth: true
                    visible: text !== ""
                    text: root.item.url ?? ""
                    color: Palette.accent
                    font.underline: linkArea.containsMouse
                    elide: Text.ElideRight

                    MouseArea {

                        id: linkArea

                        width: Math.min(parent.implicitWidth, parent.width)
                        height: parent.height
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: Qt.openUrlExternally(root.item.url)
                    }
                }

                SuText {

                    Layout.fillWidth: true
                    visible: text !== ""
                    text: root.item.note ?? ""
                    color: Palette.secondary
                    wrapMode: Text.WordWrap
                }
            }

            // The license text
            SiBox {

                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: (root.item.file ?? "") !== ""

                ScrollView {

                    id: scrollView

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth

                    TextArea {

                        width: scrollView.availableWidth
                        leftPadding: 0
                        readOnly: true
                        selectByMouse: true
                        background: null
                        color: Palette.primary
                        text: root.item.file ? Assets.license(root.item.file) : ""
                        textFormat: TextEdit.PlainText
                        wrapMode: TextEdit.Wrap
                        font.family: Fonts.data
                        font.pixelSize: Style.tiny

                        // Start at the top if another item is selected
                        onTextChanged: cursorPosition = 0
                    }
                }
            }

            VSpacer { visible: !root.item.file }
        }
    }
}
