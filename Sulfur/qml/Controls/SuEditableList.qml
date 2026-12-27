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

/* A list the user can edit in place. Each entry has a switch, a text, and a
 * delete button. The last row takes new entries.
 *
 *     SuEditableList {
 *         title: qsTr("Address")
 *         model: cpu.breakpoints              // [{ text: "FFD2", enabled: true }]
 *         parse: (text) => Numbers.parse(text, 16)
 *         onAdded: (value) => cpu.addBreakpoint(value)
 *     }
 *
 * The list never changes the model. It reports what the user wants, and the
 * caller updates the model. A field the user is typing in stays open when that
 * happens.
 */
Rectangle {

    id: root

    // The entries: a list of objects with a text (see 'textRole') and an
    // 'enabled' flag
    property var model: []

    // Name of the object member that holds the text
    property string textRole: "text"

    // The caption of the text column
    property string title: ""

    // The prompt in the row for new entries
    property string placeholderText: qsTr("New Entry...")

    // The symbol of the switch in front of each entry (Font Awesome)
    property string toggleIcon: "circle-check"

    // Converts a typed text into the value that is reported. Input is ignored
    // if the result is undefined or NaN.
    property var parse: (text) => text

    // User actions
    signal toggled(int row)
    signal removed(int row)
    signal edited(int row, var value)
    signal added(var value)

    onModelChanged: root.sync()
    onTextRoleChanged: root.sync()
    Component.onCompleted: root.sync()

    function isValid(value) { return value !== undefined && !Number.isNaN(value) }

    /* Brings the rows in line with the model. The rows are changed in place,
     * because the list view would rebuild all of them if it was given a new
     * model, and a field the user is typing in would be lost.
     */
    function sync() {

        const entries = root.model ?? []
        const grown = entries.length > rows.count

        for (let i = 0; i < entries.length; i++) {

            const entry = { entryText: String(entries[i][root.textRole]), entryEnabled: Boolean(entries[i].enabled) }

            if (i >= rows.count) {
                rows.append(entry)
                continue
            }
            if (rows.get(i).entryText !== entry.entryText) {

                // The user is editing an entry that is no longer there
                if (list.editingRow === i) list.editingRow = -1
                rows.setProperty(i, "entryText", entry.entryText)
            }
            if (rows.get(i).entryEnabled !== entry.entryEnabled) {
                rows.setProperty(i, "entryEnabled", entry.entryEnabled)
            }
        }
        if (entries.length < rows.count) {

            if (list.editingRow >= entries.length) list.editingRow = -1
            rows.remove(entries.length, rows.count - entries.length)

            // If a scrolled list becomes empty, the view leaves the row for new
            // entries out of sight. Setting the model anew puts it in place.
            if (rows.count === 0) { list.model = null; list.model = rows }
        }

        // Keep the field for the next entry in view
        if (grown && list.addingNew) Qt.callLater(list.positionViewAtEnd)
    }

    ListModel { id: rows }

    implicitWidth: 200
    implicitHeight: 120
    color: Palette.inset
    border.color: Palette.insetBorder
    border.width: 1
    radius: Style.radius
    clip: true

    component HeaderLabel: SuLabel {

        topPadding: 2
        bottomPadding: 2
        font.weight: 500
        elide: Text.ElideRight
    }

    component Value: SuLabel {

        topPadding: 1
        bottomPadding: 1
        font.family: Fonts.data
        font.weight: 500
        elide: Text.ElideRight
    }

    ColumnLayout {

        anchors.fill: parent
        anchors.margins: Style.smallSpacing
        spacing: 0

        RowLayout {

            Layout.fillWidth: true
            spacing: Style.smallSpacing
            HeaderLabel { text: ""; Layout.preferredWidth: 20 }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 24; color: Palette.surfaceBorder }
            HeaderLabel { text: root.title; Layout.fillWidth: true }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 24; color: Palette.surfaceBorder }
            HeaderLabel { text: ""; Layout.preferredWidth: 20 }
        }

        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Palette.surfaceBorder }

        Item {

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            ListView {

                id: list
                anchors.fill: parent
                clip: true
                model: rows

                // There is no current row. Otherwise, the first entry of an
                // empty list would become it and take the focus away from
                // the field for new entries.
                currentIndex: -1

                // Row height, captured once from a real delegate instance
                // rather than derived from contentHeight -- contentHeight
                // includes the footer below, so computing rowH from it
                // would feed back into the footer's own height binding.
                property real rowH: 24

                // The row currently being edited (it shows a text field
                // instead of the plain label), or -1.
                property int editingRow: -1

                // Whether the footer's "new entry" row is currently
                // being edited -- like editingRow, but for the one row
                // that has no entry behind it yet.
                property bool addingNew: false

                // The footer holds the permanent "new entry" row,
                // plus -- matching Cocoa's usesAlternatingRowBackground
                // Colors -- alternating-row stripes continuing below it
                // into any empty space. Using a footer (rather than a
                // background layered behind the view) keeps everything
                // part of the same scrollable content, so it stays in
                // sync while scrolling.
                footer: Item {

                    width: list.width
                    height: Math.max(list.rowH, list.height - list.count * list.rowH)

                    Rectangle {

                        id: newRow
                        width: parent.width
                        height: list.rowH
                        color: list.count % 2 === 0 ? Palette.insetEven : Palette.insetOdd

                        RowLayout {

                            anchors.fill: parent
                            spacing: Style.smallSpacing

                            Item { Layout.preferredWidth: 20 }
                            Item { Layout.preferredWidth: 1 }

                            // Default state: a plain prompt that turns
                            // into the editable field on click, mirroring
                            // the text of a real entry.
                            Value {
                                Layout.fillWidth: true
                                visible: !list.addingNew
                                text: root.placeholderText
                                font.family: Fonts.main
                                color: Palette.tertiary
                                TapHandler { onTapped: list.addingNew = true }
                            }

                            // Pressing Return reports the new entry;
                            // the field then clears, ready for another.
                            // Return in the empty field or Escape closes it.
                            SuTextField {

                                Layout.fillWidth: true
                                visible: list.addingNew
                                size: Size.regular
                                font.family: Fonts.data

                                // Establishes list.rowH from the field's
                                // intrinsic height (independent of the
                                // row's actual height, so non-circular),
                                // so every row is as tall as this field
                                // even before it's first shown.
                                Component.onCompleted: list.rowH = implicitHeight

                                onVisibleChanged: {
                                    if (visible) { text = ""; forceActiveFocus() }
                                    else focus = false
                                }
                                Keys.onEscapePressed: list.addingNew = false

                                onAccepted: {

                                    if (text === "") { list.addingNew = false; return }

                                    const value = root.parse(text)
                                    if (root.isValid(value)) root.added(value)
                                    text = ""
                                }

                                onActiveFocusChanged: if (!activeFocus) list.addingNew = false
                            }

                            Item { Layout.preferredWidth: 1 }
                            Item { Layout.preferredWidth: 20 }
                        }
                    }

                    Repeater {

                        model: Math.ceil((parent.height - newRow.height) / list.rowH)

                        delegate: Rectangle {

                            required property int index
                            readonly property int absoluteIndex: list.count + 1 + index
                            y: newRow.height + index * list.rowH
                            width: parent.width
                            height: list.rowH
                            color: absoluteIndex % 2 === 0 ? Palette.insetEven : Palette.insetOdd
                        }
                    }
                }

                delegate: Rectangle {

                    required property string entryText
                    required property bool entryEnabled
                    required property int index

                    // A row that is being removed has index -1
                    readonly property bool editing: index >= 0 && index === list.editingRow

                    width: ListView.view.width
                    // Follows list.rowH (established by the footer's
                    // permanent "new entry" row, see below) rather
                    // than measuring its own content -- otherwise every
                    // row (including that footer row) would visibly
                    // resize the moment the list stopped being empty,
                    // since a data row's natural height doesn't match
                    // the text field's.
                    height: list.rowH
                    color: index % 2 === 0 ? Palette.insetEven : Palette.insetOdd

                    RowLayout {

                        anchors.fill: parent
                        spacing: Style.smallSpacing

                        SuSymbolButton {

                            Layout.preferredWidth: 20
                            Layout.alignment: Qt.AlignVCenter
                            size: Size.tiny
                            awesome: root.toggleIcon
                            color: entryEnabled ? Palette.accent : Palette.disabled
                            onClicked: root.toggled(index)
                        }
                        Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Palette.surfaceBorder }

                        // Text: a plain label that turns into an
                        // editable field on click. Return commits the
                        // new text (root.edited); losing focus without
                        // committing just reverts to the label.
                        Value {

                            Layout.fillWidth: true
                            visible: !editing
                            text: entryText
                            color: entryEnabled ? Palette.primary : Palette.disabled
                            TapHandler { onTapped: list.editingRow = index }
                        }

                        SuTextField {

                            Layout.fillWidth: true
                            visible: editing
                            size: Size.regular

                            // A hidden field must not keep the focus. It
                            // would still receive what the user types.
                            onVisibleChanged: {
                                if (visible) { text = entryText; selectAll(); forceActiveFocus() }
                                else focus = false
                            }
                            Keys.onEscapePressed: list.editingRow = -1

                            onAccepted: {
                                // Leave edit mode first, because this row may
                                // be gone once the caller updates the model
                                const row = index
                                const value = root.parse(text)
                                list.editingRow = -1
                                if (root.isValid(value)) root.edited(row, value)
                            }

                            // Guarded by the row check: without it, a row
                            // losing focus because editingRow just moved
                            // to a *different* row would clobber that
                            // reassignment back to -1 in the same beat,
                            // which Qt then reports as a binding loop on
                            // 'visible' (it flips true/false/true again
                            // before the update settles).
                            onActiveFocusChanged: if (!activeFocus && editing) list.editingRow = -1
                        }

                        Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: Palette.surfaceBorder }
                        SuSymbolButton {

                            Layout.preferredWidth: 20
                            Layout.alignment: Qt.AlignVCenter
                            size: Size.small
                            symbol: "delete"
                            iconScale: 0.9
                            color: Palette.primary
                            onClicked: root.removed(index)
                        }
                    }
                }
            }
        }
    }
}
