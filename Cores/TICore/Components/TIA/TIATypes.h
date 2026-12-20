// -----------------------------------------------------------------------------
// This file is part of Tiara
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "BasicTypes.h"

namespace tiara {

//
// Enumerations
//

/// TIA chip revision
enum class TIARevision : long
{
    NTSC,       ///< Native NTSC gaming console
    PAL,        ///< Native PAL gaming console
    SECAM,      ///< Native SECAM gaming console
    NTSC50,     ///< Hybrid model (PAL console with NTSC colors)
    PAL60,      ///< Hybrid model (NTSC console with PAL colors)
    SECAM60     ///< Hybrid model (NTSC console with SECAM colors)
};

struct TIARevisionEnum : utl::Reflectable<TIARevisionEnum, TIARevision> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TIARevision::SECAM60);

    static const char *_key(TIARevision value)
    {
        switch (value) {

            case TIARevision::NTSC:      return "NTSC";
            case TIARevision::PAL:       return "PAL";
            case TIARevision::SECAM:     return "SECAM";
            case TIARevision::NTSC50:    return "NTSC50";
            case TIARevision::PAL60:     return "PAL60";
            case TIARevision::SECAM60:   return "SECAM60";
        }
        return "???";
    }

    static const char *help(TIARevision value)
    {
        return "";
    }
};

/// TIA color palette
enum class TIAPalette : long
{
    NTSC,   ///< NTSC color palette
    PAL,    ///< PAL color palette
    SECAM   ///< SECAM color palette
};

struct TIAPaletteEnum : utl::Reflectable<TIAPaletteEnum, TIAPalette> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TIAPalette::SECAM);

    static const char *_key(TIAPalette value)
    {
        switch (value) {

            case TIAPalette::NTSC:  return "NTSC";
            case TIAPalette::PAL:   return "PAL";
            case TIAPalette::SECAM: return "SECAM";
        }
        return "???";
    }

    static const char *help(TIAPalette value)
    {
        return "";
    }
};

/* TIA registers. In the address space, the readable registers appear at the
 * addresses 00 to 0D. They are moved to 30 to 3D to give each register a number
 * of its own.
 */
/// TIA registers
enum TIARegister : long
{
    // Writable
    TIA_VSYNC,      ///< 00   ......1.   vertical sync set-clear
    TIA_VBLANK,     ///< 01   11....1.   vertical blank set-clear
    TIA_WSYNC,      ///< 02   <strobe>   wait for leading edge of horizontal blank
    TIA_RSYNC,      ///< 03   <strobe>   reset horizontal sync counter
    TIA_NUSIZ0,     ///< 04   ..111111   number-size player-missile 0
    TIA_NUSIZ1,     ///< 05   ..111111   number-size player-missile 1
    TIA_COLUP0,     ///< 06   1111111.   color-lum player 0 and missile 0
    TIA_COLUP1,     ///< 07   1111111.   color-lum player 1 and missile 1
    TIA_COLUPF,     ///< 08   1111111.   color-lum playfield and ball
    TIA_COLUBK,     ///< 09   1111111.   color-lum background
    TIA_CTRLPF,     ///< 0A   ..11.111   control playfield ball size & collisions
    TIA_REFP0,      ///< 0B   ....1...   reflect player 0
    TIA_REFP1,      ///< 0C   ....1...   reflect player 1
    TIA_PF0,        ///< 0D   1111....   playfield register byte 0
    TIA_PF1,        ///< 0E   11111111   playfield register byte 1
    TIA_PF2,        ///< 0F   11111111   playfield register byte 2
    TIA_RESP0,      ///< 10   <strobe>   reset player 0
    TIA_RESP1,      ///< 11   <strobe>   reset player 1
    TIA_RESM0,      ///< 12   <strobe>   reset missile 0
    TIA_RESM1,      ///< 13   <strobe>   reset missile 1
    TIA_RESBL,      ///< 14   <strobe>   reset ball
    TIA_AUDC0,      ///< 15   ....1111   audio control 0
    TIA_AUDC1,      ///< 16   ....1111   audio control 1
    TIA_AUDF0,      ///< 17   ...11111   audio frequency 0
    TIA_AUDF1,      ///< 18   ...11111   audio frequency 1
    TIA_AUDV0,      ///< 19   ....1111   audio volume 0
    TIA_AUDV1,      ///< 1A   ....1111   audio volume 1
    TIA_GRP0,       ///< 1B   11111111   graphics player 0
    TIA_GRP1,       ///< 1C   11111111   graphics player 1
    TIA_ENAM0,      ///< 1D   ......1.   graphics (enable) missile 0
    TIA_ENAM1,      ///< 1E   ......1.   graphics (enable) missile 1
    TIA_ENABL,      ///< 1F   ......1.   graphics (enable) ball
    TIA_HMP0,       ///< 20   1111....   horizontal motion player 0
    TIA_HMP1,       ///< 21   1111....   horizontal motion player 1
    TIA_HMM0,       ///< 22   1111....   horizontal motion missile 0
    TIA_HMM1,       ///< 23   1111....   horizontal motion missile 1
    TIA_HMBL,       ///< 24   1111....   horizontal motion ball
    TIA_VDELP0,     ///< 25   .......1   vertical delay player 0
    TIA_VDELP1,     ///< 26   .......1   vertical delay player 1
    TIA_VDELBL,     ///< 27   .......1   vertical delay ball
    TIA_RESMP0,     ///< 28   ......1.   reset missile 0 to player 0
    TIA_RESMP1,     ///< 29   ......1.   reset missile 1 to player 1
    TIA_HMOVE,      ///< 2A   <strobe>   apply horizontal motion
    TIA_HMCLR,      ///< 2B   <strobe>   clear horizontal motion registers
    TIA_CXCLR,      ///< 2C   <strobe>   clear collision latches

