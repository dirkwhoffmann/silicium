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

#include "Infrastructure/BasicTypes.h"
#include "utl/abilities/Compressible.h"

namespace tiara {

//
// Type aliases
//

/// Emulator time in CPU clock cycles
typedef i64 Cycle;


//
// Enumerations
//

/// Predefined monitor.
enum class MonitorPreset : long
{
    TFT,        ///< Modern flat panel display
    CRT         ///< Cathode ray tube monitor
};

struct MonitorPresetEnum : utl::Reflectable<MonitorPresetEnum, MonitorPreset>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(MonitorPreset::CRT);

    static const char *_key(MonitorPreset value)
    {
        switch (value) {

            case MonitorPreset::TFT:  return "TFT";
            case MonitorPreset::CRT:  return "CRT";
        }
        return "???";
    }
    static const char *help(MonitorPreset value)
    {
        switch (value) {

            case MonitorPreset::TFT:  return "Flat panel display";
            case MonitorPreset::CRT:  return "Cathode ray tube monitor";
        }
        return "???";
    }
};

/// Predefined usage profile.
enum class ProfilePreset : long
{
    DEFAULT,        ///< Standard settings
    GAMING          ///< Optimized for games
};

struct ProfilePresetEnum : utl::Reflectable<ProfilePresetEnum, ProfilePreset>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(ProfilePreset::GAMING);

    static const char *_key(ProfilePreset value)
    {
        switch (value) {

            case ProfilePreset::DEFAULT:      return "DEFAULT";
            case ProfilePreset::GAMING:       return "GAMING";
        }
        return "???";
    }
    static const char *help(ProfilePreset value)
    {
        switch (value) {

            case ProfilePreset::DEFAULT:      return "Standard settings";
            case ProfilePreset::GAMING:       return "Optimized for games";
        }
        return "???";
    }
};

/// Warp mode selection
enum class Warp : long
{
    NEVER,
    ALWAYS
};

struct WarpEnum : utl::Reflectable<WarpEnum, Warp>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Warp::ALWAYS);

    static const char *_key(Warp value)
    {
        switch (value) {

            case Warp::NEVER:    return "NEVER";
            case Warp::ALWAYS:   return "ALWAYS";
        }
        return "???";
    }
    
    static const char *help(Warp value)
    {
        return "";
    }
};

/// Switches on the front panel of the console
enum class PanelSwitch : long
{
    RESET,          ///< Reset button (1 = pressed)
    SELECT,         ///< Select button (1 = pressed)
    COLOR,          ///< TV type (1 = black and white)
    DIFF_A,         ///< Difficulty of the left player (1 = B, the easy one)
    DIFF_B          ///< Difficulty of the right player (1 = B, the easy one)
};

struct PanelSwitchEnum : utl::Reflectable<PanelSwitchEnum, PanelSwitch>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(PanelSwitch::DIFF_B);

    static const char *_key(PanelSwitch value)
    {
        switch (value) {

            case PanelSwitch::RESET:    return "RESET";
            case PanelSwitch::SELECT:   return "SELECT";
            case PanelSwitch::COLOR:    return "COLOR";
            case PanelSwitch::DIFF_A:   return "DIFF_A";
            case PanelSwitch::DIFF_B:   return "DIFF_B";
        }
        return "???";
    }
    static const char *help(PanelSwitch value)
    {
        switch (value) {

            case PanelSwitch::RESET:    return "Reset button";
            case PanelSwitch::SELECT:   return "Select button";
            case PanelSwitch::COLOR:    return "TV type";
            case PanelSwitch::DIFF_A:   return "Left difficulty";
            case PanelSwitch::DIFF_B:   return "Right difficulty";
        }
        return "???";
    }
};


//
// Structures
//

/// Configuration of the Atari
typedef struct
{
    Warp warpMode;                          ///< Warp activation
    isize speedBoost;                       ///< Speed adjustment in percent
    bool vsync;                             ///< Run in sync with the host display
    isize runAhead;                         ///< Number of frames to run ahead (or behind, if negative)
}
AtariConfig;

/// State of the Atari
typedef struct
{
    i64 cpuProgress;                        ///< Number of elapsed CPU cycles
    i64 frame;                              ///< Current frame
    isize vpos;                             ///< Current scanline
    isize hpos;                             ///< Current color clock cycle
}
AtariInfo;


//
// Private types
//

typedef u32 RunLoopFlags;

namespace RL {

/// Stop the run loop
constexpr u32 STOP          = (1 << 0);
/// A breakpoint was reached
constexpr u32 BREAKPOINT    = (1 << 3);
/// A watchpoint was reached
constexpr u32 WATCHPOINT    = (1 << 4);
/// The CPU jammed
constexpr u32 CPU_JAM       = (1 << 5);
/// Execute a single instruction
constexpr u32 SINGLE_STEP   = (1 << 6);
/// Execute a single cycle
constexpr u32 SINGLE_CYCLE  = (1 << 7);
/// Run until the end of the raster line
constexpr u32 FINISH_LINE   = (1 << 8);
/// Run until the end of the frame
constexpr u32 FINISH_FRAME  = (1 << 9);
}

}
