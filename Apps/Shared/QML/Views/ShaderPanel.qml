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

/* The shader settings: A menu with all available shaders, followed by two
 * columns. The left column contains the general settings (resampler and texture
 * debugger), the right column contains the settings of the selected shader.
 * 'model' provides everything that is shown (see ShaderModel).
 */
ColumnLayout {

    id: root

    required property var model

    // Emitted if a settings file could not be loaded or saved
    signal showError(string title, string text)

    // Let the user choose a settings file
    function load() { loadDialog.open() }
    function save() { saveDialog.open() }

    Layout.fillWidth: true
    Layout.alignment: Qt.AlignTop
    Layout.topMargin: Style.largeSpacing
    spacing: 2 * Style.largeSpacing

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
    // First grid row
    //

    // Both columns have the same width
    RowLayout {

        Layout.fillWidth: true
        spacing: Style.largeSpacing

        //
        // General settings (left column)
        //

        ColumnLayout {

            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: Style.mediumSpacing

            SuText {

                text: "PREPROCESSING"
                color: Palette.tertiary
                font.bold: true
                font.pixelSize: Style.regular
                elide: Text.ElideRight
            }


            Repeater {

                model: root.model.preprocessingGroups

                delegate: ShaderGroup {

                    required property var modelData

                    model: root.model
                    group: modelData
                }
            }
        }

        ColumnLayout {

            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: Style.mediumSpacing

            SuText {

                text: "POSTPROCESSING"
                color: Palette.tertiary
                font.bold: true
                font.pixelSize: Style.regular
                elide: Text.ElideRight
            }

            Repeater {

                model: root.model.postprocessingGroups

                delegate: ShaderGroup {

                    required property var modelData

                    model: root.model
                    group: modelData
                }
            }
        }
    }

    //
    // First grid row
    //

    // Both columns have the same width
    RowLayout {

        Layout.fillWidth: true
        spacing: Style.largeSpacing

        //
        // General settings (left column)
        //

        ColumnLayout {

            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: Style.mediumSpacing

            SuText {

                text: "EFFECT SHADER"
                color: Palette.tertiary
                font.bold: true
                font.pixelSize: Style.regular
                elide: Text.ElideRight
            }

            ColumnLayout {

                // Width of the label in front of the shader menu
                readonly property int labelWidth: 48

                id: shaderColumn
                Layout.fillWidth: true
                Layout.topMargin: Style.mediumSpacing
                Layout.bottomMargin: Style.mediumSpacing
                spacing: Style.mediumSpacing

                SuLabeledComboBox {

                    id: shaderSelector
                    // label: "Type:"
                    // labelWidth: shaderColumn.labelWidth
                    model: root.model.shaders

                    onActivated: (index) => root.model.shader = index

                    Binding {
                        target: shaderSelector
                        property: "currentIndex"
                        value: root.model.shader
                        restoreMode: Binding.RestoreNone
                    }
                }

                // Description of the selected shader
                SuText {

                    Layout.fillWidth: true
                    text: root.model.description
                    color: Palette.secondary
                    wrapMode: Text.WordWrap
                }
            }
        }

        ColumnLayout {

            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignTop
            spacing: Style.mediumSpacing

            SuText {

                // Keeps the width of the column if the shader has no options
                Layout.fillWidth: true
                text: root.model.shader === 0 ? "" : "OPTIONS"
                color: Palette.tertiary
                font.bold: true
                font.pixelSize: Style.regular
                elide: Text.ElideRight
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
}
