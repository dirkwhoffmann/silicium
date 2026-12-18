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

#include "Peripherals/Joystick/JoystickTypes.h"
#include "Peripherals/Keypad/KeypadTypes.h"
#include "Components/CPU/CPUTypes.h"
#include "Infrastructure/OptionTypes.h"

namespace tiara {

//
// Enumerations
//

/// Emulator command
enum class Cmd : long
{
    NONE,                   ///< None

    // Emulator
    CONFIG,                 ///< Configure the emulator
    CONFIG_ALL,             ///< Configure the emulator
    CONFIG_MONITOR,         ///< Configure the monitor to match a monitor type
    CONFIG_PROFILE,         ///< Configure the emulator for a usage profile
    HARD_RESET,             ///< Perform a hard reset
    SOFT_RESET,             ///< Perform a soft reset
    POWER_ON,               ///< Switch power on
    POWER_OFF,              ///< Switch power off
    RUN,                    ///< Start emulation
    PAUSE,                  ///< Pause emulation
    WARP_ON,                ///< Switch on warp mode
    WARP_OFF,               ///< Switch off warp mode
    TRACK_ON,               ///< Switch on track mode
    TRACK_OFF,              ///< Switch off track mode
    STEP_INTO,             ///< Run the emulator for a single step
    STEP_OVER,             ///< Run the emulator for a single step
    STEP_CYCLE,            ///< Run the emulator for a single step
    FINISH_LINE,           ///< Run the emulator for a single step
    FINISH_FRAME,          ///< Run the emulator for a single step
    HALT,                   ///< Terminate the emulator thread

    // Atari
    INSPECTION_TARGET,      ///< Sets the auto-inspection mask
    
    // CPU
    CPU_BRK,                ///< Let the CPU execute a BRK instruction

    // Breakpoints, watchpoints, and beam traps
    GUARD_SET_AT,           ///< Set a guard
    GUARD_REMOVE_NR,        ///< Remove the n-th guard
    GUARD_MOVE_NR,          ///< Change the address of a guard
    GUARD_REMOVE_AT,        ///< Remove the guard at an address
    GUARD_REMOVE_ALL,       ///< Remove all guards
    GUARD_ENABLE_NR,        ///< Enable the n-th guard
    GUARD_ENABLE_AT,        ///< Enable the guard at an address
    GUARD_ENABLE_ALL,       ///< Enable all guards
    GUARD_DISABLE_NR,       ///< Disable the n-th guard
    GUARD_DISABLE_AT,       ///< Disable the guard at an address
    GUARD_DISABLE_ALL,      ///< Disable all guards
    GUARD_TOGGLE_NR,        ///< Toggle the n-th guard

    // Joystick
    JOY_EVENT,              ///< Signal a joystick button event
    JOY_STATE,              ///< Set the complete joystick state (directions and fire button)

    // Paddles
    PADDLE_POS,             ///< Turn a paddle to a certain position
    PADDLE_MOVE,            ///< Turn a paddle by a certain amount
    PADDLE_BUTTON,          ///< Press or release the fire button of a paddle

    // Keypad
    KEYPAD_KEY,             ///< Press or release a key

    // Cartridge
    CRT_ATTACH,             ///< Attach a cartridge (path attached, value = reset)
    CRT_DETACH,             ///< Remove the cartridge

    // Console
    PANEL_SWITCH,           ///< Operate a console switch (value = PanelSwitch, value2 = position)

    // RetroShell
    RSH_EXECUTE,            ///< Execute a script command
    RSH_PRESS_KEY,          ///< Type a special key into RetroShell (value = key, value2 = shift)
    RSH_PRESS_CHAR,         ///< Type a character into RetroShell (value = character)
    RSH_PRESS_TEXT,         ///< Type a string into RetroShell (text attached)

    // Calls
    CALL,                   ///< Run a function on the emulator thread (value2 = pointer to a std::function<void()> that stays alive until the command has been carried out)

