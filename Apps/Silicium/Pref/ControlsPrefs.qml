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
import Silicium.Preferences
import Sulfur

PrefPage {

    id: root

    // required property PrefController controller
    readonly property int labelWidth: 100
    readonly property int comboWidth: 200

    // Shared model for all "Ctrl + <Modifier>" combo boxes
    readonly property var ctrlActionModel: [
        "No Action",
        "Press Commodore Key",
        "Hold Commodore Key"
    ]

    //
    // Toolbar
    //

    toolbar: PrefToolbar {

        backdrop: root.backgroundItem

        heading: "Controls Settings"
        menuContent: [
            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: Preferences.resetControlsSettings()
            }
        ]

        HSpacer { }
    }

    //
    // Mouse
    //

    PrefSection {

        header: "MOUSE"

        SuLabeledComboBox {

            label: "Hotkey:"
            labelWidth: root.labelWidth
            controlWidth: 100
            model: [
                Shortcuts.nativeText("Ctrl+G"),
                Shortcuts.nativeText("Ctrl+M")
            ]
            currentIndex: Preferences.mouseHotkey === "Ctrl+G" ? 0 : 1
            onCurrentIndexChanged: Preferences.mouseHotkey = currentIndex == 0 ? "Ctrl+G" : "Ctrl+M"
        }

        VSpacer {
            size: Style.mediumSpacing
        }

        SuLabeledCheckBox {

            id: mouseRetainEnable
            label: "Retain"
            labelWidth: root.labelWidth
            suffix: "by pressing " + Shortcuts.nativeText(Preferences.mouseHotkey)
            checked: Preferences.retainMouseByPressing
            onCheckedChanged: Preferences.retainMouseByPressing = checked
        }

        SuLabeledCheckBox {

            labelWidth: root.labelWidth
            suffix: "by clicking inside the emulator"
            checked: Preferences.retainMouseByClicking
            onCheckedChanged: Preferences.retainMouseByClicking = checked
        }

        SuLabeledCheckBox {

            labelWidth: root.labelWidth
            suffix: "by double-clicking inside the emulator"
            checked: Preferences.retainMouseByDoubleClicking
            onCheckedChanged: Preferences.retainMouseByDoubleClicking = checked
        }

        VSpacer {
            size: Style.mediumSpacing
        }

        SuLabeledCheckBox {

            id: mouseReleaseEnable
            label: "Release"
            labelWidth: root.labelWidth
            suffix: "by pressing " + Shortcuts.nativeText(Preferences.mouseHotkey)
            checked: Preferences.releaseMouseByPressing
            onCheckedChanged: Preferences.releaseMouseByPressing = checked
        }

        SuLabeledCheckBox {

            suffix: "by shaking"
            labelWidth: root.labelWidth
            checked: Preferences.releaseMouseByShaking
            onCheckedChanged: Preferences.releaseMouseByShaking = checked
        }
    }

    //
    // Hotkeys
    //

    PrefSection {

        header: "HOTKEYS"

        SuLabeledComboBox {

            label: "Caps Lock:"
            labelWidth: root.labelWidth
            controlWidth: comboWidth
            model: [
                "None",
                "Toggle warp mode"
            ]
            currentIndex: Preferences.capsLockAction
            onCurrentIndexChanged: Preferences.capsLockAction = currentIndex
        }
    }

    //
    // C64 Keyboard
    //

    C64KeyRecorderWindow {

        id: keyRecorderWindow
        controller: root.controller
    }

    PrefSection {

        header: "C64 KEYBOARD"

        SuLabeledComboBox {

            id: keyMapScheme
            label: "Key mapping:"
            labelWidth: root.labelWidth
            controlWidth: comboWidth
            model: [
                "Positional",
                "Symbolic"
            ]
            currentIndex: Preferences.c64KeyMapScheme
            onCurrentIndexChanged: Preferences.c64KeyMapScheme = currentIndex

            SuButton {

                symbol: "edit"
                tooltip: "Record key mappings"
                visible: Preferences.c64KeyMapScheme === 0
                onClicked: {
                    keyRecorderWindow.show()
                    keyRecorderWindow.raise()
                    keyRecorderWindow.requestActivate()
                }
            }

            HSpacer {}
        }

        SuLabeledCheckBox {

            suffix: "Auto-release keys"
            enabled: Preferences.c64KeyMapScheme === 1
            labelWidth: root.labelWidth
            checked: Preferences.c64AutoReleaseKeys
            onCheckedChanged: Preferences.c64AutoReleaseKeys = checked
        }

        SuLabeledComboBox {

            id: ctrlAltCombo
            label: controller.ctrlSymbol + "L" + controller.altSymbol + ":"
            labelWidth: root.labelWidth
            controlWidth: comboWidth
            model: ctrlActionModel
            currentIndex: Preferences.c64CtrlLeftAlt
            onCurrentIndexChanged: Preferences.c64CtrlLeftAlt = currentIndex
        }

        SuLabeledComboBox {

            id: ctrlRightAltCombo
            label: controller.ctrlSymbol + "R" + controller.altSymbol + ":"
            labelWidth: root.labelWidth
            controlWidth: comboWidth
            model: ctrlActionModel
            currentIndex: Preferences.c64CtrlRightAlt
            onCurrentIndexChanged: Preferences.c64CtrlRightAlt = currentIndex
        }

        SuLabeledComboBox {

            id: ctrlLeftMetaCombo
            label: controller.ctrlSymbol + "L" + controller.metaSymbol + ":"
            labelWidth: root.labelWidth
            controlWidth: comboWidth
            model: ctrlActionModel
            currentIndex: Preferences.c64CtrlLeftMeta
            onCurrentIndexChanged: Preferences.c64CtrlLeftMeta = currentIndex
        }

        SuLabeledComboBox {

            id: ctrlRightMetaCombo
            label: controller.ctrlSymbol + "R" + controller.metaSymbol + ":"
            labelWidth: root.labelWidth
            controlWidth: comboWidth
            model: ctrlActionModel
            currentIndex: Preferences.c64CtrlRightMeta
            onCurrentIndexChanged: Preferences.c64CtrlRightMeta = currentIndex
        }
    }
}