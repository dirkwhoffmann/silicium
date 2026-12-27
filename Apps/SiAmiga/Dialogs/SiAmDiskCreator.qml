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
import Silicium.Controllers
import Sulfur

SuDialog {

    id: root

    readonly property SiAmController amiga: SiAmController
    property int driveNr: 0
    readonly property int labelWidth: 90

    readonly property int nodos: 8          // amiga::FSFormat::NODOS
    readonly property int firstVirus: 3     // amiga::BootBlockId::SCA

    readonly property bool formatted: fsCombo.currentIndex !== root.nodos
    readonly property bool hasVirus: root.formatted && bbCombo.currentIndex >= root.firstVirus

    width: 460

    onOpened: {

        fsCombo.currentIndex = 0            // OFS, as vAmiga preselects
        bbCombo.currentIndex = 1            // AMIGADOS_13
        nameField.text = qsTr("Empty")
        nameField.selectAll()
        nameField.forceActiveFocus()
    }

    function insert() {

        root.amiga.media.newDisk(driveNr,
                                 fsCombo.currentIndex,
                                 root.formatted ? bbCombo.currentIndex : 0,
                                 root.formatted ? nameField.text : "")
        root.close()
    }

    RowLayout {

        id: contentRow
        Layout.fillWidth: true
        spacing: Style.largeSpacing

        //
        // Disk icon
        //

        Rectangle {

            Layout.preferredWidth: 110
            Layout.preferredHeight: 110
            Layout.alignment: Qt.AlignTop
            radius: Style.radius
            color: Palette.surfaceElevated

            Image {

                anchors.centerIn: parent
                width: parent.width * 0.8
                height: parent.height * 0.8
                fillMode: Image.PreserveAspectFit
                source: Assets.iconUrl(root.amiga.media.driveHighDensity(root.driveNr) ?
                                           Assets.Media35HDAmiga : Assets.Media35DDAmiga)
            }

            // The boot block the two virus entries write is the whole point of
            // offering them, so the disk says what it is carrying -- vAmiga
            // shows the same badge beside its own icon.
            Image {

                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: Style.smallSpacing
                width: 28
                height: 28
                visible: root.hasVirus
                fillMode: Image.PreserveAspectFit
                source: Assets.iconUrl(Assets.Biohazard)
            }
        }

        //
        // Form
        //

        ColumnLayout {

            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            spacing: Style.mediumSpacing

            SuText {

                text: qsTr("Amiga Floppy Disk")
                font.bold: false
                font.pixelSize: Style.large
                Layout.fillWidth: true
            }

            Rectangle {

                Layout.fillWidth: true
                Layout.topMargin: Style.smallSpacing
                Layout.bottomMargin: Style.smallSpacing
                height: 1
                color: Palette.surfaceBorder
            }

            SuLabeledComboBox {

                label: qsTr("Capacity:")
                labelWidth: root.labelWidth
                model: [root.amiga.media.driveCapacity(root.driveNr)]
                currentIndex: 0
                enabled: false
            }

            SuLabeledComboBox {

                id: fsCombo
                label: qsTr("File system:")
                labelWidth: root.labelWidth
                model: [qsTr("No File System"), qsTr("OFS"), qsTr("FFS")]
                tags: [root.nodos, 0, 1]    // NODOS, OFS, FFS
            }

            SuLabeledComboBox {

                id: bbCombo
                label: qsTr("Boot block:")
                labelWidth: root.labelWidth
                visible: root.formatted
                model: [qsTr("None"),
                    qsTr("AmigaDOS 1.3"),
                    qsTr("AmigaDOS 2.0"),
                    qsTr("SCA Virus"),
                    qsTr("Byte Bandit Virus")]
                tags: [0, 1, 2, 3, 4]       // BootBlockId, in enum order
            }

            SuLabeled {

                id: nameControl
                label: qsTr("Name:")
                labelWidth: root.labelWidth
                visible: root.formatted

                control: [
                    SuTextField {
                        id: nameField
                        Layout.fillWidth: true
                        Layout.preferredHeight: 24
                        onAccepted: root.insert()
                    }
                ]
            }

            // Keeps the dialog from resizing as the two controls above come
            // and go with the file system.
            VSpacer {

                visible: !root.formatted
                size: bbCombo.implicitHeight + nameControl.implicitHeight +
                      2 * Style.mediumSpacing
            }
        }
    }

    footer: Item {

        implicitHeight: footerRow.implicitHeight + Style.largeSpacing

        RowLayout {

            id: footerRow
            anchors.fill: parent
            anchors.leftMargin: Style.largeSpacing
            anchors.rightMargin: Style.largeSpacing
            spacing: Style.mediumSpacing

            SuButton {
                text: qsTr("Cancel")
                onClicked: root.close()
            }

            HSpacer { }

            SuButton {
                accented: true
                text: qsTr("Insert")
                onClicked: root.insert()
            }
        }
    }
}
