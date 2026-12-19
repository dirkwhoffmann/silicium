// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#include "vcconfig.h"
#include "LogicAnalyzer.h"
#include "Emulator.h"

namespace vc64 {

u32
LogicAnalyzer::runLoopFlags() const
{
    return isRecording() ? RL::LOGIC_ANALYZER : 0;
}

void
LogicAnalyzer::record()
{
    auto sample = LogicAnalyzerSample {

        .frame      = i64(c64.frame),
        .vpos       = c64.scanline,
        .hpos       = c64.rasterCycle,
        .cycle      = cpu.clock
    };

    // Phase 1: Only VICII accesses the bus
    if (vic.phi1Cycle == cpu.clock) {

        sample.addrPhi1 = vic.addrBusPhi1;
        sample.dataPhi1 = vic.dataBusPhi1;
        sample.ownerPhi1 = BusOwner::VICII;
        sample.accessPhi1 = vic.accessPhi1;
    }

    // Phase 2: VICII has priority, as it has taken the bus away from the CPU
    if (vic.phi2Cycle == cpu.clock) {

        sample.addrPhi2 = vic.addrBusPhi2;
        sample.dataPhi2 = vic.dataLatchPhi2;
        sample.owner = BusOwner::VICII;
        sample.accessPhi2 = vic.accessPhi2;

    } else if (cpu.busCycle == cpu.clock) {

        sample.addrPhi2 = cpu.busAddr;
        sample.dataPhi2 = cpu.busData;
        sample.read = cpu.busRead;
        sample.owner = BusOwner::CPU;
    }

    // Control lines
    if (cpu.getIrqLine()) sample.lines |= LA::IRQ;
    if (cpu.getNmiLine()) sample.lines |= LA::NMI;
    if (cpu.getRdyLine()) sample.lines |= LA::RDY;
    if (!vic.baLine.current()) sample.lines |= LA::BA;
    if (vic.badLine) sample.lines |= LA::BADLINE;

    for (isize i = 0; i < LA_CHANNEL_COUNT; i++) {
        if (config.channel[i] == Probe::MEMORY) sample.values[i] = mem.spypeek(config.addr[i]);
    }

    trace.put(sample);
}

i16
LogicAnalyzer::extract(Probe probe, const LogicAnalyzerSample &sample)
{
    auto is = [&](u8 signal) -> i16 { return (sample.lines & signal) ? 1 : 0; };

    switch (probe) {

        case Probe::IRQ:        return is(LA::IRQ);
        case Probe::NMI:        return is(LA::NMI);
        case Probe::RDY:        return is(LA::RDY);
        case Probe::BA:         return is(LA::BA);
        case Probe::AEC:        return sample.owner != BusOwner::VICII;
        case Probe::BADLINE:    return is(LA::BADLINE);
        case Probe::RW:         return sample.owner == BusOwner::CPU ? i16(sample.read) : i16(1);

        default:
            return -1;
    }
}

void
LogicAnalyzer::endFrame()
{
    if (isRecording()) publish();
}

void
LogicAnalyzer::publish()
{
    {   SYNCHRONIZED

        stable.clear();
        for (auto i = trace.begin(); i != trace.end(); i = trace.next(i)) {

            auto &sample = stable.emplace_back(trace.elements[i]);

            for (isize c = 0; c < LA_CHANNEL_COUNT; c++) {
                if (config.channel[c] != Probe::MEMORY) sample.values[c] = extract(config.channel[c], sample);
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
