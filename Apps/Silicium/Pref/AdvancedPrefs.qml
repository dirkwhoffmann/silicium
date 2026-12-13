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
import QtQuick.Dialogs
import QtQuick.Layouts
import Silicium.Controllers
import Silicium.Preferences
import Sulfur

PrefPage {

    id: root
    readonly property int labelWidth: 100
    readonly property int comboWidth: 220

    component HelpWrapper : ColumnLayout {

        spacing: 0
        width: parent.width
    }

    //
    // Toolbar
    //

    toolbar: PrefToolbar {

        backdrop: root.backgroundItem

        heading: "Advanced Settings"
        menuContent: [
            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: Preferences.resetDeveloperSettings()
            }
        ]

        HSpacer { }
    }

    //
    // Main
    //

    /* A backend picker. Lists the built-in app, the current custom backend if
     * any, and "Other...", which opens a file dialog. A status line below shows where the backend
     * resides or why it can't be used.
     */
    component BackendRow : ColumnLayout {

        id: row

        required property string platform
        required property string label
        property string executable
        property string parameters
        property alias helpButton: helpButton
        property bool hasHelp: false

        signal executableEdited(string value)
        signal parametersEdited(string value)

        readonly property var status: Backends.describe(platform, executable)
        readonly property bool builtIn: Backends.isBuiltIn(platform, executable)

        /* The picker's entries. Only reassigned when they differ: assigning a
         * model resets the combo box's selection.
         */
        property var entries: []

        function refresh() {

            // The built-in app may be given by its plain name. Not read from
            // 'builtIn', which may not have caught up with 'executable' yet.
            const custom = Backends.isBuiltIn(platform, executable) ? "" : executable.trim()

            const e = [{ text: Backends.builtInName(platform) + " (built-in)", value: "" }]
            if (custom !== "") e.push({ text: Backends.displayName(custom), value: custom })
            e.push({ text: "Other...", value: "", other: true })

            if (JSON.stringify(e) !== JSON.stringify(entries)) entries = e
            picker.currentIndex = custom === "" ? 0 : 1
        }

        function select(value) {

            if (value === executable) { refresh(); return }
            executableEdited(value)

            // Parameters are specific to the app they were written for
            parametersEdited("")
        }

        onExecutableChanged: refresh()
        Component.onCompleted: refresh()

        spacing: Style.smallSpacing
        Layout.fillWidth: true

        SuLabeledComboBox {

            id: picker
            l: row.label
            lwidth: root.labelWidth
            controlWidth: root.comboWidth
            model: row.entries
            textRole: "text"

            onActivated: (index) => {

                const entry = row.entries[index]
                if (entry.other) {

                    // Keep showing the current backend until a file is picked
                    row.refresh()
                    backendDialog.row = row
                    backendDialog.open()

                } else {

                    row.select(entry.value)
                }
            }

            SuLabeledComboInput {

                placeholderText: row.builtIn ? "--native true" : "Parameters"
                controlWidth: root.comboWidth
                model: row.builtIn ? ["--native true", "--native false"] : []
                text: row.parameters
                onActivated: row.parametersEdited(currentText)
                onEditingFinished: row.parametersEdited(editText)
            }

            SuHelpButton {

                id: helpButton
                visible: row.hasHelp
                checkable: true
                alignment: Qt.AlignLeft
            }
        }

        SuText {

            Layout.leftMargin: root.labelWidth + Style.smallSpacing
            Layout.preferredWidth: 2 * root.comboWidth
            elide: Text.ElideMiddle
            text: row.status.text
            font.pixelSize: Style.small
            color: row.status.error ? Palette.statusError : Palette.tertiary
        }
    }

    FileDialog {

        id: backendDialog

        property var row: null

        title: "Select an Emulator"
        nameFilters: Qt.platform.os === "osx" ? ["Applications (*.app)"] : ["All files (*)"]
        currentFolder: Qt.platform.os === "osx" ? "file:///Applications" : ""

        onAccepted: if (row) row.select(Backends.valueForFile(selectedFile))
    }

    PrefSection {

        header: "EMULATOR BACKENDS"

        HelpWrapper {

            BackendRow {

                id: c64Backend
                platform: "C64"
                label: "C64:"
                hasHelp: true
                executable: Preferences.c64Executable
                parameters: Preferences.c64Parameters
                onExecutableEdited: (value) => Preferences.c64Executable = value
                onParametersEdited: (value) => Preferences.c64Parameters = value
                Layout.bottomMargin: Style.mediumSpacing
            }

            HelpBox {

                visibleTarget: c64Backend.helpButton.checked
                text: "The app that is launched to run a virtual machine of the given platform, and the parameters it receives in addition to the virtual machine itself. Besides the built-in apps, Silicium can launch any app that understands the Retro Virtual Machine format, such as VirtualC64 and vAmiga. Use \"Other...\" to select it. The parameters are separated by spaces and are cleared when the backend changes. Use \"--native false\" to make a built-in app draw its own menu bar instead of using the native one on macOS. Changes take effect the next time a machine is started."
            }
        }

        BackendRow {

            platform: "AMIGA"
            label: "Amiga:"
            executable: Preferences.amigaExecutable
            parameters: Preferences.amigaParameters
            onExecutableEdited: (value) => Preferences.amigaExecutable = value
            onParametersEdited: (value) => Preferences.amigaParameters = value
            Layout.bottomMargin: Style.mediumSpacing
        }

        BackendRow {

            platform: "ATARI2600"
            label: "Atari 2600:"
            executable: Preferences.atariExecutable
            parameters: Preferences.atariParameters
            onExecutableEdited: (value) => Preferences.atariExecutable = value
            onParametersEdited: (value) => Preferences.atariParameters = value
        }
    }

    PrefSection {

        header: "DEBUGGING"

        SuLabeledCheckBox {

            indent: root.labelWidth
            r: "Developer Mode"
            checked: Preferences.developerMode
            onCheckedChanged: Preferences.developerMode = checked
        }

        SuLabeledCheckBox {

            indent: root.labelWidth
            r: "Qt Layout Hints"
            checked: Preferences.qtDebug
            onCheckedChanged: Preferences.qtDebug = checked
        }
    }

    PrefSection {

        header: "LOGGING"

        SuLabeledCheckBox {

            indent: root.labelWidth
            r: "Include debug messages"
            checked: Preferences.logVerbosity === 2
            onCheckedChanged: Preferences.logVerbosity = checked ? 2 : 1
        }
    }
}