    // Host machine
    FOCUS                   ///< The emulator windows got or lost focus
};

struct CmdEnum : utl::Reflectable<CmdEnum, Cmd> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Cmd::FOCUS);

    static const char *_key(Cmd value)
    {
        switch (value) {

            case Cmd::NONE:                  return "NONE";

            case Cmd::CONFIG:                return "CONFIG";
            case Cmd::CONFIG_ALL:            return "CONFIG_ALL";
            case Cmd::CONFIG_MONITOR:        return "CONFIG_MONITOR";
            case Cmd::CONFIG_PROFILE:        return "CONFIG_PROFILE";
            case Cmd::HARD_RESET:            return "HARD_RESET";
            case Cmd::SOFT_RESET:            return "SOFT_RESET";
            case Cmd::POWER_ON:              return "POWER_ON";
            case Cmd::POWER_OFF:             return "POWER_OFF";
            case Cmd::RUN:                   return "RUN";
            case Cmd::PAUSE:                 return "PAUSE";
            case Cmd::WARP_ON:               return "WARP_ON";
            case Cmd::WARP_OFF:              return "WARP_OFF";
            case Cmd::TRACK_ON:              return "TRACK_ON";
            case Cmd::TRACK_OFF:             return "TRACK_OFF";
            case Cmd::STEP_INTO:             return "STEP_INTO";
            case Cmd::STEP_OVER:             return "STEP_OVER";
            case Cmd::STEP_CYCLE:            return "STEP_CYCLE";
            case Cmd::FINISH_LINE:           return "FINISH_LINE";
            case Cmd::FINISH_FRAME:          return "FINISH_FRAME";
            case Cmd::HALT:                  return "HALT";

            case Cmd::INSPECTION_TARGET:     return "INSPECTION_TARGET";

            case Cmd::CPU_BRK:               return "CPU_BRK";

            case Cmd::GUARD_SET_AT:          return "GUARD_SET_AT";
            case Cmd::GUARD_MOVE_NR:         return "GUARD_MOVE_NR";
            case Cmd::GUARD_REMOVE_NR:       return "GUARD_REMOVE_NR";
            case Cmd::GUARD_REMOVE_AT:       return "GUARD_REMOVE_AT";
            case Cmd::GUARD_REMOVE_ALL:      return "GUARD_REMOVE_ALL";
            case Cmd::GUARD_ENABLE_NR:       return "GUARD_ENABLE_NR";
            case Cmd::GUARD_ENABLE_AT:       return "GUARD_ENABLE_AT";
            case Cmd::GUARD_ENABLE_ALL:      return "GUARD_ENABLE_ALL";
            case Cmd::GUARD_DISABLE_NR:      return "GUARD_DISABLE_NR";
            case Cmd::GUARD_DISABLE_AT:      return "GUARD_DISABLE_AT";
            case Cmd::GUARD_DISABLE_ALL:     return "GUARD_DISABLE_ALL";
            case Cmd::GUARD_TOGGLE_NR:       return "GUARD_TOGGLE_NR";

            case Cmd::JOY_EVENT:             return "JOY_EVENT";
            case Cmd::JOY_STATE:             return "JOY_STATE";

            case Cmd::PADDLE_POS:            return "PADDLE_POS";
            case Cmd::PADDLE_MOVE:           return "PADDLE_MOVE";
            case Cmd::PADDLE_BUTTON:         return "PADDLE_BUTTON";
            case Cmd::KEYPAD_KEY:            return "KEYPAD_KEY";

            case Cmd::CRT_ATTACH:            return "CRT_ATTACH";
            case Cmd::CRT_DETACH:            return "CRT_DETACH";

            case Cmd::PANEL_SWITCH:          return "PANEL_SWITCH";

            case Cmd::RSH_EXECUTE:           return "RSH_EXECUTE";
            case Cmd::RSH_PRESS_KEY:         return "RSH_PRESS_KEY";
            case Cmd::RSH_PRESS_CHAR:        return "RSH_PRESS_CHAR";
            case Cmd::RSH_PRESS_TEXT:        return "RSH_PRESS_TEXT";

            case Cmd::CALL:                  return "CALL";
            case Cmd::FOCUS:                 return "FOCUS";

        }
        return "???";
    }
    
    static const char *help(Cmd value)
    {
        return "";
    }
};

