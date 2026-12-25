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

/* A collapsible group of shader settings (see ShaderPanel). 'group' is one of
 * the descriptions the shader model provides.
 */
ColumnLayout {

    id: root

    required property var model
    required property var group

    property bool expanded: false // true

    readonly property bool checkable: group.enableKey !== ""

    spacing: 0
    Layout.fillWidth: true

    //
    // Header
    //

    Rectangle {

        Layout.fillWidth: true
        implicitHeight: 36
        radius: Style.radius
        color: Palette.surfaceElevated

        TapHandler { onTapped: root.expanded = !root.expanded }

        RowLayout {

            anchors.fill: parent
            anchors.leftMargin: Style.mediumSpacing
            anchors.rightMargin: Style.mediumSpacing
            spacing: Style.mediumSpacing

            SuSymbol {

                symbol: root.expanded ? "keyboard_arrow_down" : "chevron_right"
                color: Palette.secondary
                Layout.alignment: Qt.AlignVCenter
            }

            SuCheckBox {

                id: enableBox
                visible: root.checkable
                onClicked: root.model.set(root.group.enableKey, checked ? 1 : 0)

                Binding {
                    target: enableBox
                    property: "checked"
                    value: root.checkable && (root.model.values[root.group.enableKey] ?? 0) !== 0
                    restoreMode: Binding.RestoreNone
                }
            }

            SuText {

                text: root.group.title
                font.bold: true
                color: Palette.primary
            }

            SuText {

                readonly property int count: root.group.settings.length

                Layout.fillWidth: true
                text: root.checkable ? root.group.enableKey : count + (count === 1 ? " option" : " options")
                horizontalAlignment: Text.AlignRight
                elide: Text.ElideLeft
                font.pixelSize: Style.small
                color: Palette.tertiary
            }
        }
    }

    //
    // Settings
    //

    Repeater {

        model: root.group.settings

        delegate: ColumnLayout {

            id: row

            required property var modelData

            readonly property string key: modelData.key
            readonly property bool isMenu: modelData.names.length > 0
            readonly property real value: root.model.values[key] ?? 0

            visible: root.expanded
            enabled: root.model.available[key] ?? false
            spacing: Style.tinySpacing

            Layout.fillWidth: true
            Layout.topMargin: Style.mediumSpacing
            Layout.leftMargin: Style.mediumSpacing
            Layout.rightMargin: Style.mediumSpacing

            //
            // Title
            //

            RowLayout {

                Layout.fillWidth: true
                spacing: Style.mediumSpacing

                SuText {

                    text: row.modelData.title
                    color: row.enabled ? Palette.primary : Palette.disabled
                }

                // The name in RetroShell
                SuText {

                    Layout.fillWidth: true
                    text: row.key
                    font.pixelSize: Style.small
                    color: row.enabled ? Palette.tertiary : Palette.disabled
                    horizontalAlignment: Text.AlignRight
                    elide: Text.ElideLeft
                }
            }

            //
            // Menu
            //

            SuComboBox {

                id: comboBox
                visible: row.isMenu
                model: row.modelData.names
                Layout.fillWidth: true

                onActivated: (index) => root.model.set(row.key, row.modelData.tags[index])

                Binding {
                    target: comboBox
                    property: "currentIndex"
                    value: row.modelData.tags.indexOf(row.value)
                    restoreMode: Binding.RestoreNone
                }
            }

            //
            // Slider and stepper
            //

            RowLayout {

                visible: !row.isMenu
                spacing: Style.smallSpacing
                Layout.fillWidth: true
                Layout.preferredHeight: comboBox.implicitHeight

                SuSlider {

                    Layout.fillWidth: true
                    from: row.modelData.min
                    to: row.modelData.max
                    stepSize: row.modelData.step
                    boundValue: row.value
                    onMoved: root.model.set(row.key, value)
                }

                SuText {

                    Layout.preferredWidth: 48
                    text: root.model.texts[row.key] ?? ""
                    horizontalAlignment: Text.AlignRight
                    color: row.enabled ? Palette.primary : Palette.disabled
                }

                SuSymbolButton {

                    symbol: "remove"
                    autoRepeat: true
                    enabled: row.enabled && row.value > row.modelData.min
                    onClicked: root.model.set(row.key, row.value - row.modelData.step)
                }

                SuSymbolButton {

                    symbol: "add"
                    autoRepeat: true
                    enabled: row.enabled && row.value < row.modelData.max
                    onClicked: root.model.set(row.key, row.value + row.modelData.step)
                }
            }
        }
    }
}
