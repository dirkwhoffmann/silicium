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

#include "PIATypes.h"
#include "AtariTypes.h"
#include "SubComponent.h"

namespace tiara {

class PIA final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::PIA,
        .name           = "PIA",
        .description    = "Peripheral Interface Adapter",
        .shell          = "pia"
    }};

    Options options = {

        Opt::MEM_INIT_PATTERN
    };

    // Current configuration
    PIAConfig config = { };

    // Memory
    u8 ram[128] = { };

    // Peripheral data registers
    u8 pra = 0;
    u8 prb = 0;

    // Data direction registers
    u8 ddra = 0;
    u8 ddrb = 0;

    /* Interval timer
     *
     * The timer counts down every 'interval' cycles, beginning in cycle
     * 'timerStart'. Once it has expired, it counts down in every cycle until it
     * reaches 0x80. Reading the timer brings it back to the original pace.
     * Counting is done by events (see scheduleTimer()).
     */
    u8 timer = 0;
    isize interval = 0;
    Cycle timerStart = 0;

    /* Interrupt registers (enable and status)
     *
     *   Bit 6: PA7 interrupt
     *   Bit 7: Timer interrupt
     *
     * All other bits are unused.
     */
    u8 intena = 0;
    u8 instat = 0;

    // Edge control bit 0 (PA7 interrupts)
    bool posEdgeDetect = false;


    //
    // Chip interface
    //

public:

    // Data ports
    u8 pa = 0;
    u8 pb = 0;


    //
    // Initializing
    //

public:

    PIA(Atari &ref) : SubComponent(ref) { }

    PIA& operator= (const PIA& other) {

        CLONE(config)

        CLONE_ARRAY(ram)

        CLONE(pra)
        CLONE(prb)
        CLONE(ddra)
        CLONE(ddrb)
        CLONE(timer)
        CLONE(interval)
        CLONE(timerStart)
        CLONE(intena)
        CLONE(instat)
        CLONE(posEdgeDetect)
        CLONE(pa)
        CLONE(pb)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T>
    void serialize(T& worker)
    {
        worker

        << ram

        << pra
        << prb
        << ddra
        << ddrb
        << timer
        << interval
        << timerStart
        << intena
        << instat
        << posEdgeDetect
        << pa
        << pb;

        if (isResetter(worker)) return;

        worker

        << config.ramPattern;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<PIAInfo> info = utl::Backed<PIAInfo>([this] { return cacheInfo(); });

    PIAInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const PIAConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Accessing registers and memory
    //

public:

    u8 peekRam(u16 addr);
    u8 peekReg(u16 addr);

    u8 spyRam(u16 addr) const;
    u8 spyReg(u16 addr) const;

    void pokeRam(u16 addr, u8 val);
    void pokeReg(u16 addr, u8 val);

private:

    void pokePRA(u8 val);
    void pokeDDRA(u8 val);
    void pokePRB(u8 val);
    void pokeDDRB(u8 val);
    void pokeTIMxT(isize x, u8 val, bool enable);


    //
    // Managing the I/O ports
    //

public:

    // Returns the levels of port A
    u8 getPA() const { return pa; }

    void updatePA();
    void updatePB();

private:

    void updatePA(u8 val);
    void updatePB(u8 val);

private:

    u8 paExternal() const;
    u8 pbExternal() const;


    //
    // Executing
    //

public:

    // Counts down the interval timer
    void processEvent();

    // Puts the interval timer into a certain state (used by the comparison test)
    void setTimer(u8 timer, isize counter, isize interval, bool expired);

private:

    // Returns the number of cycles between two ticks
    Cycle timerPeriod() const;

    // Schedules the next tick of the interval timer (if any)
    void scheduleTimer();
};

}
