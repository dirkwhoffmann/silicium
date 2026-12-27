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
import Silicium.Components
import Silicium.Controllers
import Sulfur

// "Registers" page of the TIA inspector. It shows all writable registers in the
// same arrangement as the inspector of the original Tiara app. Each register can
// be write-protected (padlock) or watched (eye). The sound registers are part of the
// audio inspector.
SiScrollBox {

    id: root

    required property var tia
    required property int numBase
    required property bool numPadded

    // Fetched once per refresh (the getter assembles a new list)
    readonly property var registers: tia.registers

    color: "transparent"
    borderColor: "transparent"
    padding: 0

    component Box: SiBox {

        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Style.smallSpacing
    }

    component Guards: Si2600TIAGuards {

        tia: root.tia
        registers: root.registers
    }

    component Number: SuLabeledNumberView {

        size: Size.small
        font.weight: 500
        labelWidth: 56
        controlWidth: 32
        bits: 8
        base: root.numBase
        padded: root.numPadded
    }

    // A register that stores a value
    component Reg: RowLayout {

        id: reg

        required property int nr

        spacing: Style.smallSpacing

        Number { label: root.registers[reg.nr].name; value: root.registers[reg.nr].value }
        Guards { nr: reg.nr }
    }

    // A color register with a menu for picking a color
    component ColorReg: RowLayout {

        id: colorReg

        required property int nr
        readonly property int value: root.registers[nr].value

        spacing: Style.smallSpacing

        Number { label: root.registers[colorReg.nr].name; value: colorReg.value }

        AbstractButton {

            id: well

            implicitWidth: 44
            implicitHeight: Size.controlHeight(Size.small)
            onClicked: picker.open()

            background: Rectangle {

                radius: Style.radius
                color: Palette.inset
                border.width: 1
                border.color: Palette.insetBorder
            }
            contentItem: Item {

                Rectangle {

                    anchors { left: parent.left; top: parent.top; bottom: parent.bottom; margins: 3 }
                    width: 22
                    radius: 2
                    color: root.tia.palette[colorReg.value >> 1]
                }
                SuSymbol {

                    anchors { right: parent.right; verticalCenter: parent.verticalCenter; rightMargin: 2 }
                    size: Size.small
                    symbol: "unfold_more"
                }
            }

            SuToolTip { text: qsTr("Pick a color and lock %1").arg(root.registers[colorReg.nr].name) }

            // All TIA colors (one row per hue)
            Popup {

                id: picker

                y: well.height + 2
                margins: 8
                padding: Style.smallSpacing

                background: Rectangle {

                    color: Palette.background
                    border.color: Palette.backgroundBorder
                    radius: Style.radius
                }
                contentItem: Grid {

                    columns: 8

                    Repeater {

                        model: root.tia.palette

                        delegate: Rectangle {

                            id: swatch

                            required property int index
                            required property color modelData

                            width: 24
                            height: 14
                            color: modelData
                            border.width: index === colorReg.value >> 1 ? 2 : 0
                            border.color: Palette.accent

                            TapHandler {

                                onTapped: {

                                    root.tia.setColor(colorReg.nr, swatch.index)
                                    picker.close()
                                }
                            }
                        }
                    }
                }
            }
        }
        Guards { nr: colorReg.nr }
    }

    // A register that triggers an action. The bit is set if the register has been
    // written in the most recent CPU cycle.
    component Strobe: RowLayout {

        id: strobe

        required property int nr

        spacing: Style.smallSpacing

        SuLabeledBitView {

            checked: root.registers[strobe.nr].value !== 0
            suffix: root.registers[strobe.nr].name
            suffixWidth: 50
        }
        Guards { nr: strobe.nr }
    }

    GridLayout {

        id: content

        Layout.fillWidth: true
        Layout.fillHeight: true
        columns: 5
        columnSpacing: Style.mediumSpacing
        rowSpacing: Style.smallSpacing

        //
        // Row 1
        //

        Box {

            title: qsTr("Colors & Collisions")

            ColorReg { nr: 0x09 }   // COLUBK
            ColorReg { nr: 0x08 }   // COLUPF
            ColorReg { nr: 0x06 }   // COLUP0
            ColorReg { nr: 0x07 }   // COLUP1

            // All collision latches (two bits per collision register)
            Number { label: "CX"; controlWidth: 44; bits: 16; value: root.tia.cx }

            VSpacer { }
        }

        Box {

            title: qsTr("Playfield")

            Reg { nr: 0x0D }   // PF0
            Reg { nr: 0x0E }   // PF1
            Reg { nr: 0x0F }   // PF2
            Reg { nr: 0x0A }   // CTRLPF
            VSpacer { }
        }

        Box {

            title: qsTr("Player 0")

            Reg { nr: 0x1B }   // GRP0
            Reg { nr: 0x0B }   // REFP0
            Reg { nr: 0x04 }   // NUSIZ0
            Reg { nr: 0x25 }   // VDELP0
            Reg { nr: 0x20 }   // HMP0
            VSpacer { }
        }

        Box {

            title: qsTr("Player 1")

            Reg { nr: 0x1C }   // GRP1
            Reg { nr: 0x0C }   // REFP1
            Reg { nr: 0x05 }   // NUSIZ1
            Reg { nr: 0x26 }   // VDELP1
            Reg { nr: 0x21 }   // HMP1
            VSpacer { }
        }

        Box {

            title: qsTr("Strobes")
            Layout.rowSpan: 2

            Strobe { nr: 0x02 }   // WSYNC
            Strobe { nr: 0x03 }   // RSYNC
            Strobe { nr: 0x10 }   // RESP0
            Strobe { nr: 0x11 }   // RESP1
            Strobe { nr: 0x12 }   // RESM0
            Strobe { nr: 0x13 }   // RESM1
            Strobe { nr: 0x14 }   // RESBL
            Strobe { nr: 0x2A }   // HMOVE
            Strobe { nr: 0x2B }   // HMCLR
            Strobe { nr: 0x2C }   // CXCLR
            VSpacer { }
        }

        //
        // Row 2
        //

        Box {

            title: qsTr("Beam & Clocks")

            Reg { nr: 0x00 }   // VSYNC
            Reg { nr: 0x01 }   // VBLANK
            VSpacer { }
        }

        Box {

            title: qsTr("Ball")

            Reg { nr: 0x1F }   // ENABL
            Reg { nr: 0x24 }   // HMBL
            Reg { nr: 0x27 }   // VDELBL
            VSpacer { }
        }

        Box {

            title: qsTr("Missile 0")

            Reg { nr: 0x1D }   // ENAM0
            Reg { nr: 0x22 }   // HMM0
            Reg { nr: 0x28 }   // RESMP0
            VSpacer { }
        }

        Box {

            title: qsTr("Missile 1")

            Reg { nr: 0x1E }   // ENAM1
            Reg { nr: 0x23 }   // HMM1
            Reg { nr: 0x29 }   // RESMP1
            VSpacer { }
        }
    }
}
