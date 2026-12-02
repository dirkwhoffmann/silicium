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

// Port of vAmiga's own GUI/Settings/ViewControllers/HardwareSettings.swift.
// ConfigGrid/ConfigSection cards, one per hardware component, matching
// SiC64HardwareConfig's layout.
//
// The toolbar menu lists the Amiga models and sets the machine up with the
// core's model presets, as vAmiga's Summary panel does (see applyModel()).
SettingsPage {

    id: root

    readonly property SiAmController controller: SiAmController
    readonly property var config: controller.configController

    readonly property int labelWidth: 70
    readonly property int sectionWidth: 320

    // Agnus revision, Chip/Slow/Fast Ram and the RTC model can only be
    // changed while the machine is off (see Agnus/Memory/RTC::checkOption's
    // isPoweredOff() guards in VACore) -- the core silently refuses the
    // change otherwise, which used to go unnoticed because nothing ever
    // re-read the rejected value back into the combo box. Gate those rows
    // on this so the panel can't misrepresent a change that never took.
    readonly property bool locked: controller.isPoweredOn

    // Chip Ram address ceiling per Agnus revision (in KB) -- matches
    // HardwareSettingsViewController's 'badAgnus' warning, which compares
    // the selected Chip Ram against AgnusTraits.chipRamLimit for the
    // selected revision.
    readonly property var chipRamLimits: [512, 512, 1024, 2048, 2048]
    readonly property bool badAgnus: chipRamLimits[config.AGNUS_REVISION] < config.MEM_CHIP_RAM

    function cpuInfo(rev) {
        switch (rev) {
            case 0: return ["Motorola MC68000", "A500, A1000, A2000"]
            case 1: return ["Motorola MC68010", "CPU upgrade"]
            case 2: return ["Motorola MC68EC020", "A1200"]
            case 3: return ["Motorola MC68020", "A2620 accelerator"]
            case 4: return ["Motorola MC68EC030", "A4000/030"]
            case 5: return ["Motorola MC68030", "A3000"]
            case 6: return ["Motorola MC68EC040", "CPU upgrade"]
            case 7: return ["Motorola MC68LC040", "CPU upgrade"]
            case 8: return ["Motorola MC68040", "A4000/040"]
            default: return ["Invalid", ""]
        }
    }

    function fpuInfo(rev) {
        switch (rev) {
            case 0: return ["", ""]
            case 1: return ["Motorola MC68881", "Floating-point unit"]
            case 2: return ["Motorola MC68882", "Floating-point unit"]
            default: return ["Invalid", ""]
        }
    }

    function agnusInfo(rev, pal) {
        switch (rev) {
            case 0: return [pal ? "MOS 8367" : "MOS 8361", "A1000, A2000A"]
            case 1: return [pal ? "MOS 8371" : "MOS 8370", "Early A500, A2000"]
            case 2: return ["MOS 8372A", "Later A500, A2000"]
            case 3: return ["MOS 8375", "A500+, A600"]
            case 4: return ["MOS 8374 (Alice)", "A1200, A4000"]
            default: return ["Invalid", ""]
        }
    }

    function deniseInfo(rev) {
        switch (rev) {
            case 0: return ["MOS 8362R8", "A500, A1000, A2000"]
            case 1: return ["MOS 8373R4", "A500+, A600"]
            case 2: return ["MOS 5721 (Lisa)", "A1200, A4000"]
            default: return ["Invalid", ""]
        }
    }

    function ciaInfo(rev) {
        switch (rev) {
            case 0: return ["MOS 8520", "A500, A1000, A2000, A500+"]
            case 1: return ["MOS 8520PL", "A600"]
            default: return ["Invalid", ""]
        }
    }

    function rtcInfo(rev) {
        switch (rev) {
            case 0: return ["", ""]
            case 1: return ["MSM6242B", "A2000, A500+"]
            case 2: return ["RF5C01A", "A3000, A4000"]
            default: return ["Invalid", ""]
        }
    }

    // The Amiga models, in the order of the core's ModelPreset enum
    readonly property var models: [
        "Amiga 500", "Amiga 1000", "Amiga 2000", "Amiga 500+",
        "Amiga 600", "Amiga 1200", "Amiga 3000", "Amiga 4000"
    ]

    // Sets the machine up as the given model (the index into 'models'). The
    // core's preset sets the hardware and the peripherals, but leaves the
    // Kickstart Rom and the video format untouched.
    function applyModel(index) {

        config.applyModelPreset(index)
    }

    toolbar: ConfigToolbar {

        heading: "Hardware Settings"

        // Some of these options can only be changed while the machine is off
        // (see 'locked'), so the models are not on offer while it is on.
        menuContent: [
            SuMenuItem {
                text: root.models[0]
                enabled: !root.locked
                onTriggered: root.applyModel(0)
            },
            SuMenuItem {
                text: root.models[1]
                enabled: !root.locked
                onTriggered: root.applyModel(1)
            },
            SuMenuItem {
                text: root.models[2]
                enabled: !root.locked
                onTriggered: root.applyModel(2)
            },
            SuMenuItem {
                text: root.models[3]
                enabled: !root.locked
                onTriggered: root.applyModel(3)
            },
            SuMenuItem {
                text: root.models[4]
                enabled: !root.locked
                onTriggered: root.applyModel(4)
            },
            SuMenuItem {
                text: root.models[5]
                enabled: !root.locked
                onTriggered: root.applyModel(5)
            },
            SuMenuItem {
                text: root.models[6]
                enabled: !root.locked
                onTriggered: root.applyModel(6)
            },
            SuMenuItem {
                text: root.models[7]
                enabled: !root.locked
                onTriggered: root.applyModel(7)
            }
        ]

        HSpacer { }

        ConfigLock {
            onClicked: controller.powerOnOrOff()
        }
    }

    component InfoBox: RowLayout {

        property string title: ""
        property string subtitle: ""

        Layout.leftMargin: root.labelWidth + Style.smallSpacing
        spacing: Style.smallSpacing
        visible: title !== ""

        Image {
            source: Assets.iconUrl(Assets.RomPlain)
            Layout.preferredWidth: 36
            Layout.preferredHeight: 36
            fillMode: Image.PreserveAspectFit
        }

        ColumnLayout {
            spacing: 0
            SuLabel { text: title; color: Palette.primary; size: Size.regular; font.bold: false }
            SuLabel { text: subtitle; color: Palette.secondary; size: Size.small; visible: subtitle !== "" }
        }
    }

    // A label+combo(s) row (the row's own contents go in via the default
    // property) paired with the InfoBox describing the current selection.
    component ConfigBox: ColumnLayout {

        id: box

        property string title: ""
        property string subtitle: ""

        // Lets a caller hide the InfoBox on its own (e.g. Slow/Fast Ram,
        // whose row stays visible at 0 KB but whose info line shouldn't).
        property bool showInfo: title !== ""

        default property alias content: row.data

        spacing: Style.mediumSpacing
        opacity: enabled ? 1.0 : 0.4

        RowLayout {
            id: row
            spacing: Style.smallSpacing
        }

        InfoBox {
            title: box.title
            subtitle: box.subtitle
            visible: box.showInfo
        }
    }

    ConfigGrid {

        id: grid

        //
        // Chipset
        //

        ConfigSection {

            header: "CHIPSET"
            size: root.sectionWidth
            rowSpacing: Style.largeSpacing

            Layout.rowSpan: 2

            ConfigBox {

                title: root.cpuInfo(config.CPU_REVISION)[0]
                subtitle: root.cpuInfo(config.CPU_REVISION)[1]

                SuLabeledComboBox {

                    l: "CPU:"
                    lwidth: root.labelWidth
                    model: ["68000", "68010", "68EC020", "68020", "68EC030",
                            "68030", "68EC040", "68LC040", "68040"]
                    currentIndex: config.CPU_REVISION
                    onCurrentIndexChanged: config.CPU_REVISION = currentIndex
                }

                SuLabeledComboBox {

                    controlWidth: 90

                    /* CPU.OVERCLOCKING is a plain multiplier of the 7.09 MHz
                     * base clock (Moira::sync() runs 2 * overclocking micro-
                     * cycles per DMA cycle), so the multipliers we offer are
                     * the tags. 0 and 1 both mean unaccelerated; the core
                     * stores 0.
                     */
                    model: ["7 MHz", "14 MHz", "28 MHz", "56 MHz"]
                    tags: [0, 2, 4, 8]
                    currentIndex: config.CPU_OVERCLOCKING
                    onCurrentIndexChanged: config.CPU_OVERCLOCKING = currentIndex
                }
            }

            ConfigBox {

                title: root.fpuInfo(config.CPU_COPROCESSOR)[0]
                subtitle: root.fpuInfo(config.CPU_COPROCESSOR)[1]

                SuLabeledComboBox {

                    l: "FPU:"
                    lwidth: root.labelWidth
                    model: ["None", "68881", "68882"]
                    currentIndex: config.CPU_COPROCESSOR
                    onCurrentIndexChanged: config.CPU_COPROCESSOR = currentIndex
                }
            }

            ConfigBox {

                title: root.agnusInfo(config.AGNUS_REVISION, config.AMIGA_VIDEO_FORMAT === 0)[0]
                subtitle: root.agnusInfo(config.AGNUS_REVISION, config.AMIGA_VIDEO_FORMAT === 0)[1]

                SuLabeledComboBox {

                    l: "Agnus:"
                    lwidth: root.labelWidth
                    enabled: !root.locked
                    model: ["Early OCS", "OCS", "ECS (1MB)", "ECS (2MB)", "AGA"]
                    currentIndex: config.AGNUS_REVISION
                    onCurrentIndexChanged: config.AGNUS_REVISION = currentIndex
                }

                SuLabeledComboBox {

                    controlWidth: 90
                    model: ["PAL", "NTSC"]
                    currentIndex: config.AMIGA_VIDEO_FORMAT
                    onCurrentIndexChanged: config.AMIGA_VIDEO_FORMAT = currentIndex
                }
            }

            ConfigBox {

                title: root.deniseInfo(config.DENISE_REVISION)[0]
                subtitle: root.deniseInfo(config.DENISE_REVISION)[1]

                SuLabeledComboBox {

                    l: "Denise:"
                    lwidth: root.labelWidth
                    model: ["OCS", "ECS", "AGA"]
                    currentIndex: config.DENISE_REVISION
                    onCurrentIndexChanged: config.DENISE_REVISION = currentIndex
                }
            }

            ConfigBox {

                title: root.ciaInfo(config.CIA_A_REVISION)[0]
                subtitle: root.ciaInfo(config.CIA_A_REVISION)[1]

                SuLabeledComboBox {

                    l: "CIAs:"
                    lwidth: root.labelWidth
                    model: ["DIP", "PLCC"]
                    currentIndex: config.CIA_A_REVISION
                    onCurrentIndexChanged: { config.CIA_A_REVISION = currentIndex; config.CIA_B_REVISION = currentIndex }
                }
            }

            ConfigBox {

                enabled: !root.locked
                title: root.rtcInfo(config.RTC_MODEL)[0]
                subtitle: root.rtcInfo(config.RTC_MODEL)[1]

                SuLabeledComboBox {

                    l: "RTC:"
                    lwidth: root.labelWidth
                    model: ["None", "OKI", "Ricoh"]
                    currentIndex: config.RTC_MODEL
                    onCurrentIndexChanged: config.RTC_MODEL = currentIndex
                }
            }
        }

        //
        // Memory
        //

        ConfigSection {

            header: "MEMORY"
            size: root.sectionWidth
            rowSpacing: Style.largeSpacing

            // Chipset spans both grid rows on the left, which is taller than
            // this card's own content -- GridLayout then stretches this
            // row to match, and without this the Pane's default fillHeight
            // would stretch into that extra space (via its trailing
            // VSpacer), showing up as a gap below the last row here that
            // grows or shrinks with whatever collapses (e.g. Fast Ram's
            // info line at 0 KB). Size to content instead.
            Layout.fillHeight: false

            ConfigBox {

                enabled: !root.locked
                title: "DRAM"
                subtitle: "%1 - %2".arg(formatAddr(0)).arg(formatAddr(config.MEM_CHIP_RAM * 1024 - 1))

                SuSymbol {
                    visible: root.badAgnus
                    symbol: "warning"
                    color: Palette.statusWarning
                    ToolTip.visible: badAgnusHover.hovered
                    ToolTip.text: "Chip Ram is not fully usable. The selected Agnus revision is limited to address %1 KB.".arg(root.chipRamLimits[config.AGNUS_REVISION])
                    HoverHandler {
                        id: badAgnusHover
                    }
                }

                SuLabeledComboBox {

                    l: "Chip RAM:"
                    lwidth: root.labelWidth
                    model: ["256 KB", "512 KB", "1024 KB", "2048 KB"]
                    currentIndex: [256, 512, 1024, 2048].indexOf(config.MEM_CHIP_RAM)
                    onCurrentIndexChanged: config.MEM_CHIP_RAM = [256, 512, 1024, 2048][currentIndex]
                }
            }

            ConfigBox {

                enabled: !root.locked
                title: "DRAM"
                subtitle: "%1 - %2".arg(formatAddr(0xC00000)).arg(formatAddr(0xC00000 + config.MEM_SLOW_RAM * 1024 - 1))
                showInfo: config.MEM_SLOW_RAM > 0

                SuLabeledComboBox {

                    l: "Slow RAM:"
                    lwidth: root.labelWidth
                    model: ["None", "256 KB", "512 KB", "768 KB", "1024 KB", "1280 KB", "1536 KB"]
                    currentIndex: config.MEM_SLOW_RAM / 256
                    onCurrentIndexChanged: config.MEM_SLOW_RAM = currentIndex * 256
                }
            }

            ConfigBox {

                enabled: !root.locked
                title: "DRAM"
                subtitle: "%1 - %2".arg(formatAddr(0x200000)).arg(formatAddr(0x200000 + config.MEM_FAST_RAM * 1024 - 1))
                showInfo: config.MEM_FAST_RAM > 0

                SuLabeledComboBox {

                    l: "Fast RAM:"
                    lwidth: root.labelWidth
                    model: ["None", "64 KB", "128 KB", "256 KB", "512 KB", "1024 KB", "2048 KB", "4096 KB", "8192 KB"]
                    currentIndex: [0, 64, 128, 256, 512, 1024, 2048, 4096, 8192].indexOf(config.MEM_FAST_RAM)
                    onCurrentIndexChanged: config.MEM_FAST_RAM = [0, 64, 128, 256, 512, 1024, 2048, 4096, 8192][currentIndex]
                }
            }

            ConfigBox {

                // Ramsey maps the motherboard Ram downwards from $08000000
                enabled: !root.locked
                title: root.ram32Info(0x08000000 - config.MEM_MOBO_RAM * 1024, config.MEM_MOBO_RAM)[0]
                subtitle: root.ram32Info(0x08000000 - config.MEM_MOBO_RAM * 1024, config.MEM_MOBO_RAM)[1]
                showInfo: config.MEM_MOBO_RAM > 0

                SuLabeledComboBox {

                    l: "Mobo RAM:"
                    lwidth: root.labelWidth
                    model: ["None", "1 MB", "2 MB", "4 MB", "8 MB", "16 MB"]
                    currentIndex: [0, 1024, 2048, 4096, 8192, 16384].indexOf(config.MEM_MOBO_RAM)
                    onCurrentIndexChanged: config.MEM_MOBO_RAM = [0, 1024, 2048, 4096, 8192, 16384][currentIndex]
                }
            }

            ConfigBox {

                // Kickstart usually maps the Zorro III board at $40000000
                enabled: !root.locked
                title: root.ram32Info(0x40000000, config.MEM_Z3_RAM)[0]
                subtitle: root.ram32Info(0x40000000, config.MEM_Z3_RAM)[1]
                showInfo: config.MEM_Z3_RAM > 0

                SuLabeledComboBox {

                    l: "Z3 RAM:"
                    lwidth: root.labelWidth
                    model: ["None", "16 MB", "32 MB", "64 MB", "128 MB", "256 MB"]
                    currentIndex: [0, 16384, 32768, 65536, 131072, 262144].indexOf(config.MEM_Z3_RAM)
                    onCurrentIndexChanged: config.MEM_Z3_RAM = [0, 16384, 32768, 65536, 131072, 262144][currentIndex]
                }
            }
        }

        ConfigSection {

            header: "MEMORY PROPERTIES"
            size: root.sectionWidth
            Layout.fillHeight: true

            SuLabeledComboBox {

                // The motherboard determines the bus width and the memory map
                // (raw values of the core's MotherboardModel enum)
                l: "Motherboard:"
                lwidth: root.labelWidth
                model: ["Amiga 500", "Amiga 500+", "Amiga 600", "Amiga 1000",
                        "Amiga 2000 (Rev A)", "Amiga 2000 (Rev B)", "Amiga 1200",
                        "Amiga 3000", "Amiga 4000"]
                currentIndex: config.MOBO_MODEL
                onCurrentIndexChanged: config.MOBO_MODEL = currentIndex
            }

            SuLabeledComboBox {

                l: "Init Pattern:"
                lwidth: root.labelWidth
                model: ["All zeroes", "All ones", "Randomized"]
                currentIndex: config.MEM_RAM_INIT_PATTERN
                onCurrentIndexChanged: config.MEM_RAM_INIT_PATTERN = currentIndex
            }

            SuLabeledComboBox {

                l: "Unmapped:"
                lwidth: root.labelWidth
                model: ["Floating", "All zeroes", "All ones"]
                currentIndex: config.MEM_UNMAPPING_TYPE
                onCurrentIndexChanged: config.MEM_UNMAPPING_TYPE = currentIndex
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
