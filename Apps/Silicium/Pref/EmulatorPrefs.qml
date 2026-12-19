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

    // Original Roms may have been added since the page was shown last
    onVisibleChanged: if (visible) QuickStart.scanRoms()

    //
    // Toolbar
    //

    toolbar: PrefToolbar {

        backdrop: root.backgroundItem

        heading: "Emulator Settings"
        menuContent: [
            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: Preferences.resetEmulatorSettings()
            }
        ]

        HSpacer { }
    }

    //
    // Main
    //

    /* A quick start setting: the model and the Roms of the machine that is
     * created when media of the platform are dropped onto the Hub. A status
     * line below describes the Roms and tells if they are missing.
     */
    component QuickStartRow : ColumnLayout {

        id: row

        required property string platform
        required property string label
        property string model
        property string rom
        property alias helpButton: helpButton
        property bool hasHelp: false

        signal modelEdited(string value)
        signal romEdited(string value)

        readonly property var models: QuickStart.models(platform)
        readonly property var roms: { QuickStart.revision; return QuickStart.roms(platform, model) }
        readonly property var status: { QuickStart.revision; return QuickStart.describe(platform, model, rom) }

        function indexOf(entries, value) {

            for (let i = 0; i < entries.length; i++) if (entries[i].value === value) return i
            return -1
        }

        spacing: Style.smallSpacing
        Layout.fillWidth: true

        SuLabeledComboBox {

            l: row.label
            lwidth: root.labelWidth
            controlWidth: root.comboWidth
            model: row.models
            textRole: "text"
            currentIndex: row.indexOf(row.models, row.model)
            onActivated: (index) => row.modelEdited(row.models[index].value)

            SuLabeledComboBox {

                visible: row.roms.length > 0
                controlWidth: root.comboWidth
                model: row.roms
                textRole: "text"
                currentIndex: row.indexOf(row.roms, row.rom)
                onActivated: (index) => row.romEdited(row.roms[index].value)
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
            elide: Text.ElideRight
            text: row.status.text
            font.pixelSize: Style.small
            color: row.status.error ? Palette.statusError : Palette.tertiary
        }
    }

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

    // The first section carries the help texts, which apply to all platforms

    PrefSection {

        header: "ATARI 2600"

        HelpWrapper {

            BackendRow {

                id: atariBackend
                platform: "ATARI2600"
                label: "Backend:"
                hasHelp: true
                executable: Preferences.atariExecutable
                parameters: Preferences.atariParameters
                onExecutableEdited: (value) => Preferences.atariExecutable = value
                onParametersEdited: (value) => Preferences.atariParameters = value
                Layout.bottomMargin: Style.mediumSpacing
            }

            HelpBox {

                visibleTarget: atariBackend.helpButton.checked
                text: "The app that is launched to run a virtual machine of the given platform, and the parameters it receives in addition to the virtual machine itself. Besides the built-in apps, Silicium can launch any app that understands the Retro Virtual Machine format, such as VirtualC64 and vAmiga. Use \"Other...\" to select it. The parameters are separated by spaces and are cleared when the backend changes. Use \"--native false\" to make a built-in app draw its own menu bar instead of using the native one on macOS. Changes take effect the next time a machine is started."
            }
        }

        HelpWrapper {

            QuickStartRow {

                id: atariQuickStart
                platform: "atari"
                label: "Quickstart:"
                hasHelp: true
                model: Preferences.quickStartAtariModel
                onModelEdited: (value) => Preferences.quickStartAtariModel = value
            }

            HelpBox {

                visibleTarget: atariQuickStart.helpButton.checked
                text: "The machine that is created when a disk, tape, cartridge or program is dropped onto the Hub. The machine is saved in the default folder and started right away. If the original Roms are selected but missing in the Rom library, the free replacement is installed instead. Hold down the Option key while dragging to pick a different model for a single drop."
            }
        }
    }

    PrefSection {

        header: "COMMODORE 64"

        BackendRow {

            platform: "C64"
            label: "Backend:"
            executable: Preferences.c64Executable
            parameters: Preferences.c64Parameters
            onExecutableEdited: (value) => Preferences.c64Executable = value
            onParametersEdited: (value) => Preferences.c64Parameters = value
            Layout.bottomMargin: Style.mediumSpacing
        }

        QuickStartRow {

            platform: "c64"
            label: "Quickstart:"
            model: Preferences.quickStartC64Model
            rom: Preferences.quickStartC64Rom
            onModelEdited: (value) => Preferences.quickStartC64Model = value
            onRomEdited: (value) => Preferences.quickStartC64Rom = value
        }
    }

    PrefSection {

        header: "COMMODORE AMIGA"

        BackendRow {

            platform: "AMIGA"
            label: "Backend:"
            executable: Preferences.amigaExecutable
            parameters: Preferences.amigaParameters
            onExecutableEdited: (value) => Preferences.amigaExecutable = value
            onParametersEdited: (value) => Preferences.amigaParameters = value
            Layout.bottomMargin: Style.mediumSpacing
        }

        QuickStartRow {

            platform: "amiga"
            label: "Quickstart:"
            model: Preferences.quickStartAmigaModel
            rom: Preferences.quickStartAmigaRom
            onModelEdited: (value) => Preferences.quickStartAmigaModel = value
            onRomEdited: (value) => Preferences.quickStartAmigaRom = value
        }
    }
}
