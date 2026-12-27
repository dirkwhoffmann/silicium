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

// Port of vAmiga's own GUI/Settings/ViewControllers/MemorySettings.swift.
SettingsPage {

    id: root

    readonly property SiAmController controller: SiAmController
    readonly property var config: controller.configController

    readonly property int labelWidth: 70
    readonly property int sectionWidth: 320

    // The memory can only be configured while the machine is off (see
    // Memory::checkOption's isPoweredOff() guards in VACore)
    readonly property bool locked: controller.isPoweredOn

    // Chip Ram address ceiling per Agnus revision (in KB) -- matches
    // HardwareSettingsViewController's 'badAgnus' warning, which compares
    // the selected Chip Ram against AgnusTraits.chipRamLimit for the
    // selected revision.
    readonly property var chipRamLimits: [512, 512, 1024, 2048, 2048]
    readonly property bool badAgnus: chipRamLimits[config.AGNUS_REVISION] < config.MEM_CHIP_RAM

    toolbar: ConfigToolbar {

        heading: "Memory Settings"

        menuContent: [
            SuMenuItem {
                text: "Restore factory defaults..."
                enabled: !root.locked
                onTriggered: config.restoreMemoryDefaults()
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
    }

    ConfigGrid {

        //
        // Memory
        //

        ConfigSection {

            header: "MEMORY"
            size: root.sectionWidth
            rowSpacing: Style.largeSpacing

            SiAmConfigBox {

                enabled: !root.locked
                title: "DRAM"
                subtitle: "%1 - %2".arg(formatAddr(0)).arg(formatAddr(config.MEM_CHIP_RAM * 1024 - 1))

                SuLabeledComboBox {

                    label: "Chip RAM:"
                    labelWidth: root.labelWidth
                    model: ["256 KB", "512 KB", "1024 KB", "2048 KB"]
                    currentIndex: [256, 512, 1024, 2048].indexOf(config.MEM_CHIP_RAM)
                    onCurrentIndexChanged: config.MEM_CHIP_RAM = [256, 512, 1024, 2048][currentIndex]

                    SuWarning {
                        active: root.badAgnus
                        text: "Chip Ram is not fully usable. The selected Agnus revision is limited to address %1 KB.".arg(root.chipRamLimits[config.AGNUS_REVISION])
                    }
                }
            }

            SiAmConfigBox {

                enabled: !root.locked
                title: "DRAM"
                subtitle: "%1 - %2".arg(formatAddr(0xC00000)).arg(formatAddr(0xC00000 + config.MEM_SLOW_RAM * 1024 - 1))
                showInfo: config.MEM_SLOW_RAM > 0

                SuLabeledComboBox {

                    label: "Slow RAM:"
                    labelWidth: root.labelWidth
                    model: ["None", "256 KB", "512 KB", "768 KB", "1024 KB", "1280 KB", "1536 KB"]
                    currentIndex: config.MEM_SLOW_RAM / 256
                    onCurrentIndexChanged: config.MEM_SLOW_RAM = currentIndex * 256
                    SuWarning {}
                }
            }

            SiAmConfigBox {

                enabled: !root.locked
                title: "DRAM"
                subtitle: "%1 - %2".arg(formatAddr(0x200000)).arg(formatAddr(0x200000 + config.MEM_FAST_RAM * 1024 - 1))
                showInfo: config.MEM_FAST_RAM > 0

                SuLabeledComboBox {

                    label: "Fast RAM:"
                    labelWidth: root.labelWidth
                    model: ["None", "64 KB", "128 KB", "256 KB", "512 KB", "1024 KB", "2048 KB", "4096 KB", "8192 KB"]
                    currentIndex: [0, 64, 128, 256, 512, 1024, 2048, 4096, 8192].indexOf(config.MEM_FAST_RAM)
                    onCurrentIndexChanged: config.MEM_FAST_RAM = [0, 64, 128, 256, 512, 1024, 2048, 4096, 8192][currentIndex]
                    SuWarning {}
                }
            }

            SiAmConfigBox {

                // Ramsey maps the motherboard Ram downwards from $08000000
                enabled: !root.locked
                title: root.ram32Info(0x08000000 - config.MEM_MOBO_RAM * 1024, config.MEM_MOBO_RAM)[0]
                subtitle: root.ram32Info(0x08000000 - config.MEM_MOBO_RAM * 1024, config.MEM_MOBO_RAM)[1]
                showInfo: config.MEM_MOBO_RAM > 0

                SuLabeledComboBox {

                    label: "Mobo RAM:"
                    labelWidth: root.labelWidth
                    model: ["None", "1 MB", "2 MB", "4 MB", "8 MB", "16 MB"]
                    currentIndex: [0, 1024, 2048, 4096, 8192, 16384].indexOf(config.MEM_MOBO_RAM)
                    onCurrentIndexChanged: config.MEM_MOBO_RAM = [0, 1024, 2048, 4096, 8192, 16384][currentIndex]
                    SuWarning {}
                }
            }

            SiAmConfigBox {

                // Kickstart usually maps the Zorro III board at $40000000
                enabled: !root.locked
                title: root.ram32Info(0x40000000, config.MEM_Z3_RAM)[0]
                subtitle: root.ram32Info(0x40000000, config.MEM_Z3_RAM)[1]
                showInfo: config.MEM_Z3_RAM > 0

                SuLabeledComboBox {

                    label: "Z3 RAM:"
                    labelWidth: root.labelWidth
                    model: ["None", "16 MB", "32 MB", "64 MB", "128 MB", "256 MB"]
                    currentIndex: [0, 16384, 32768, 65536, 131072, 262144].indexOf(config.MEM_Z3_RAM)
                    onCurrentIndexChanged: config.MEM_Z3_RAM = [0, 16384, 32768, 65536, 131072, 262144][currentIndex]
                    SuWarning {}
                }
            }
        }

        ConfigSection {

            header: "MEMORY PROPERTIES"
            size: root.sectionWidth
            Layout.fillHeight: true

            SuLabeledComboBox {

                label: "Init Pattern:"
                labelWidth: root.labelWidth
                model: ["All zeroes", "All ones", "Randomized"]
                currentIndex: config.MEM_RAM_INIT_PATTERN
                onCurrentIndexChanged: config.MEM_RAM_INIT_PATTERN = currentIndex
                SuWarning {}
            }

            SuLabeledComboBox {

                label: "Unmapped:"
                labelWidth: root.labelWidth
                model: ["Floating", "All zeroes", "All ones"]
                currentIndex: config.MEM_UNMAPPING_TYPE
                onCurrentIndexChanged: config.MEM_UNMAPPING_TYPE = currentIndex
                SuWarning {}
            }

            VSpacer {}
        }
    }

    function formatAddr(addr) {
        return "0x" + addr.toString(16).toUpperCase().padStart(6, "0")
    }

    function formatAddr32(addr) {
        return "0x" + addr.toString(16).toUpperCase().padStart(8, "0")
    }

    // Motherboard Ram and Zorro III Ram are only accessible on an A3000 or
    // A4000 motherboard with a 32-bit CPU (as in vAmiga's Memory panel)
    readonly property bool ramsey: config.MOBO_MODEL === 7 || config.MOBO_MODEL === 8
    readonly property bool cpu24: config.CPU_REVISION <= 2

    function ram32Info(start, size) {
        if (!ramsey) return ["Not accessible", "Requires an A3000 or A4000"]
        if (cpu24) return ["Not accessible", "Requires a 32-bit CPU"]
        return ["DRAM", "%1 - %2".arg(formatAddr32(start)).arg(formatAddr32(start + size * 1024 - 1))]
    }
}
