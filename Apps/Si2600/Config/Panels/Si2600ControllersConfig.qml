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

SettingsPage {

    id: root

    readonly property Si2600Controller controller: Si2600Controller
    readonly property var config: controller.configController

    readonly property int labelWidth: 100
    readonly property int comboWidth: 200
    readonly property int sectionWidth: 320

    toolbar: ConfigToolbar {

        heading: "Controller Settings"

        menuContent: [

            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreControllersDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
    }

    ConfigGrid {

        //
        // Control ports and joystick (left column)
        //

        ColumnLayout {

            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            spacing: Style.largeSpacing

            ConfigSection {

                header: "CONTROL PORT 1"
                size: root.sectionWidth

                SuLabeledComboBox {

                    label: "Device:"
                    labelWidth: root.labelWidth
                    controlWidth: root.comboWidth
                    enabled: !config.PORT_AUTO_DETECT0
                    model: ["None", "Joystick", "Paddles", "Keypad"]

                    currentIndex: config.PORT_DEVICE0
                    onCurrentIndexChanged: config.PORT_DEVICE0 = currentIndex
                }

                SuLabeledCheckBox {

                    labelWidth: root.labelWidth
                    suffix: "Choose automatically"

                    checked: config.PORT_AUTO_DETECT0
                    onClicked: config.PORT_AUTO_DETECT0 = checked
                }
            }

            ConfigSection {

                header: "CONTROL PORT 2"
                size: root.sectionWidth

                SuLabeledComboBox {

                    label: "Device:"
                    labelWidth: root.labelWidth
                    controlWidth: root.comboWidth
                    enabled: !config.PORT_AUTO_DETECT1
                    model: ["None", "Joystick", "Paddles", "Keypad"]

                    currentIndex: config.PORT_DEVICE1
                    onCurrentIndexChanged: config.PORT_DEVICE1 = currentIndex
                }

                SuLabeledCheckBox {

                    labelWidth: root.labelWidth
                    suffix: "Choose automatically"

                    checked: config.PORT_AUTO_DETECT1
                    onClicked: config.PORT_AUTO_DETECT1 = checked
                }
            }

            ConfigSection {

                header: "JOYSTICK"
                size: root.sectionWidth

                SuLabeledCheckBox {

                    label: "Auto-fire:"
                    labelWidth: root.labelWidth
                    Layout.fillWidth: true

                    checked: config.AUTOFIRE
                    onClicked: config.AUTOFIRE = checked

                    SuLabeledSlider {

                        label: "Fast"
                        suffix: "Slow"
                        from: 1
                        to: 25

                        value: config.AUTOFIRE_DELAY
                        onMoved: (value) => config.AUTOFIRE_DELAY = value
                    }
                }

                SuLabeledCheckBox {

                    label: "Burst mode:"
                    labelWidth: root.labelWidth

                    checked: config.AUTOFIRE_BURSTS
                    onClicked: config.AUTOFIRE_BURSTS = checked

                    SuLabeledNumberInput {

                        label: "Fire"
                        suffix: "bullets per burst"
                        controlWidth: 48
                        minValue: 1

                        value: config.AUTOFIRE_BULLETS
                        onValueEdited: (value) => config.AUTOFIRE_BULLETS = value
                    }
                }
            }
        }

        //
        // Keys (right column), printed on top of the joystick image
        //

        Item {

            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: true
            Layout.fillHeight: true

            Image {

                anchors.fill: parent
                anchors.topMargin: 120
                source: Assets.iconUrl(Assets.AtariJoystick)
                fillMode: Image.PreserveAspectFit
                horizontalAlignment: Image.AlignHCenter
                verticalAlignment: Image.AlignBottom
                mipmap: true
            }

            ConfigSection {

                anchors.left: parent.left
                anchors.right: parent.right

                header: "KEYS"
                size: root.sectionWidth
                spacerHeight: 0

                SuLabel { text: "F1 = Select"; size: Size.small }
                SuLabel { text: "F2 = Reset"; size: Size.small }
                SuLabel { text: "F3 = Color / B&W"; size: Size.small }

                /*
                SuLabel { text: "Console: F1 = Select, F2 = Reset, F3 = Color / B&W"; size: Size.small }
                SuLabel { text: "F4 = Difficulty (left), F5 = Difficulty (right)"; size: Size.small }
                SuLabel { text: "Left keypad: 123 QWE ASD ZXC"; size: Size.small }
                SuLabel { text: "Right keypad: number pad (0 = *, . = 0, Enter = #)"; size: Size.small }
                */
            }
        }
    }
}
