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
import Sulfur

/* The shader settings. The left column contains the general settings (resampler
 * and texture debugger). The right column contains a menu with all available
 * shaders, followed by the settings of the selected shader. 'model' provides
 * everything that is shown (see ShaderModel).
 */
RowLayout {

    id: root

    required property var model

    // Emitted if a settings file could not be loaded or saved
    signal showError(string title, string text)

    // Let the user choose a settings file
    function load() { loadDialog.open() }
    function save() { saveDialog.open() }

    Layout.fillWidth: true
    Layout.alignment: Qt.AlignTop
    spacing: Style.largeSpacing

    FileDialog {

        id: loadDialog
        title: qsTr("Load Shader Settings")
        nameFilters: [qsTr("Shader settings (*.ini)"), qsTr("All files (*)")]

        onAccepted: {
            const error = root.model.load(selectedFile)
            if (error !== "") root.showError(qsTr("Failed to load the shader settings."), error)
        }
    }

    FileDialog {

        id: saveDialog
        title: qsTr("Save Shader Settings")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Shader settings (*.ini)")]
        defaultSuffix: "ini"

        onAccepted: {
            const error = root.model.save(selectedFile)
            if (error !== "") root.showError(qsTr("Failed to save the shader settings."), error)
        }
    }

    //
    // General settings (left column)
    //

    ColumnLayout {

        // Both columns have the same width
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.alignment: Qt.AlignTop
        spacing: Style.mediumSpacing

        Repeater {

            model: root.model.generalGroups

            delegate: ShaderGroup {

                required property var modelData

                model: root.model
                group: modelData
            }
        }
    }

    //
    // Shader settings (right column)
    //

    ColumnLayout {

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        Layout.alignment: Qt.AlignTop
        spacing: Style.mediumSpacing

        RowLayout {

            // Same height as the group header in the left column
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            Layout.leftMargin: Style.mediumSpacing
            Layout.rightMargin: Style.mediumSpacing
            spacing: Style.mediumSpacing

            SuText {

                text: "Shader:"
                color: Palette.primary
            }

            SuComboBox {

                id: shaderSelector
                model: root.model.shaders
                Layout.fillWidth: true

                onActivated: (index) => root.model.shader = index

                Binding {
                    target: shaderSelector
                    property: "currentIndex"
                    value: root.model.shader
                    restoreMode: Binding.RestoreNone
                }
            }
        }

        Repeater {

            model: root.model.shaderGroups

            delegate: ShaderGroup {

                required property var modelData

                model: root.model
                group: modelData
            }
        }
    }
}
