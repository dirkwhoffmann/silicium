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

#include "CPUTypes.h"
#include "Peddle.h"
#include "CmdQueue.h"
#include "SubComponent.h"

using namespace tiara::peddle;

namespace tiara {

class CPU final : public SubComponent, public Peddle {

    friend class Atari;

    Descriptions descriptions = {{

        .type           = Class::CPU,
        .name           = "CPU",
        .description    = "Central Processing Unit",
        .shell          = "cpu"
    }};

    Options options = {

        Opt::DASM_NUMBERS
    };

    // Current configuration
    CPUConfig config = { };

    // The address of the most recently reached breakpoint (-1 if none)
    i32 breakpointPC = -1;

    // The PC of the instruction that hit the most recent watchpoint (-1 if none)
    i32 watchpointPC = -1;

public:

    // Peddle keeps the clock and the registers protected
    using Peddle::clock;
    using Peddle::reg;


    //
    // Methods
    //

public:

    CPU(Atari& ref);
    CPU(CPUModel cpuModel, Atari& ref);

    CPU& operator= (const CPU& other) {

        copyState(other);

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T>
    void serialize(T& worker)
    {
        // A soft reset keeps the state (see _didReset())
        if (isSoftResetter(worker)) return;

        Peddle::serialize(worker);

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;
    void _trackOn() override;
    void _trackOff() override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<CPUInfo> info = utl::Backed<CPUInfo>([this] { return cacheInfo(); });

    CPUInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const CPUConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;

    // Returns the current disassembler style with another number format
    DasmStyle dasmStyle(DasmNumbers numbers) const;


    //
    // Methods from Peddle
    //

public:

    virtual u8 read(u16 addr) override;
    virtual void write(u16 addr, u8 val) override;
    virtual u8 readDasm(u16 addr) const override;

    virtual void didHaltCPU() override;
    virtual void didReachBreakpoint(u16 addr) override;
    virtual void didReachWatchpoint(u16 addr) override;
    virtual void didReachSoftstop(u16 addr) override;


    //
    // Changing state
    //

    // Continues program execution at the specified address
    void jump(u16 addr);


    //
    // Processing commands
    //

public:

    // Processes a command from the command queue
    void processCommand(const Command &cmd);

private:

    // Carries out a command of type GUARD_xxx
    void processGuardCommand(const Command &cmd);


    //
    // Debugging (Breakpoints)
    //

public:

    void setBreakpoint(u32 addr, isize ignores = 0);
    void moveBreakpoint(isize nr, u32 newAddr);

    void deleteBreakpoint(isize nr);
    void deleteBreakpointAt(u32 addr);
    void deleteAllBreakpoints();

    void enableBreakpoint(isize nr) { setEnableBreakpoint(nr, true); }
    void enableBreakpointAt(u32 addr) { setEnableBreakpointAt(addr, true); }
    void enableAllBreakpoints() { setEnableAllBreakpoints(true); }

    void disableBreakpoint(isize nr) { setEnableBreakpoint(nr, false); }
    void disableBreakpointAt(u32 addr) { setEnableBreakpointAt(addr, false); }
    void disableAllBreakpoints() { setEnableAllBreakpoints(false); }

    void toggleBreakpoint(isize nr);

private:

    void setEnableBreakpoint(isize nr, bool value);
    void setEnableBreakpointAt(u32 addr, bool value);
    void setEnableAllBreakpoints(bool value);


    //
    // Debugging (Watchpoints)
    //

public:

    void setWatchpoint(u32 addr, isize ignores = 0);
    void moveWatchpoint(isize nr, u32 newAddr);

    void deleteWatchpoint(isize nr);
    void deleteWatchpointAt(u32 addr);
    void deleteAllWatchpoints();

    void enableWatchpoint(isize nr) { setEnableWatchpoint(nr, true); }
    void enableWatchpointAt(u32 addr) { setEnableWatchpointAt(addr, true); }
    void enableAllWatchpoints() { setEnableAllWatchpoints(true); }

    void disableWatchpoint(isize nr) { setEnableWatchpoint(nr, false); }
    void disableWatchpointAt(u32 addr) { setEnableWatchpointAt(addr, false); }
    void disableAllWatchpoints() { setEnableAllWatchpoints(false); }

    void toggleWatchpoint(isize nr);

private:

    void setEnableWatchpoint(isize nr, bool value);
    void setEnableWatchpointAt(u32 addr, bool value);
    void setEnableAllWatchpoints(bool value);
};

}
