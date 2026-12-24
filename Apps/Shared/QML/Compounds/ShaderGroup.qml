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

    // Width of the controls on the right side
    property int controlWidth: 340

    property bool expanded: true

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

                Layout.fillWidth: true
                text: root.group.title
                font.bold: true
                color: Palette.primary
                elide: Text.ElideRight
            }

            SuText {

                readonly property int count: root.group.settings.length

                text: root.checkable ? root.group.enableKey : count + (count === 1 ? " option" : " options")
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

        delegate: RowLayout {

            id: row

            required property var modelData

            readonly property string key: modelData.key
            readonly property bool isMenu: modelData.names.length > 0
            readonly property real value: root.model.values[key] ?? 0

            visible: root.expanded
            enabled: root.model.available[key] ?? false
            spacing: Style.mediumSpacing

            Layout.fillWidth: true
            Layout.preferredHeight: 44
            Layout.leftMargin: Style.largeSpacing
            Layout.rightMargin: Style.mediumSpacing

            ColumnLayout {

                Layout.fillWidth: true
                spacing: 0

                SuText {

                    Layout.fillWidth: true
                    text: row.modelData.title
                    color: row.enabled ? Palette.primary : Palette.disabled
                    elide: Text.ElideRight
                }

                // The name in RetroShell
                SuText {

                    Layout.fillWidth: true
                    text: row.key
                    font.pixelSize: Style.small
                    color: row.enabled ? Palette.tertiary : Palette.disabled
                    elide: Text.ElideRight
                }
            }

            //
            // Menu
            //

            SuComboBox {

                id: comboBox
                visible: row.isMenu
                model: row.modelData.names
                Layout.preferredWidth: root.controlWidth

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
                Layout.fillWidth: false
                Layout.preferredWidth: root.controlWidth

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
