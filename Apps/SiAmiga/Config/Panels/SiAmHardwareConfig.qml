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

    // Agnus revision and RTC model can only be changed while the machine is
    // off (see Agnus/RTC::checkOption's isPoweredOff() guards in VACore) -- the core silently refuses the
    // change otherwise, which used to go unnoticed because nothing ever
    // re-read the rejected value back into the combo box. Gate those rows
    // on this so the panel can't misrepresent a change that never took.
    readonly property bool locked: controller.isPoweredOn

    function cpuInfo(rev) {
        switch (rev) {
            case 0: return ["Motorola MC68000", "A500, A1000, A2000, CDTV"]
            case 1: return ["Motorola MC68010", "CPU upgrade"]
            case 2: return ["Motorola MC68EC020", "A1200, CD32"]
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
            case 2: return ["MOS 8372A", "Later A500, A2000, CDTV"]
            case 3: return ["MOS 8375", "A500+, A600"]
            case 4: return ["MOS 8374 (Alice)", "A1200, CD32, A4000"]
            default: return ["Invalid", ""]
        }
    }

    function deniseInfo(rev) {
        switch (rev) {
            case 0: return ["MOS 8362R8", "A500, A1000, A2000, CDTV"]
            case 1: return ["MOS 8373R4", "A500+, A600"]
            case 2: return ["MOS 5721 (Lisa)", "A1200, CD32, A4000"]
            default: return ["Invalid", ""]
        }
    }

    function ciaInfo(rev) {
        switch (rev) {
            case 0: return ["MOS 8520", "A500, A1000, A2000, A500+, CDTV"]
            case 1: return ["MOS 8520PL", "A600"]
            default: return ["Invalid", ""]
        }
    }

    function rtcInfo(rev) {
        switch (rev) {
            case 0: return ["", ""]
            case 1: return ["MSM6242B", "A2000, A500+, CDTV"]
            case 2: return ["RF5C01A", "A3000, A4000"]
            default: return ["Invalid", ""]
        }
    }

    // The Amiga models, in the order of the core's ModelPreset enum
    readonly property var models: [
        "Amiga 500", "Amiga 1000", "Amiga 2000", "Amiga 500+",
        "Amiga 600", "Amiga 1200", "Amiga 3000", "Amiga 4000",
        "Amiga CD32", "Commodore CDTV"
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
            },
            SuMenuItem {
                text: root.models[8]
                enabled: !root.locked
                onTriggered: root.applyModel(8)
            },
            SuMenuItem {
                text: root.models[9]
                enabled: !root.locked
                onTriggered: root.applyModel(9)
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
        // Chipset
        //

        ConfigSection {

            header: "CHIPSET"
            size: root.sectionWidth
            rowSpacing: Style.largeSpacing

            SiAmConfigBox {

                title: root.cpuInfo(config.CPU_REVISION)[0]
                subtitle: root.cpuInfo(config.CPU_REVISION)[1]

                SuLabeledComboBox {

                    label: "CPU:"
                    labelWidth: root.labelWidth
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

            SiAmConfigBox {

                title: root.fpuInfo(config.CPU_COPROCESSOR)[0]
                subtitle: root.fpuInfo(config.CPU_COPROCESSOR)[1]

                SuLabeledComboBox {

                    label: "FPU:"
                    labelWidth: root.labelWidth
                    model: ["None", "68881", "68882"]
                    currentIndex: config.CPU_COPROCESSOR
                    onCurrentIndexChanged: config.CPU_COPROCESSOR = currentIndex
                }
            }

            SiAmConfigBox {

                title: root.agnusInfo(config.AGNUS_REVISION, config.AMIGA_VIDEO_FORMAT === 0)[0]
                subtitle: root.agnusInfo(config.AGNUS_REVISION, config.AMIGA_VIDEO_FORMAT === 0)[1]

                SuLabeledComboBox {

                    label: "Agnus:"
                    labelWidth: root.labelWidth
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

            SiAmConfigBox {

                title: root.deniseInfo(config.DENISE_REVISION)[0]
                subtitle: root.deniseInfo(config.DENISE_REVISION)[1]

                SuLabeledComboBox {

                    label: "Denise:"
                    labelWidth: root.labelWidth
                    model: ["OCS", "ECS", "AGA"]
                    currentIndex: config.DENISE_REVISION
                    onCurrentIndexChanged: config.DENISE_REVISION = currentIndex
                }
            }

            SiAmConfigBox {

                title: root.ciaInfo(config.CIA_A_REVISION)[0]
                subtitle: root.ciaInfo(config.CIA_A_REVISION)[1]

                SuLabeledComboBox {

                    label: "CIAs:"
                    labelWidth: root.labelWidth
                    model: ["DIP", "PLCC"]
                    currentIndex: config.CIA_A_REVISION
                    onCurrentIndexChanged: { config.CIA_A_REVISION = currentIndex; config.CIA_B_REVISION = currentIndex }
                }
            }

            SiAmConfigBox {

                enabled: !root.locked
                title: root.rtcInfo(config.RTC_MODEL)[0]
                subtitle: root.rtcInfo(config.RTC_MODEL)[1]

                SuLabeledComboBox {

                    label: "RTC:"
                    labelWidth: root.labelWidth
                    model: ["None", "OKI", "Ricoh"]
                    currentIndex: config.RTC_MODEL
                    onCurrentIndexChanged: config.RTC_MODEL = currentIndex
                }
            }
        }

        //
        // Motherboard
        //

        ConfigSection {

            header: "MOTHERBOARD"
            size: root.sectionWidth
            Layout.fillHeight: false
            Layout.alignment: Qt.AlignTop

            SuLabeledComboBox {

                // The motherboard determines the bus width and the memory map
                // (raw values of the core's MotherboardModel enum)
                label: "Model:"
                labelWidth: root.labelWidth
                model: ["Amiga 500", "Amiga 500+", "Amiga 600", "Amiga 1000",
                        "Amiga 2000 (Rev A)", "Amiga 2000 (Rev B)", "Amiga 1200",
                        "Amiga 3000", "Amiga 4000", "Amiga CD32", "Commodore CDTV"]
                currentIndex: config.MOBO_MODEL
                onCurrentIndexChanged: config.MOBO_MODEL = currentIndex
            }
        }
    }
}
