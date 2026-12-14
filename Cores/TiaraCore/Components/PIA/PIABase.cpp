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
#include "PIA.h"
#include "Atari.h"

namespace tiara {

void
PIA::_didReset(bool hard)
{
    if (hard) {

        interval = 1;

        switch (config.ramPattern) {

            case RamPattern::ZEROES:
            {
                memset(ram, 0x00, 128);
                break;
            }
            case RamPattern::ONES:
            {
                memset(ram, 0xFF, 128);
                break;
            }
            case RamPattern::RANDOM:
            {
                auto ran = atari.random();
                for (isize i = 0; i < 128; i++, ran = atari.random(ran)) ram[i] = (u8)ran;
                break;
            }
            default:
                fatalError;
        }
    }

    // Start the timer
    timerStart = cpu.clock + 1;
    scheduleTimer();

    // Get the port bits right
    updatePA();
    updatePB();
}

void
PIA::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::Registers) {

        auto edge = posEdgeDetect ? "Positive Edge" : "Negative Edge";

        os << tab("PRA") << hex(pra) << std::endl;
        os << tab("PRB") << hex(prb) << std::endl;
        os << tab("DDRA") << hex(ddra) << std::endl;
        os << tab("DDRB") << hex(ddrb) << std::endl;
        os << tab("INTENA") << hex(intena) << std::endl;
        os << tab("INSTAT") << hex(instat) << std::endl;
        os << tab("EDGCTRL") << edge << std::endl;
    }

    if (category == Category::State) {

        os << tab("PA") << hex(pa) << std::endl;
        os << tab("PB") << hex(pb) << std::endl;
        os << std::endl;
        os << tab("Timer") << dec(timer) << std::endl;
        os << tab("Counter") << dec(cacheInfo().timer.counter) << std::endl;
        os << tab("Interval") << dec(interval) << std::endl;
    }
}

PIAInfo
PIA::cacheInfo() const
{
    PIAInfo result = { };

    {   SYNCHRONIZED

        result.portA.port = pa;
        result.portA.reg = pra;
        result.portA.dir = ddra;
        result.portA.ext = paExternal();

        result.portB.port = pb;
        result.portB.reg = prb;
        result.portB.dir = ddrb;
        result.portB.ext = pbExternal();

        result.timer.intim = timer;
        result.timer.counter = isize((cpu.clock + 1 - timerStart) % 1024);
        result.timer.interval = interval;

        result.irq.intena = intena;
        result.irq.instat = instat;
        result.irq.posEdgeDetect = posEdgeDetect;
    }

    return result;
}

i64
PIA::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::MEM_INIT_PATTERN:  return (i64)config.ramPattern;

        default:
            fatalError;
    }
}

void
PIA::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::MEM_INIT_PATTERN:

            if (!RamPatternEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, RamPatternEnum::keyList());
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
PIA::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::MEM_INIT_PATTERN:

            config.ramPattern = (RamPattern)value;
            return;

        default:
            fatalError;
    }
}

}
