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

#include "BasicTypes.h"
#include <exception>

namespace tiara {

//
// Enumerations
//

/// Emulator message
enum class Msg : long
{
    NONE,               ///< Unclassified

    // Execution state
    CONFIG,             ///< A configuration request has been carried out (the exception is attached if it failed)
    POWER,              ///< The emulator has been powered on or off
    RUN,                ///< The emulator has entered ExecState::RUNNING
    PAUSE,              ///< The emulator has entered ExecState::PAUSED
    STEP,               ///< The emulator has stepped a single instruction
    EOL_REACHED,        ///< The emulator has been paused at the end of the current line
    EOF_REACHED,        ///< The emulator has been paused at the end of the current frame
    RESET,              ///< The emulator has been reset
    SHUTDOWN,           ///< The emulator has been shut down
    ABORT,              ///< The emulator requests the GUI to quit the app
    WARP,               ///< The emulator has entered or exited warp mode
    TRACK,              ///< The emulator has entered or exited track mode

    // Retro shell
    RSH_CLOSE,          ///< RetroShell has been closed
    RSH_UPDATE,         ///< RetroShell has generated new output
    RSH_SWITCH,         ///< RetroShell has switched to another console
    RSH_WAIT,           ///< A wait command has suspended a job (value = shell, value2 = job)
    RSH_ERROR,          ///< A job has been aborted due to an error (value = shell, value2 = job)
    RSH_DONE,           ///< A job has been completed (value = shell, value2 = job)

    // CPU
    GUARD_UPDATED,      ///< A guard list has been modified (value = GuardType)
    BREAKPOINT_REACHED, ///< A breakpoint has been reached
    WATCHPOINT_REACHED, ///< A watchpoint has been reached
    BEAMTRAP_REACHED,   ///< A beam trap has been reached
    CPU_JUMPED,         ///< The program counter has been modified manually
    CPU_JAMMED,         ///< The CPU has halted due to an illegal instruction

    // TIA
    VIDEO_FORMAT,       ///< The video format has changed (value = TIARevision)

    // Audio port
    MUTE,               ///< The sound has been switched off (value = 1) or on (value = 0)

    // Control ports
    PORT_DEVICE,        ///< A device has been connected (value = port, value2 = ControlPortDevice)

    // Monitor
    MON_SETTING,        ///< The monitor configuration has changed
    SHADER_SETTING,     ///< The shader settings have changed (see ShaderSettingsAPI)

    // Cartridge port
    CRT_ATTACHED,       ///< A cartridge has been attached (value = 1) or removed (value = 0) (carries the exception if it failed)

    // Snapshots
    SNAPSHOT_RESTORED,  ///< A snapshot has been restored (carries the exception if it failed)
    SNAPSHOT_SAVED,     ///< A snapshot has been saved into the machine's RVM (carries the exception if it failed)

    // Virtual machine file
    WORKSPACE_LOADED,   ///< A workspace has been loaded
    HIBERNATED,         ///< The machine has been saved (carries the exception if it failed)
    RVM_CHANGED,        ///< The machine is stored in another RVM now (see Tiara::getRVMInfo)
    RVM_UPDATED,        ///< The machine's RVM has been written, or its manifest re-read (see Tiara::getRVMInfo)

    // Remote server
    SRV_STATE,          ///< The server has changed its state (value = SrvState)
    SRV_RECEIVE,        ///< A packet has been received (attached as a string)
    SRV_SEND,           ///< A packet has been sent (attached as a string)

