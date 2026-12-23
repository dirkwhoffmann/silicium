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
import Silicium.Controllers
import Sulfur

// Port of SiC64InspectorToolbar.qml, shared by every panel behind
// SiAmInspectorWindow's page switcher (see that file; the panel picker
// itself lives in the main window's toolbar -- SiAmToolbar.qml's Inspector
// button -- mirroring where SiC64's own per-panel picker lives). Now that
// SiAmActions exists, this forwards its buttons to it (root.actions.pause,
// ...) the same way SiC64's toolbar does, instead of calling SiAmController
// directly. The beam-position readout is wired the same way SiC64's is:
// inspectorController.beamPosition comes from
// SiAmInspectorController::refresh() sampling AmigaInfo's frame/vpos/hpos
// through SiAmInfoController.

ToolBar {

    id: root

    readonly property SiAmController amiga: SiAmController
    required property SiAmActions actions

    // Untyped: SiAmInspectorController isn't registered as a QML type
    // (unlike SiC64InspectorController), matching how SiAmiga's other
    // subcontrollers (e.g. SiAmKeyboardController) are passed around as
    // plain 'var' -- see SiAmKeyboardPanel.qml's 'kc' property.
    required property var inspectorController

    // A part of the "Break at" position
    component PositionField: SuTextField {

        id: field

        // The value in the core, shown unless the user is typing
        property string value

        // Emitted when the user has entered a new value
        signal committed()

        Layout.preferredWidth: 46
        Layout.preferredHeight: 26
        font.family: Fonts.data
        font.capitalization: Font.AllUppercase
        horizontalAlignment: Text.AlignHCenter
        validator: RegularExpressionValidator { regularExpression: /[0-9A-Fa-f]{0,3}/ }

        onEditingFinished: {

            committed()
            focus = false
        }

        Binding {

            target: field
            property: "text"
            value: field.value
            when: !field.activeFocus
            restoreMode: Binding.RestoreNone
        }
    }

    topPadding: Style.mediumSpacing
    bottomPadding: Style.mediumSpacing
    leftPadding: Style.mediumSpacing
    rightPadding: Style.mediumSpacing

    implicitHeight: contentRow.implicitHeight + 4 * Style.mediumSpacing

    background: Rectangle {

        color: "transparent"
    }

    Item {

        anchors.fill: parent

        Rectangle {

            anchors.fill: parent
            color: Palette.surface
            radius: Style.radius
        }

        RowLayout {

            id: contentRow
            anchors.fill: parent
            anchors.topMargin: Style.mediumSpacing
            anchors.bottomMargin: Style.mediumSpacing
            anchors.leftMargin: Style.mediumSpacing
            anchors.rightMargin: Style.mediumSpacing
            spacing: Style.smallSpacing

            SuButton {

                action: root.actions.pause
                symbol: root.amiga.isPaused ? "play_circle" : "pause_circle"
            }

            SuSegmentedControl {

                minSegmentWidth: 34
                currentIndex: -1   // momentary: nothing stays selected
                model: [
                    { action: root.actions.stepInto, symbol: "step_into" },
                    { action: root.actions.stepOver, symbol: "step_over" },
                    { action: root.actions.finishLine, symbol: "text_select_move_down", rotate: -90 },
                    { action: root.actions.finishFrame, symbol: "text_select_move_down" }
                ]
            }

            HSpacer { size: Style.mediumSpacing }

            // Pauses the emulator when the beam reaches a position
            SuLabeledCheckBox {

                checked: root.inspectorController.breakAtEnabled
                onClicked: root.inspectorController.enableBreakAt(checked, lineField.text, cycleField.text)
                r: qsTr("Break at")
            }

            PositionField {

                id: lineField
                value: root.inspectorController.breakAtLine
                enabled: root.inspectorController.breakAtEnabled
                onCommitted: root.inspectorController.moveBreakAt(lineField.text, cycleField.text)
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Rasterline")
            }

            SuText {

                text: ":"
            }

            PositionField {

                id: cycleField
                value: root.inspectorController.breakAtCycle
                enabled: root.inspectorController.breakAtEnabled
                onCommitted: root.inspectorController.moveBreakAt(lineField.text, cycleField.text)
                Layout.rightMargin: Style.largeSpacing
                ToolTip.visible: hovered
                ToolTip.text: qsTr("DMA cycle")
            }

            Item {

                Layout.fillWidth: true
            }

            Rectangle {

                Layout.preferredWidth: 128
                Layout.preferredHeight: 26
                color: Palette.inset
                border.width: 1
                border.color: Palette.insetBorder
                radius: 12

                SuText {

                    anchors.centerIn: parent
                    text: root.inspectorController.beamPosition
                    font.family: Fonts.data
                    Layout.preferredWidth: 110
                    horizontalAlignment: Text.AlignHCenter
                }
            }

            SuButton {

                id: formatButton
                symbol: "list"
                tooltip: "Number Format"

                onClicked: formatMenu.open()

                SuMenu {

                    id: formatMenu
                    y: formatButton.height

                    SuMenuItem {
                        action: root.actions.formatHex
                    }
                    SuMenuItem {
                        action: root.actions.formatHexPadded
                    }
                    SuMenuItem {
                        action: root.actions.formatDecimal
                    }
                    SuMenuItem {
                        action: root.actions.formatDecimalPadded
                    }
                }
            }
        }
    }
}
