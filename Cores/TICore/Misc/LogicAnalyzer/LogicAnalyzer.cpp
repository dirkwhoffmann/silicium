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
#include "LogicAnalyzer.h"
#include "Atari.h"

namespace tiara {

void
LogicAnalyzer::record(const RecordedSignals &signals)
{
    auto sample = LogicAnalyzerSample {

        .frame      = atari.frame,
        .vpos       = tia.getY(),
        .hpos       = tia.getX(),
        .cycle      = cpu.clock,
        .read       = atari.rw,
        .state      = signals
    };

    for (isize i = 0; i < LA_CHANNEL_COUNT; i++) {
        if (config.channel[i] == Probe::MEMORY) sample.values[i] = mem.spy(config.addr[i]);
    }

    trace.put(sample);
}

i16
LogicAnalyzer::extract(Probe probe, const RecordedSignals &signals)
{
    switch (probe) {

        case Probe::PHI1:       return signals.is(XRAY_PHI1);
        case Probe::PHI2:       return signals.is(XRAY_PHI2);
        case Probe::RDY:        return signals.is(XRAY_RDY);
        case Probe::SEC:        return signals.is(XRAY_SEC);
        case Probe::SECL:       return signals.is(XRAY_SECL);
        case Probe::HMC:        return signals.hmc;
        case Probe::HBLANK:     return signals.is(XRAY_HBLANK);
        case Probe::VBLANK:     return signals.is(XRAY_VBLANK);
        case Probe::VSYNC:      return signals.is(XRAY_VSYNC);

        case Probe::PF:
        case Probe::BL:
        case Probe::M0:
        case Probe::M1:
        case Probe::P0:
        case Probe::P1:

            return GET_BIT(signals.objects, long(probe) - long(Probe::PF)) ? 1 : 0;

        default:
            return -1;
    }
}

void
LogicAnalyzer::endFrame()
{
    if (isConnected()) publish();
}

void
LogicAnalyzer::publish()
{
    {   SYNCHRONIZED

        stable.clear();
        for (auto i = trace.begin(); i != trace.end(); i = trace.next(i)) {

            auto &sample = stable.emplace_back(trace.elements[i]);

            for (isize c = 0; c < LA_CHANNEL_COUNT; c++) {
                if (config.channel[c] != Probe::MEMORY) sample.values[c] = extract(config.channel[c], sample.state);
            }
        }
    }
}

std::vector<LogicAnalyzerSample>
LogicAnalyzer::getTrace() const
{
    {   SYNCHRONIZED

        return stable;
    }
}

void
LogicAnalyzer::clear()
{
    trace.clear();
    publish();
}

void
LogicAnalyzer::_didReset(bool hard)
{
    clear();
}

void
LogicAnalyzer::_didLoad()
{
    // The recorded samples belong to another state
    clear();
}

void
LogicAnalyzer::_pause()
{
    // Show everything up to the cycle the emulator has stopped at
    publish();
}

}
