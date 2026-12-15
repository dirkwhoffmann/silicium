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

#include "utl/abilities/Loggable.h"
#include <source_location>

#ifdef NDEBUG
#define CONSTEXPR constexpr
#else
#define CONSTEXPR
#endif

/* How the debug system works:
 *
 * In release builds (NDEBUG), CONSTEXPR expands to 'constexpr'. Every debug
 * flag below then becomes a compile-time constant, and 'if CONSTEXPR' below
 * becomes 'if constexpr', so the compiler removes each guarded log call (or
 * debug action) entirely when its flag is off.
 *
 * In debug builds, CONSTEXPR expands to nothing. The same flags become
 * ordinary (inline) variables that can be switched on and off at runtime,
 * either by editing the tables below or via RetroShell ('log' and 'debug').
 *
 * Debug flags come in two kinds, declared in the two tables below:
 *
 * - Logging flags gate a logmsg() call and nothing else. Disabling one
 *   removes the call (release builds) or simply keeps it silent (debug
 *   builds); the emulator behaves identically either way. They are typed
 *   'long', because their value doubles as the severity the message is
 *   issued with. LOG_OFF disables the call, any other severity enables it
 *   at that level.
 *
 * - Debug flags enable extra behavior with a real side effect (an
 *   integrity check, a redundant computation compared against the fast
 *   path, forcing a specific code path, simulating an error condition,
 *   ...). Some of these also log a message as part of that action, but
 *   disabling the flag changes what the emulator *does*, not just what
 *   it prints. They are all typed 'bool'.
 *
 * Both tables are X-macro lists: each entry names a flag exactly once, and
 * is expanded both into the variable declaration and (in debug builds) into
 * a descriptor table used by RetroShell. To add a flag, add one line here.
 *
 * Note that rvlib maintains its own, independent set of flags (rvdebug.h).
 */

namespace tiara {

using utl::LOG_OFF;
using utl::LOG_FATAL;
using utl::LOG_ERROR;
using utl::LOG_WARN;
using utl::LOG_INFO;
using utl::LOG_DEBUG;
using utl::LOG_TRACE;
using utl::FlagInfo;


//
// Logging flags
//

#define TIARA_LOG_FLAGS(E)                                                       \
                                                                              \
    /* General */                                                             \
    E(LOG_XFILES,       LOG_OFF,  "Report paranormal activity")               \
    E(LOG_CNF,          LOG_OFF,  "Configuration options")                    \
    E(LOG_DEF,          LOG_OFF,  "User defaults")                            \
                                                                              \
    /* Runloop */                                                             \
    E(LOG_RUN,          LOG_OFF,  "Run loop, component states")               \
    E(LOG_TIM,          LOG_OFF,  "Thread synchronization")                   \
    E(LOG_WARP,         LOG_OFF,  "Warp mode")                                \
    E(LOG_CMD,          LOG_OFF,  "Command queue")                            \
    E(LOG_MSG,          LOG_OFF,  "Message queue")                            \
    E(LOG_SNP,          LOG_OFF,  "Serialization (snapshots)")                \
                                                                              \
    /* Run ahead */                                                           \
    E(LOG_RUA,          LOG_OFF,  "Run-ahead activity")                       \
                                                                              \
    /* CPU */                                                                 \
    E(LOG_CPU,          LOG_OFF,  "CPU")                                      \
                                                                              \
    /* Memory */                                                              \
    E(LOG_MEM,          LOG_OFF,  "Memory")                                   \
                                                                              \
    /* TIA */                                                                 \
    E(LOG_TIA,          LOG_OFF,  "TIA execution")                            \
    E(LOG_TIA_REG,      LOG_OFF,  "TIA registers")                            \
                                                                              \
    /* PIA */                                                                 \
    E(LOG_PIA_REG,      LOG_OFF,  "PIA registers")                            \
                                                                              \
    /* Media */                                                               \
    E(LOG_CRT,          LOG_OFF,  "Cartridges")                               \
    E(LOG_FILE,         LOG_OFF,  "Media files")                              \
                                                                              \
    /* Peripherals */                                                         \
    E(LOG_AUD,          LOG_OFF,  "Sound")                                    \
    E(LOG_JOY,          LOG_OFF,  "Joystick")                                 \
    E(LOG_PRT,          LOG_OFF,  "Ports")                                    \
                                                                              \
    /* Misc */                                                                \
    E(LOG_RSH,          LOG_OFF,  "RetroShell")                               \
    E(LOG_SCK,          LOG_OFF,  "Sockets")                                  \
    E(LOG_SRV,          LOG_OFF,  "Servers")


//
// Debug flags
//

#define TIARA_DEBUG_FLAGS(E)                                                     \
                                                                              \
    /* Run ahead */                                                           \
    E(RUA_CHECKSUM,     false, "Run-ahead instance integrity")                \
    E(RUA_ON_STEROIDS,  false, "Update RUA instance every frame")             \
                                                                              \
    /* Snapshots */                                                           \
    E(SNP_VERIFY,       false, "Verify snapshot integrity")                   \
                                                                              \
    /* Forced error conditions */                                             \
    E(LAUNCH_ERROR,     false, "Force a launch error")                        \
    E(SNAP_TOO_OLD,     false, "Force a 'snapshot too old' error")            \
    E(SNAP_TOO_NEW,     false, "Force a 'snapshot too new' error")            \
    E(SNAP_IS_BETA,     false, "Force a 'beta snapshot' error")               \
    E(SNAP_CORRUPTED,   false, "Force a snapshot corruption error")           \
    E(CRT_UNKNOWN,      false, "Force an 'unknown cartridge' error")          \
    E(CRT_UNSUPPORTED,  false, "Force an 'unsupported cartridge' error")      \
    E(ZLIB_ERROR,       false, "Force a zlib decompression error")


//
// Flag declarations
//

#define DECLARE_LOG_FLAG(name, dflt, help) \
    inline CONSTEXPR long name = dflt;
TIARA_LOG_FLAGS(DECLARE_LOG_FLAG)
#undef DECLARE_LOG_FLAG

#define DECLARE_DEBUG_FLAG(name, dflt, help) \
    inline CONSTEXPR bool name = dflt;
TIARA_DEBUG_FLAGS(DECLARE_DEBUG_FLAG)
#undef DECLARE_DEBUG_FLAG


//
// Flag descriptors (debug builds)
//

#ifndef NDEBUG

extern const std::vector<FlagInfo> logFlags;
extern const std::vector<FlagInfo> debugFlags;

#endif

}
