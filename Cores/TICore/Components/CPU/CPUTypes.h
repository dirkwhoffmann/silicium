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
#include "PeddleTypes.h"
#include "PeddleDebuggerTypes.h"

namespace tiara {

//
// Enumerations
//

using tiara::peddle::CPUModel;

struct CPUModelEnum : utl::Reflectable<CPUModelEnum, CPUModel> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(CPUModel::MOS_8502);

    static const char *_key(CPUModel value)
    {
        switch (value) {

            case CPUModel::MOS_6502: return "MOS_6502";
            case CPUModel::MOS_6507: return "MOS_6507";
            case CPUModel::MOS_6510: return "MOS_6510";
            case CPUModel::MOS_8502: return "MOS_8502";
        }
        return "???";
    }

    static const char *help(tiara::peddle::CPUModel value)
    {
        return "";
    }
};

enum class DasmNumbers : long
{
    HEX,
    HEX0,
    DEC,
    DEC0,
};

struct DasmNumbersEnum : utl::Reflectable<DasmNumbersEnum, DasmNumbers>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(DasmNumbers::DEC0);

    static const char *_key(DasmNumbers value)
    {
        switch (value) {

            case DasmNumbers::HEX:     return "DASM_HEX";
            case DasmNumbers::HEX0:    return "DASM_HEX0";
            case DasmNumbers::DEC:     return "DASM_DEC";
            case DasmNumbers::DEC0:    return "DASM_DEC0";
        }
        return "???";
    }

    static const char *help(DasmNumbers value)
    {
        return "";
    }
};


//
// Structures
//

enum class GuardType : long
{
    BREAKPOINT,
    WATCHPOINT,
    BEAMTRAP
};

struct GuardTypeEnum : utl::Reflectable<GuardTypeEnum, GuardType>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(GuardType::BEAMTRAP);

    static const char *_key(GuardType value)
    {
        switch (value) {

            case GuardType::BREAKPOINT:  return "BREAKPOINT";
            case GuardType::WATCHPOINT:  return "WATCHPOINT";
            case GuardType::BEAMTRAP:    return "BEAMTRAP";
        }
        return "???";
    }
    static const char *help(GuardType value)
    {
        switch (value) {

            case GuardType::BREAKPOINT:  return "Breakpoint";
            case GuardType::WATCHPOINT:  return "Watchpoint";
            case GuardType::BEAMTRAP:    return "Beam trap";
        }
        return "???";
    }
};

/// Configuration of the CPU
typedef struct
{
    DasmNumbers dasmNumbers;                ///< Disassembler number format
}
CPUConfig;

/// State of the CPU
typedef struct
{
    i64 cycle;                              ///< Cycle counter

    u16 pc0;                                ///< Address of the current instruction
    u16 pc;                                 ///< Program counter
    u8 sp;                                  ///< Stack pointer
    u8 a;                                   ///< Accumulator
    u8 x;                                   ///< X register
    u8 y;                                   ///< Y register
    u8 sr;                                  ///< Status register

    u8 irq;                                 ///< State of the IRQ lines
    u8 nmi;                                 ///< State of the NMI lines
    bool rdy;                               ///< State of the RDY line
    bool jammed;                            ///< The CPU is jammed

    long next;                              ///< Next micro instruction to be executed
}
CPUInfo;

/// Description of a breakpoint, watchpoint, or beam trap
typedef struct
{
    u32 addr;                               ///< Observed address (beam traps: scanline << 16 | color clock cycle)
    bool enabled;                           ///< The guard is enabled
    isize ignore;                           ///< Number of hits that are ignored before the guard triggers
}
GuardInfo;

/// Disassembled instruction
struct DasmLine
{
    u16 addr = 0;                           ///< Address of the instruction
    string addrText;                        ///< Address as text
    string bytes;                           ///< Instruction bytes
    string flags;                           ///< Status flags (recorded instructions only)
    string instr;                           ///< Mnemonic and operand
};

}
