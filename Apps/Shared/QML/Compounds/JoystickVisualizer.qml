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

Item {

    id: root

    required property PrefController controller
    readonly property var port: AppController.inputManager.port0Info
    property int activeKey: -1

    implicitWidth: layout.implicitWidth
    implicitHeight: layout.implicitHeight

    component JoystickRecordButton: RecordButton {

        required property int nr

        recordable: controller.keymap != -1
        listening: activeKey === nr

        onClicked: {

            activeKey = activeKey === nr ? -1 : nr
        }
        onKeyRecorded: (key, virtualKey) => {

            controller.setJoyKeyset(controller.keymap, nr, key, virtualKey)
            activeKey = -1
        }
    }

    // A key for one of the additional buttons of a CD32 pad
    component PadRecordButton: JoystickRecordButton {

        required property string name

        topLabel: name
        bottomLabel: root.port["keyname" + nr] ?? ""
        centerLabel: root.port["keycodename" + nr] >= 0 ? root.port["keycodename" + nr] : ""
    }

    RowLayout {

        id: layout
        anchors.centerIn: parent
        spacing: 48

        GridLayout {

            id: grid
            // Keep space for the label of the left key
            Layout.leftMargin: controller.keymap != -1 ? 28 : 0
            columns: 3
            rows: 3
            columnSpacing: 4
            rowSpacing: 4

            //
            // Row 1: . / Up / .
            //

            Item { Layout.preferredWidth: 40; Layout.preferredHeight: 40 }

            JoystickRecordButton {

                nr: 0
                topLabel: root.port.keyname0 ? root.port.keyname0 : ""
                centerLabel: root.port.keycodename0 >= 0 ? root.port.keycodename0 : ""
                triggered: controller.joyUp
            }
            Item { Layout.preferredWidth: 40; Layout.preferredHeight: 40 }

            //
            // Row 2: Left / . / Right
            //

            JoystickRecordButton {

                nr: 2
                leftLabel: root.port.keyname2 ? root.port.keyname2 : ""
                centerLabel: root.port.keycodename2 >= 0 ? root.port.keycodename2 : ""
                triggered: controller.joyLeft
            }

            Item {

                Layout.preferredWidth: 40
                Layout.preferredHeight: 40

                SuText {
                    anchors.centerIn: parent
                    text: "gamepad"
                    font.family: Fonts.symbols
                    font.pixelSize: 40
                    color: Palette.secondary
                }
            }

            JoystickRecordButton {

                nr: 3
                rightLabel: root.port.keyname3 ? root.port.keyname3 : ""
                centerLabel: root.port.keycodename3 >= 0 ? root.port.keycodename3 : ""
                triggered: controller.joyRight
            }

            //
            // Row 3: . / Down / .
            //

            Item { Layout.preferredWidth: 40; Layout.preferredHeight: 40 }
            JoystickRecordButton {

                nr: 1
                bottomLabel: root.port.keyname1 ? root.port.keyname1 : ""
                centerLabel: root.port.keycodename1 >= 0 ? root.port.keycodename1 : ""
                triggered: controller.joyDown
            }
            Item { Layout.preferredWidth: 40; Layout.preferredHeight: 40 }

            // Vertical space
            Item {
                Layout.preferredHeight: 40
                Layout.columnSpan: 3
            }

            //
            // Row 3: . / Fire / .
            //

            Item { Layout.preferredWidth: 40; Layout.preferredHeight: 40 }

            JoystickRecordButton {

                nr: 4
                bottomLabel: root.port.keyname4 ? root.port.keyname4 : ""
                centerLabel: root.port.keycodename4 >= 0 ? root.port.keycodename4 : ""
                triggered: controller.joyFire
            }

            Item { Layout.preferredWidth: 40; Layout.preferredHeight: 40 }
        }

        //
        // Additional buttons of a CD32 pad (keyboard joysticks only)
        //

        ColumnLayout {

            visible: controller.keymap != -1
            spacing: 24

            SuText {

                text: "CD32 pad"
                color: Palette.secondary
                Layout.alignment: Qt.AlignHCenter
            }

            GridLayout {

                columns: 2
                columnSpacing: 12
                rowSpacing: 48

                PadRecordButton { nr: 5; name: "Blue" }
                PadRecordButton { nr: 6; name: "Green" }
                PadRecordButton { nr: 7; name: "Yellow" }
                PadRecordButton { nr: 10; name: "Play" }
                PadRecordButton { nr: 8; name: "Rewind" }
                PadRecordButton { nr: 9; name: "Forward" }
            }
        }
    }
}