    // Command queue
    QUEUE_FULL          ///< The command queue is full and commands are dropped
};

struct MsgEnum : utl::Reflectable<MsgEnum, Msg> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Msg::QUEUE_FULL);

    static const char *_key(Msg value)
    {
        switch (value) {

            case Msg::NONE:                  return "NONE";

            case Msg::CONFIG:                return "CONFIG";
            case Msg::POWER:                 return "POWER";
            case Msg::RUN:                   return "RUN";
            case Msg::PAUSE:                 return "PAUSE";
            case Msg::STEP:                  return "STEP";
            case Msg::EOL_REACHED:              return "EOL_REACHED";
            case Msg::EOF_REACHED:              return "EOF_REACHED";
            case Msg::RESET:                 return "RESET";
            case Msg::SHUTDOWN:              return "SHUTDOWN";
            case Msg::ABORT:                 return "ABORT";
            case Msg::WARP:                  return "WARP";
            case Msg::TRACK:                 return "TRACK";
                
            case Msg::RSH_CLOSE:             return "RSH_CLOSE";
            case Msg::RSH_UPDATE:            return "RSH_UPDATE";
            case Msg::RSH_SWITCH:            return "RSH_SWITCH";
            case Msg::RSH_WAIT:              return "RSH_WAIT";
            case Msg::RSH_ERROR:             return "RSH_ERROR";
            case Msg::RSH_DONE:              return "RSH_DONE";
                
            case Msg::GUARD_UPDATED:         return "GUARD_UPDATED";
            case Msg::BREAKPOINT_REACHED:    return "BREAKPOINT_REACHED";
            case Msg::WATCHPOINT_REACHED:    return "WATCHPOINT_REACHED";
            case Msg::BEAMTRAP_REACHED:      return "BEAMTRAP_REACHED";
            case Msg::CPU_JUMPED:            return "CPU_JUMPED";
            case Msg::CPU_JAMMED:            return "CPU_JAMMED";

            case Msg::VIDEO_FORMAT:          return "VIDEO_FORMAT";

            case Msg::MUTE:                  return "MUTE";
            case Msg::PORT_DEVICE:           return "PORT_DEVICE";
            case Msg::MON_SETTING:           return "MON_SETTING";
            case Msg::SHADER_SETTING:        return "SHADER_SETTING";

            case Msg::CRT_ATTACHED:          return "CRT_ATTACHED";

            case Msg::SNAPSHOT_RESTORED:     return "SNAPSHOT_RESTORED";
            case Msg::SNAPSHOT_SAVED:        return "SNAPSHOT_SAVED";

            case Msg::WORKSPACE_LOADED:      return "WORKSPACE_LOADED";
            case Msg::HIBERNATED:            return "HIBERNATED";
            case Msg::RVM_CHANGED:           return "RVM_CHANGED";
            case Msg::RVM_UPDATED:           return "RVM_UPDATED";

            case Msg::SRV_STATE:             return "SRV_STATE";
            case Msg::SRV_RECEIVE:           return "SRV_RECEIVE";
            case Msg::SRV_SEND:              return "SRV_SEND";

            case Msg::QUEUE_FULL:            return "QUEUE_FULL";

        }
        return "???";
    }
    
    static const char *help(Msg value)
    {
        return "";
    }
};

//
// Structures
//

/// Payload of CPU messages (the program counter)
typedef struct { u16 pc; } CpuMsg;
/* Reports a configuration request. The option is -1 if the request has changed
 * several options (e.g., a configuration scheme, in which case 'value' is the
 * scheme) or if it is not known which ones. The component id is -1 if the
 * request was not targeted at a single component.
 */
/// Payload of configuration messages
typedef struct { i32 option; i32 id; i64 value; } ConfigMsg;
/// Payload of script messages
typedef struct { isize line; i16 delay; } ScriptMsg;

/// A message sent from the emulator to the GUI
typedef struct
{
    /// Type of the message
    Msg type;

    /// Message payload
    union {

        struct { i64 value; i64 value2; };///< Generic payload
        CpuMsg cpu;                      ///< CPU payload
        ConfigMsg config;                ///< Configuration payload
        ScriptMsg script;                ///< Script payload
    };

    const char *str;                     ///< Optional text (may be null)
}
Message;

/// Stores a structured payload in a message (see MsgQueue::put)
inline void setPayload(Message &msg, const CpuMsg &payload) { msg.cpu = payload; }
inline void setPayload(Message &msg, const ConfigMsg &payload) { msg.config = payload; }
inline void setPayload(Message &msg, const ScriptMsg &payload) { msg.script = payload; }

//
// Signatures
//

/* The callback receives the message and, for a message that reports a
 * failure, the exception that caused it (null otherwise). Both are only valid
 * for the duration of the call as far as pointers inside the message go; the
 * exception is a shared handle and can be kept.
 */
/// Signature of the function that receives messages
typedef void Callback(const void *, Message, std::exception_ptr);

}
