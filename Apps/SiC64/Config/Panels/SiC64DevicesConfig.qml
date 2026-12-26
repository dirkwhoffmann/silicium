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
import Silicium.Preferences
import Sulfur

SettingsPage {

    id: root

    readonly property SiC64Controller controller: SiC64Controller
    readonly property var config: controller.configController

    // A drive can't be connected without a ROM
    readonly property bool hasDriveRom: config.hasVC1541Rom

    readonly property int labelWidth: 100
    readonly property int comboWidth: 220
    readonly property int sectionWidth: 320

    toolbar: ConfigToolbar {

        heading: "Devices Settings"

        menuContent: [

            MenuItem {
                text: "Restore factory defaults..."
                onTriggered: config.restoreDevicesDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {

            onClicked: controller.powerOnOrOff()
        }
    }

    ConfigGrid {

        id: grid

        //
        // Floppy drive 8
        //

        ConfigSection {

            id: drive8
            header: "FLOPPY DRIVE 8"
            size: root.sectionWidth
            checkable: true
            checked: config.DRIVE8_CONNECTED
            checkEnabled: root.hasDriveRom || config.DRIVE8_CONNECTED
            onClicked: config.DRIVE8_CONNECTED = checked;

            SuLabeledComboBox {

                id: autoConfig8
                l: "Config:"
                lwidth: root.labelWidth
                model: ["Derive from ROM", "Custom"]
                controlEnabled: drive8.enabled && root.config.DRIVE8_CONNECTED
                currentIndex: root.config.DRIVE8_AUTO_CONFIG ? 0 : 1
                onCurrentIndexChanged: root.config.DRIVE8_AUTO_CONFIG = currentIndex === 0;
                SuWarning {
                    active: !root.hasDriveRom
                    text: "The drive can't be connected because no floppy drive ROM is installed."
                }
            }

            SuLabeledComboBox {

                l: "Type:"
                lwidth: root.labelWidth
                model: ["Commodore 1541", "Commodore 1541C", "Commodore 1541 II"]
                enabled: autoConfig8.controlEnabled && autoConfig8.currentIndex === 1
                currentIndex: root.config.DRIVE8_TYPE
                onCurrentIndexChanged: root.config.DRIVE8_TYPE = currentIndex;
                SuHelpButton { onClicked: root.help("vc1541-models.md") }
            }

            SuLabeledComboBox {

                l: "Extra RAM:"
                lwidth: root.labelWidth
                // controlWidth: root.comboWidth
                model: ["None", "$8000 - $9FFF", "$6000 - $7FFF", "$4000 - $7FFF"]
                enabled: autoConfig8.controlEnabled && autoConfig8.currentIndex === 1
                currentIndex: config.DRIVE8_RAM
                onCurrentIndexChanged: config.DRIVE8_RAM = currentIndex;
                SuHelpButton { onClicked: root.help("vc1541-ram.md") }
            }

            SuLabeledComboBox {

                l: "Parallel Cable:"
                lwidth: root.labelWidth
                model: ["None", "Standard", "Dolphin"]
                enabled: autoConfig8.controlEnabled && autoConfig8.currentIndex === 1
                currentIndex: config.DRIVE8_PARCABLE
                onCurrentIndexChanged: config.DRIVE8_PARCABLE = currentIndex;
                SuHelpButton { onClicked: root.help("vc1541-parallel-cable.md") }
            }
        }

        //
        // Floppy drive 9
        //

        ConfigSection {

            id: drive9
            header: "FLOPPY DRIVE 9"
            size: root.sectionWidth
            checkable: true
            checked: config.DRIVE9_CONNECTED
            checkEnabled: root.hasDriveRom || config.DRIVE9_CONNECTED
            onClicked: config.DRIVE9_CONNECTED = checked;

            SuLabeledComboBox {

                id: autoConfig9
                l: "Config:"
                lwidth: root.labelWidth
                model: ["Derive from ROM", "Custom"]
                controlEnabled: drive9.enabled && root.config.DRIVE9_CONNECTED
                currentIndex: root.config.DRIVE9_AUTO_CONFIG ? 0 : 1
                onCurrentIndexChanged: root.config.DRIVE9_AUTO_CONFIG = currentIndex === 0;
                SuWarning {
                    active: !root.hasDriveRom
                    text: "The drive can't be connected because no floppy drive ROM is installed."
                }
            }

            SuLabeledComboBox {

                l: "Type:"
                lwidth: root.labelWidth
                // controlWidth: root.comboWidth
                model: ["Commodore 1541", "Commodore 1541C", "Commodore 1541 II"]
                enabled: autoConfig9.controlEnabled && autoConfig9.currentIndex === 1
                currentIndex: root.config.DRIVE9_TYPE
                onCurrentIndexChanged: root.config.DRIVE9_TYPE = currentIndex;
                SuHelpButton { onClicked: root.help("vc1541-models.md") }
            }

            SuLabeledComboBox {

                l: "Extra RAM:"
                lwidth: root.labelWidth
                // controlWidth: root.comboWidth
                model: ["None", "$8000 - $9FFF", "$6000 - $7FFF", "$4000 - $7FFF"]
                enabled: autoConfig9.controlEnabled && autoConfig9.currentIndex === 1
                SuHelpButton { onClicked: root.help("vc1541-ram.md") }
                currentIndex: config.DRIVE9_RAM
                onCurrentIndexChanged: config.DRIVE9_RAM = currentIndex;
            }

            SuLabeledComboBox {

                l: "Parallel Cable:"
                lwidth: root.labelWidth
                // controlWidth: root.comboWidth
                model: ["None", "Standard", "Dolphin"]
                enabled: autoConfig9.controlEnabled && autoConfig9.currentIndex === 1
                SuHelpButton { onClicked: root.help("vc1541-parallel-cable.md") }
                currentIndex: config.DRIVE9_PARCABLE
                onCurrentIndexChanged: config.DRIVE9_PARCABLE = currentIndex;
            }
        }

        //
        // Datasette
        //

        ConfigSection {

            header: "DATASETTE"
            size: root.sectionWidth
            checkable: true

            checked: config.DAT_CONNECT
            onClicked: config.DAT_CONNECT = checked;

            SuLabeledComboBox {

                l: "Type:"
                lwidth: root.labelWidth
                model: ["Commodore 1530"]

                SuHelpButton {
                    onClicked: root.help("datasette.md")
                }

                currentIndex: config.DAT_MODEL
                onCurrentIndexChanged: config.DAT_MODEL = currentIndex;
            }
        }

        //
        // Mouse
        //

        ConfigSection {

            header: "MOUSE"
            size: root.sectionWidth

            SuLabeledComboBox {

                l: "Type:"
                lwidth: root.labelWidth
                model: ["Commodore 1350", "Commodore 1351", "Neos", "Paddle (POTX)", "Paddle (POTY)", "Paddle (POTX + POTY)"]
                SuHelpButton { onClicked: root.help("mouse.md") }
                currentIndex: config.MOUSE_MODEL
                onCurrentIndexChanged: config.MOUSE_MODEL = currentIndex;
            }
        }

        //
        // Joystick
        //

        ConfigSection {

            header: "JOYSTICK"
            size: root.sectionWidth

            SuLabeledCheckBox {

                l: "Auto-fire:"
                lwidth: root.labelWidth
                Layout.fillWidth: true

                checked: config.AUTOFIRE
                onClicked: config.AUTOFIRE = checked;

                SuLabeledSlider {

                    l: "Fast"
                    r: "Slow"
                    // lwidth: 32
                    // rwidth: 32

                    from: 1
                    to: 25

                    value: config.AUTOFIRE_DELAY
                    onMoved: (value) => config.AUTOFIRE_DELAY = value
                }
            }

            SuLabeledCheckBox {

                l: "Burst mode:"
                lwidth: root.labelWidth

                checked: config.AUTOFIRE_BURSTS
                onClicked: config.AUTOFIRE_BURSTS = checked;

                SuLabeledNumberInput {

                    l: "Fire"
                    r: "bullets per burst"
                    controlWidth: 48

                    intValue: config.AUTOFIRE_BULLETS
                    onValueEdited: (value) => config.AUTOFIRE_BULLETS = value
                }
            }
        }
    }
}