    // Unmapped
    TIA_2D,         ///< 2D   unused
    TIA_2E,         ///< 2E   unused
    TIA_2F,         ///< 2F   unused

    // Readable
    TIA_CXM0P,      ///< 30   11......   read collision M0-P1, M0-P0 (Bit 7,6
    TIA_CXM1P,      ///< 31   11......   read collision M1-P0, M1-P1
    TIA_CXP0FB,     ///< 32   11......   read collision P0-PF, P0-BL
    TIA_CXP1FB,     ///< 33   11......   read collision P1-PF, P1-BL
    TIA_CXM0FB,     ///< 34   11......   read collision M0-PF, M0-BL
    TIA_CXM1FB,     ///< 35   11......   read collision M1-PF, M1-BL
    TIA_CXBLPF,     ///< 36   1.......   read collision BL-PF, unused
    TIA_CXPPMM,     ///< 37   11......   read collision P0-P1, M0-M1
    TIA_INPT0,      ///< 38   1.......   read pot port
    TIA_INPT1,      ///< 39   1.......   read pot port
    TIA_INPT2,      ///< 3A   1.......   read pot port
    TIA_INPT3,      ///< 3B   1.......   read pot port
    TIA_INPT4,      ///< 3C   1.......   read input
    TIA_INPT5,      ///< 3D   1.......   read input

    // Unmapped
    TIA_3E,         ///< 3E  unused
    TIA_3F,         ///< 3F  unused

    // Placeholder
    TIA_VOID
};

struct TIARegisterEnum : utl::Reflectable<TIARegisterEnum, TIARegister> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TIA_VOID);

    static const char *_key(TIARegister value)
    {
        switch (value) {

            case TIA_VSYNC:     return "VSYNC";
            case TIA_VBLANK:    return "VBLANK";
            case TIA_WSYNC:     return "WSYNC";
            case TIA_RSYNC:     return "RSYNC";
            case TIA_NUSIZ0:    return "NUSIZ0";
            case TIA_NUSIZ1:    return "NUSIZ1";
            case TIA_COLUP0:    return "COLUP0";
            case TIA_COLUP1:    return "COLUP1";
            case TIA_COLUPF:    return "COLUPF";
            case TIA_COLUBK:    return "COLUBK";
            case TIA_CTRLPF:    return "CTRLPF";
            case TIA_REFP0:     return "REFP0";
            case TIA_REFP1:     return "REFP1";
            case TIA_PF0:       return "PF0";
            case TIA_PF1:       return "PF1";
            case TIA_PF2:       return "PF2";
            case TIA_RESP0:     return "RESP0";
            case TIA_RESP1:     return "RESP1";
            case TIA_RESM0:     return "RESM0";
            case TIA_RESM1:     return "RESM1";
            case TIA_RESBL:     return "RESBL";
            case TIA_AUDC0:     return "AUDC0";
            case TIA_AUDC1:     return "AUDC1";
            case TIA_AUDF0:     return "AUDF0";
            case TIA_AUDF1:     return "AUDF1";
            case TIA_AUDV0:     return "AUDV0";
            case TIA_AUDV1:     return "AUDV1";
            case TIA_GRP0:      return "GRP0";
            case TIA_GRP1:      return "GRP1";
            case TIA_ENAM0:     return "ENAM0";
            case TIA_ENAM1:     return "ENAM1";
            case TIA_ENABL:     return "ENABL";
            case TIA_HMP0:      return "HMP0";
            case TIA_HMP1:      return "HMP1";
            case TIA_HMM0:      return "HMM0";
            case TIA_HMM1:      return "HMM1";
            case TIA_HMBL:      return "HMBL";
            case TIA_VDELP0:    return "VDELP0";
            case TIA_VDELP1:    return "VDELP1";
            case TIA_VDELBL:    return "VDELBL";
            case TIA_RESMP0:    return "RESMP0";
            case TIA_RESMP1:    return "RESMP1";
            case TIA_HMOVE:     return "HMOVE";
            case TIA_HMCLR:     return "HMCLR";
            case TIA_CXCLR:     return "CXCLR";

            case TIA_2D:        return "2D";
            case TIA_2E:        return "2E";
            case TIA_2F:        return "2F";

            case TIA_CXM0P:     return "CXM0P";
            case TIA_CXM1P:     return "CXM1P";
            case TIA_CXP0FB:    return "CXP0FB";
            case TIA_CXP1FB:    return "CXP1FB";
            case TIA_CXM0FB:    return "CXM0FB";
            case TIA_CXM1FB:    return "CXM1FB";
            case TIA_CXBLPF:    return "CXBLPF";
            case TIA_CXPPMM:    return "CXPPMM";
            case TIA_INPT0:     return "INPT0";
            case TIA_INPT1:     return "INPT1";
            case TIA_INPT2:     return "INPT2";
            case TIA_INPT3:     return "INPT3";
            case TIA_INPT4:     return "INPT4";
            case TIA_INPT5:     return "INPT5";

            case TIA_3E:        return "3E";
            case TIA_3F:        return "3F";

            case TIA_VOID:      return "VOID";
        }
        return "???";
    }

    static const char *help(TIARegister value)
    {
        return "";
    }
};

