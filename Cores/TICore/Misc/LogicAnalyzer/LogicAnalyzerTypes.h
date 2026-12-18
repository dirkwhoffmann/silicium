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
/// @file

#pragma once

#include "Components/TIA/XRay/XRayTypes.h"

namespace tiara {

//
// Enumerations
//

/// Signals the logic analyzer can be connected to
enum class Probe : long
{
    NONE,       ///< Unconnected
    MEMORY,     ///< A memory cell or a register

    // TIA
    PHI1,       ///< Phase 1 of the horizontal counter
    PHI2,       ///< Phase 2 of the horizontal counter
    RDY,        ///< The CPU is running
    SEC,        ///< Start signal of a HMOVE
    SECL,       ///< Latched start signal of a HMOVE
    HMC,        ///< Horizontal motion counter
    HBLANK,     ///< Horizontal blank
    VBLANK,     ///< Vertical blank
    VSYNC,      ///< Vertical sync

    // Outputs of the graphics objects (same order as TIAObject)
    PF,         ///< Playfield
    BL,         ///< Ball
    M0,         ///< First missile
    M1,         ///< Second missile
    P0,         ///< First player
    P1          ///< Second player
};

struct ProbeEnum : utl::Reflectable<ProbeEnum, Probe> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Probe::P1);

    static const char *_key(Probe value)
    {
        switch (value) {

            case Probe::NONE:       return "NONE";
            case Probe::MEMORY:     return "MEMORY";
            case Probe::PHI1:       return "PHI1";
            case Probe::PHI2:       return "PHI2";
            case Probe::RDY:        return "RDY";
            case Probe::SEC:        return "SEC";
            case Probe::SECL:       return "SECL";
            case Probe::HMC:        return "HMC";
            case Probe::HBLANK:     return "HBLANK";
            case Probe::VBLANK:     return "VBLANK";
            case Probe::VSYNC:      return "VSYNC";
            case Probe::PF:         return "PF";
            case Probe::BL:         return "BL";
            case Probe::M0:         return "M0";
            case Probe::M1:         return "M1";
            case Probe::P0:         return "P0";
            case Probe::P1:         return "P1";
        }
        return "???";
    }

    static const char *help(Probe value)
    {
        switch (value) {

            case Probe::NONE:       return "Unconnected";
            case Probe::MEMORY:     return "Memory cell or register";
            case Probe::PHI1:       return "Phase 1 of the horizontal counter";
            case Probe::PHI2:       return "Phase 2 of the horizontal counter";
            case Probe::RDY:        return "Ready line of the CPU";
            case Probe::SEC:        return "Start signal of a HMOVE";
            case Probe::SECL:       return "Latched start signal of a HMOVE";
            case Probe::HMC:        return "Horizontal motion counter";
            case Probe::HBLANK:     return "Horizontal blank";
            case Probe::VBLANK:     return "Vertical blank";
            case Probe::VSYNC:      return "Vertical sync";
            case Probe::PF:         return "Playfield output";
            case Probe::BL:         return "Ball output";
            case Probe::M0:         return "Missile 0 output";
            case Probe::M1:         return "Missile 1 output";
            case Probe::P0:         return "Player 0 output";
            case Probe::P1:         return "Player 1 output";
        }
        return "???";
    }

    // Number of bits the signal consists of
    static constexpr isize bits(Probe value)
    {
        switch (value) {

            case Probe::NONE:       return 0;
            case Probe::MEMORY:     return 8;
            case Probe::HMC:        return 4;

            default:
                return 1;
        }
    }
};

constexpr isize LA_CHANNEL_COUNT = 4;


//
// Structures
//

/// State of the machine in a color clock cycle
struct LogicAnalyzerSample
{
    i64 frame = 0;                          ///< Frame
    isize vpos = 0;                         ///< Line
    isize hpos = 0;                         ///< Color clock cycle
    i64 cycle = 0;                          ///< CPU cycle (equals three color clock cycles)
    bool read = true;                       ///< Direction of the latest bus access
    RecordedSignals state;                  ///< Buses and TIA signals
    i16 values[LA_CHANNEL_COUNT] = { };     ///< Values of the probes (-1 = unknown)
};

/// Configuration of the logic analyzer
typedef struct
{
    bool connect;                           ///< Enable switch
    Probe channel[LA_CHANNEL_COUNT];        ///< Probes
    u16 addr[LA_CHANNEL_COUNT];             ///< Probed addresses (Probe::MEMORY)
}
LogicAnalyzerConfig;

}
