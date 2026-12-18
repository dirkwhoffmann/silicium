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

#include "tiaraconfig.h"
#include "PeddleConfig.h"
#include "CPU.h"
#include "Atari.h"

namespace tiara {

CPU::CPU(Atari& ref) : SubComponent(ref)
{

}

CPU::CPU(CPUModel cpuModel, Atari& ref) : CPU(ref)
{
    setModel(cpuModel);
}

void
CPU::didHaltCPU()
{
    atari.signalJammed();
}

void
CPU::didReachBreakpoint(u16 addr)
{
    breakpointPC = addr;
    atari.signalBreakpoint();
}

void
CPU::didReachWatchpoint(u16 addr)
{
    watchpointPC = reg.pc0;
    atari.signalWatchpoint();
}

void
CPU::didReachSoftstop(u16 addr)
{
    atari.signalBreakpoint();
}

void
CPU::jump(u16 addr)
{
    Peddle::jump(addr);
    msgQueue.put(Msg::CPU_JUMPED, CpuMsg { .pc = addr } );
}

void
CPU::processGuardCommand(const Command &cmd)
{
    auto &g = cmd.guard;
    bool wp = g.list == GuardType::WATCHPOINT;

    switch (cmd.type) {

        case Cmd::GUARD_SET_AT:      wp ? setWatchpoint(g.addr, g.ignores) : setBreakpoint(g.addr, g.ignores); break;
        case Cmd::GUARD_MOVE_NR:     wp ? moveWatchpoint(g.nr, g.addr) : moveBreakpoint(g.nr, g.addr); break;
        case Cmd::GUARD_REMOVE_NR:   wp ? deleteWatchpoint(g.nr) : deleteBreakpoint(g.nr); break;
        case Cmd::GUARD_REMOVE_AT:   wp ? deleteWatchpointAt(g.addr) : deleteBreakpointAt(g.addr); break;
        case Cmd::GUARD_REMOVE_ALL:  wp ? deleteAllWatchpoints() : deleteAllBreakpoints(); break;
        case Cmd::GUARD_ENABLE_NR:   wp ? enableWatchpoint(g.nr) : enableBreakpoint(g.nr); break;
        case Cmd::GUARD_ENABLE_AT:   wp ? enableWatchpointAt(g.addr) : enableBreakpointAt(g.addr); break;
        case Cmd::GUARD_ENABLE_ALL:  wp ? enableAllWatchpoints() : enableAllBreakpoints(); break;
        case Cmd::GUARD_DISABLE_NR:  wp ? disableWatchpoint(g.nr) : disableBreakpoint(g.nr); break;
        case Cmd::GUARD_DISABLE_AT:  wp ? disableWatchpointAt(g.addr) : disableBreakpointAt(g.addr); break;
        case Cmd::GUARD_DISABLE_ALL: wp ? disableAllWatchpoints() : disableAllBreakpoints(); break;
        case Cmd::GUARD_TOGGLE_NR:   wp ? toggleWatchpoint(g.nr) : toggleBreakpoint(g.nr); break;

        default:
            fatalError;
    }
}

void
CPU::processCommand(const Command &cmd)
{
    switch (cmd.type) {

        case Cmd::CPU_BRK:

            cpu.next = BRK;
            cpu.reg.pc0 = cpu.reg.pc - 1;
            break;

        case Cmd::GUARD_SET_AT:
        case Cmd::GUARD_MOVE_NR:
        case Cmd::GUARD_REMOVE_NR:
        case Cmd::GUARD_REMOVE_AT:
        case Cmd::GUARD_REMOVE_ALL:
        case Cmd::GUARD_ENABLE_NR:
        case Cmd::GUARD_ENABLE_AT:
        case Cmd::GUARD_ENABLE_ALL:
        case Cmd::GUARD_DISABLE_NR:
        case Cmd::GUARD_DISABLE_AT:
        case Cmd::GUARD_DISABLE_ALL:
        case Cmd::GUARD_TOGGLE_NR:

            processGuardCommand(cmd);
            break;

        default:
            fatalError;
    }
}

void
CPU::setBreakpoint(u32 addr, isize ignores)
{
    if (debugger.breakpoints.isSetAt(addr)) throw CoreError(CoreError::BP_ALREADY_SET, addr);

    debugger.breakpoints.setAt(addr, ignores);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::moveBreakpoint(isize nr, u32 newAddr)
{
    if (!debugger.breakpoints.guardNr(nr)) throw CoreError(CoreError::BP_NOT_FOUND, nr);

    debugger.breakpoints.replace(nr, newAddr);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::deleteBreakpoint(isize nr)
{
    if (!debugger.breakpoints.guardNr(nr)) throw CoreError(CoreError::BP_NOT_FOUND, nr);

    debugger.breakpoints.remove(nr);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::deleteBreakpointAt(u32 addr)
{
    if (!debugger.breakpoints.guardAt(addr)) throw CoreError(CoreError::BP_NOT_FOUND, addr);

    debugger.breakpoints.removeAt(addr);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::deleteAllBreakpoints()
{
    debugger.breakpoints.removeAll();
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::toggleBreakpoint(isize nr)
{
    debugger.breakpoints.isEnabled(nr) ? disableBreakpoint(nr) : enableBreakpoint(nr);
}

void
CPU::setEnableBreakpoint(isize nr, bool value)
{
    if (!debugger.breakpoints.guardNr(nr)) throw CoreError(CoreError::BP_NOT_FOUND, nr);

    debugger.breakpoints.setEnable(nr, value);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::setEnableBreakpointAt(u32 addr, bool value)
{
    if (!debugger.breakpoints.guardAt(addr)) throw CoreError(CoreError::BP_NOT_FOUND, addr);

    debugger.breakpoints.setEnableAt(addr, value);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::setEnableAllBreakpoints(bool value)
{
    debugger.breakpoints.setEnableAll(value);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BREAKPOINT));
}

void
CPU::setWatchpoint(u32 addr, isize ignores)
{
    if (debugger.watchpoints.isSetAt(addr)) throw CoreError(CoreError::WP_ALREADY_SET, addr);

    debugger.watchpoints.setAt(addr, ignores);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}

void
CPU::moveWatchpoint(isize nr, u32 newAddr)
{
    if (!debugger.watchpoints.guardNr(nr)) throw CoreError(CoreError::WP_NOT_FOUND, nr);

    debugger.watchpoints.replace(nr, newAddr);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}

void
CPU::deleteWatchpoint(isize nr)
{
    if (!debugger.watchpoints.guardNr(nr)) throw CoreError(CoreError::WP_NOT_FOUND, nr);

    debugger.watchpoints.remove(nr);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}

void
CPU::deleteWatchpointAt(u32 addr)
{
    if (!debugger.watchpoints.guardAt(addr)) throw CoreError(CoreError::WP_NOT_FOUND, addr);

    debugger.watchpoints.removeAt(addr);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}

void
CPU::deleteAllWatchpoints()
{
    debugger.watchpoints.removeAll();
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}

void
CPU::toggleWatchpoint(isize nr)
{
    debugger.watchpoints.isEnabled(nr) ? disableWatchpoint(nr) : enableWatchpoint(nr);
}

void
CPU::setEnableWatchpoint(isize nr, bool value)
{
    if (!debugger.watchpoints.guardNr(nr)) throw CoreError(CoreError::WP_NOT_FOUND, nr);

    debugger.watchpoints.setEnable(nr, value);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}

void
CPU::setEnableWatchpointAt(u32 addr, bool value)
{
    if (!debugger.watchpoints.guardAt(addr)) throw CoreError(CoreError::WP_NOT_FOUND, addr);

    debugger.watchpoints.setEnableAt(addr, value);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}

void
CPU::setEnableAllWatchpoints(bool value)
{
    debugger.watchpoints.setEnableAll(value);
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::WATCHPOINT));
}


//
// Memory API
//

u8
CPU::read(u16 addr)
{
    return mem.peek(addr);
}

void
CPU::write(u16 addr, u8 val)
{
    mem.poke(addr, val);

    // Pause if a watched TIA register has been written
    if (tia.hasWatches()) [[unlikely]] {

        addr &= 0x1FFF;
        if (mem.decode(addr) == MemType::TIA && tia.isWatched(TIARegister(addr & 0x3F))) {
            if (!isRunAheadInstance()) didReachWatchpoint(addr);
        }
    }
}

u8
CPU::readDasm(u16 addr) const
{
    return mem.spy(addr);
}

}