/// Movable and fixed objects
enum TIAObject : long
{
    TIA_PF,         ///< Playfield
    TIA_BL,         ///< Ball
    TIA_M0,         ///< First missile
    TIA_M1,         ///< Second missile
    TIA_P0,         ///< First player
    TIA_P1          ///< Second player
};

struct TIAObjectEnum : utl::Reflectable<TIAObjectEnum, TIAObject> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TIA_P1);

    static const char *_key(TIAObject value)
    {
        switch (value) {

            case TIA_PF:    return "PF";
            case TIA_BL:    return "BL";
            case TIA_M0:    return "M0";
            case TIA_M1:    return "M1";
            case TIA_P0:    return "P0";
            case TIA_P1:    return "P1";
        }
        return "???";
    }

    static const char *help(TIAObject value)
    {
        return "";
    }
};

/// Color registers
enum TIAColor : u8
{
    TIA_COLOR_P0,   ///< Player 0 and Missile 0
    TIA_COLOR_P1,   ///< Player 1 and Missile 1
    TIA_COLOR_PF,   ///< Playfield
    TIA_COLOR_BK    ///< Background
};

struct TIAColorEnum : utl::Reflectable<TIAColorEnum, TIAColor> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TIA_COLOR_BK);

    static const char *_key(TIAColor value)
    {
        switch (value) {

            case TIA_COLOR_P0:  return "P0";
            case TIA_COLOR_P1:  return "P1";
            case TIA_COLOR_PF:  return "PF";
            case TIA_COLOR_BK:  return "BK";
        }
        return "???";
    }

    static const char *help(TIAColor value)
    {
        return "";
    }
};


//
// Structures
//

/// Properties of a chip revision
typedef struct
{
    TIAPalette palette;                     ///< Color palette
    isize cpuFrequency;                     ///< CPU clock frequency in Hz
    isize fps;                              ///< Nominal number of frames per second
    isize height;                           ///< Nominal number of lines per frame
    isize firstVisibleLine;                 ///< First line after the vertical blank area
    isize visibleHeight;                    ///< Number of visible lines
}
TIATraits;

/// Configuration of the TIA
typedef struct
{
    TIARevision revision;                   ///< Chip revision
    bool autoDetect;                        ///< Choose the revision based on the picture height
    u16 collMask;                           ///< Enabled collision checks
    u64 lockMask;                           ///< Write-protected registers (one bit per register)
    u64 watchMask;                          ///< Registers that pause the emulator when written
}
TIAConfig;

/// State of the TIA
typedef struct
{
    isize posx;                             ///< Horizontal beam position
    isize posy;                             ///< Vertical beam position
    u8 regs[64];                            ///< Register contents
    u8 poly4[2];                            ///< 4-bit shift registers of the sound channels
    u8 poly5[2];                            ///< 5-bit shift registers of the sound channels
}
TIAInfo;

/// Statistics of the TIA
typedef struct
{
    double wsyncHalt;                       ///< Share of the CPU cycles of the last frame in which WSYNC held RDY low
}
TIAMetrics;

}
