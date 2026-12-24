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
#include "Atari.h"
#include "Option.h"
#include "Emulator.h"
#include "RVMFile.h"

namespace tiara {

Atari::Atari(class Emulator& ref, isize id) : ConfigurableComponent(ref, id)
{    
    logmsg(LOG_RUN, "Creating Atari\n");

    std::fill(std::begin(trigger), std::end(trigger), NEVER);

    subComponents = std::vector<CoreComponent *> {

        &host,
        &mem,
        &cpu,
        &pia,
        &tia,
        &audioPort,
        &cartPort,
        &videoPort,
        &port1,
        &port2,
        &monitor,
        &logicAnalyzer,
        &regressionTester,
        &retroShell,
        &rshShell,
        &rpcShell,
        &remoteManager
    };
}

Atari::~Atari()
{
    logmsg(LOG_RUN, "Destructing Atari\n");
}


//
// Methods from Dumpable
//

void
Atari::_dump(Category category, std::ostream &os) const
{
    using namespace utl;
    auto append = [&](const string &s1, const string &s2) {
        return s1.empty() ? s2 : s1 + ", " + s2;
    };

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        string str = "";
        if (flags & RL::BREAKPOINT)     str = append(str, "BREAKPOINT");
        if (flags & RL::WATCHPOINT)     str = append(str, "WATCHPOINT");
        if (flags & RL::BEAMTRAP)       str = append(str, "BEAMTRAP");
        if (flags & RL::CPU_JAM)        str = append(str, "CPU_JAM");
        if (flags & RL::SINGLE_STEP)    str = append(str, "SINGLE_STEP");
        if (flags & RL::SINGLE_CYCLE)   str = append(str, "SINGLE_CYCLE");
        if (flags & RL::FINISH_LINE)    str = append(str, "FINISH_LINE");
        if (flags & RL::FINISH_FRAME)   str = append(str, "FINISH_FRAME");

        os << tab("Runloop flags");
        os << (str.empty() ? "-" : str) << std::endl;
        os << std::endl;

        os << tab("Frame");
        os << dec(frame) << std::endl;
        os << tab("CPU progress");
        os << dec(cpu.clock) << " Cycles" << std::endl;
        os << tab("Beam position");
        os << "(" << dec(tia.getY()) << "," << dec(tia.getX()) << ")" << std::endl;
        os << tab("Address bus");
        os << hex(addrBus) << std::endl;
        os << tab("Data bus");
        os << hex(dataBus) << std::endl;
        os << std::endl;

        for (auto &it : PanelSwitchEnum::elements()) {

            os << tab(PanelSwitchEnum::help(it));
            os << dec(getSwitch(it)) << std::endl;
        }
    }

    if (category == Category::Summary) {

        os << tab("TIA");
        os << TIARevisionEnum::key(tia.getConfig().revision) << std::endl;
        cartPort._dump(Category::Summary, os);
    }

    if (category == Category::Checksums) {

        for (auto &c : subComponents) {

            os << tab(c->objectName());
            os << hex(c->checksum(false))  << "  " << dec(c->size()) << " bytes";
            os << std::endl;

            for (auto &cc : c->subComponents) {

                os << tab(cc->objectName());
                os << hex(cc->checksum(true)) << "  " << dec(cc->size()) << " bytes";
                os << std::endl;
            }
        }
    }

    if (category == Category::Current) {

        os << std::setfill('0') << std::uppercase << std::hex << std::right;
        os << string(15, ' ');
        os << " PC  SR AC XR YR SP  NV-BDIZC" << std::endl;
        os << string(15, ' ');
        os << std::setw(4) << isize(cpu.reg.pc0) << " ";
        os << std::setw(2) << isize(cpu.getP()) << " ";
        os << std::setw(2) << isize(cpu.reg.a) << " ";
        os << std::setw(2) << isize(cpu.reg.x) << " ";
        os << std::setw(2) << isize(cpu.reg.y) << " ";
        os << std::setw(2) << isize(cpu.reg.sp) << "  ";
        os << (cpu.getN() ? "1" : "0");
        os << (cpu.getV() ? "1" : "0");
        os << "1";
        os << (cpu.getB() ? "1" : "0");
        os << (cpu.getD() ? "1" : "0");
        os << (cpu.getI() ? "1" : "0");
        os << (cpu.getZ() ? "1" : "0");
        os << (cpu.getC() ? "1" : "0");
        os << std::endl;
    }

    if (category == Category::Trace) {

        std::stringstream ss;

        cpu.debugger.dumpLogBuffer(os, 8);
        os << "\n";
        dump(Category::Current, os);
        os << "\n";
        cpu.debugger.disassembleRange(os, cpu.getPC0(), 8);
    }
}


//
// Methods from Configurable
//

i64
Atari::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::ATARI_WARP_MODE:         return (i64)config.warpMode;
        case Opt::ATARI_SPEED_BOOST:       return (i64)config.speedBoost;
        case Opt::ATARI_VSYNC:             return (i64)config.vsync;
        case Opt::ATARI_RUN_AHEAD:         return (i64)config.runAhead;

        default:
            fatalError;
    }
}

void
Atari::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::ATARI_WARP_MODE:

            if (!WarpEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, WarpEnum::keyList());
            }
            return;

        case Opt::ATARI_SPEED_BOOST:

            if (value < 50 || value > 200) {
                throw CoreError(CoreError::OPT_INV_ARG, "50...200");
            }
            return;

        case Opt::ATARI_VSYNC:

            return;

        case Opt::ATARI_RUN_AHEAD:

            if (value < -RUN_BEHIND_FRAMES || value > RUN_AHEAD_FRAMES) {
                throw CoreError(CoreError::OPT_INV_ARG,
                                std::to_string(-RUN_BEHIND_FRAMES) + "..." + std::to_string(RUN_AHEAD_FRAMES));
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
Atari::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::ATARI_WARP_MODE:

            config.warpMode = Warp(value);
            return;

        case Opt::ATARI_VSYNC:

            config.vsync = bool(value);
            return;

        case Opt::ATARI_SPEED_BOOST:

            config.speedBoost = isize(value);
            return;

        case Opt::ATARI_RUN_AHEAD:

            config.runAhead = isize(value);
            return;

        default:
            fatalError;
    }
}

}