//
// Structures
//

/// Payload of configuration commands
typedef struct
{
    Opt option;                          ///< The option to change
    i64 value;                           ///< The new value
    isize id;                            ///< The component the option belongs to
}
ConfigCmd;

/// Payload of joystick commands
typedef struct
{
    isize port;                          ///< Control port number
    GamePadAction action;                ///< The joystick action
}
GamePadCmd;

/// Payload of joystick state commands
typedef struct
{
    isize port;                          ///< Control port number
    u32 state;                           ///< Bits 0-4: current state, bits 8-12: previous state (up, down, left, right, fire)
}
JoyStateCmd;

/// Payload of paddle commands
typedef struct
{
    isize port;                          ///< Control port number
    isize nr;                            ///< Number of the paddle (0 or 1)
    double value;                        ///< Position (-1.0 = left, 1.0 = right), amount, or button state (0 or 1)
}
PaddleCmd;

/// Payload of keypad commands
typedef struct
{
    isize port;                          ///< Control port number
    KeypadKey key;                       ///< The key to press or release
    bool down;                           ///< Indicates if the key is pressed
}
KeypadCmd;

// The guard list to modify is identified by a GuardType
/// Payload of breakpoint, watchpoint, and beam trap commands
typedef struct
{
    GuardType list;                      ///< The guard list to modify
    isize nr;                            ///< Number of a guard in the list
    u32 addr;                            ///< Target of a guard (see GuardInfo)
    isize ignores;                       ///< Ignore count
}
GuardCmd;

/// A command that is fed into the command queue
struct Command
{
    /// Type of the command
    Cmd type;

    /// Sender of the command (optional)
    void *sender;
    
    /// Command payload
    union {

        struct { i64 value; i64 value2; };///< Generic payload
        ConfigCmd config;                ///< Payload of configuration commands
        GamePadCmd action;               ///< Payload of joystick commands
        GuardCmd guard;                  ///< Payload of breakpoint and watchpoint commands
        JoyStateCmd joyState;            ///< Payload of joystick state commands
        PaddleCmd paddle;                ///< Payload of paddle commands
        KeypadCmd keypad;                ///< Payload of keypad commands
    };

    /* Attached string (may be null). Set by the command queue when a string
     * is attached to the command. The string is owned by the queue and stays
     * valid until the queue has recycled the slot it lives in.
     */
    const char *str = nullptr;           ///< Attached string (may be null)

    /// Creates an empty command
    Command() { }
    /// Creates a command with two integer values
    Command(Cmd type, i64 v1 = 0, i64 v2 = 0) : type(type), value(v1), value2(v2) { }
    /// Creates a command with a sender
    Command(Cmd type, void *s, i64 v1 = 0, i64 v2 = 0) : type(type), sender(s), value(v1), value2(v2) { }
    /// Creates a command with a configuration payload
    Command(Cmd type, const ConfigCmd &cmd) : type(type), config(cmd) { }
    /// Creates a command with a joystick payload
    Command(Cmd type, const GamePadCmd &cmd) : type(type), action(cmd) { }
    /// Creates a command with a guard payload
    Command(Cmd type, const GuardCmd &cmd) : type(type), guard(cmd) { }
    /// Creates a command with a joystick state payload
    Command(Cmd type, const JoyStateCmd &cmd) : type(type), joyState(cmd) { }
    /// Creates a command with a paddle payload
    Command(Cmd type, const PaddleCmd &cmd) : type(type), paddle(cmd) { }
    /// Creates a command with a keypad payload
    Command(Cmd type, const KeypadCmd &cmd) : type(type), keypad(cmd) { }
};

}
