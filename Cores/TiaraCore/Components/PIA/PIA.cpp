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

u8
PIA::peekRam(u16 addr)
{
    return ram[addr & 0x7F];
}

u8
PIA::peekReg(u16 addr)
{
    u8 result;

    addr &= 0x1F;

    switch (addr) {

        case 0x04: case 0x0C: case 0x14: case 0x1C:
        case 0x06: case 0x0E: case 0x16: case 0x1E:

            if (timer != 0xFF && GET_BIT(instat, 7)) {

                CLR_BIT(instat, 7);
                scheduleTimer();
            }
            REPLACE_BIT(intena, 7, GET_BIT(addr, 3));
            result = timer;
            break;

        case 0x05: case 0x0D: case 0x15: case 0x1D:
        case 0x07: case 0x0F: case 0x17: case 0x1F:

            // Only clears the PA7 flag. The timer flag is cleared by the timer.
            result = instat;
            CLR_BIT(instat, 6);
            break;

        default:

            result = spyReg(addr);
            break;
    }

    logmsg(LOG_PIA_REG, "PIA::peek(%s) = %02x\n", PIARegisterEnum::key(PIARegister(addr)), result);

    return result;
}

u8
PIA::spyRam(u16 addr) const
{
    return ram[addr & 0x7F];
}

u8
PIA::spyReg(u16 addr) const
{
    switch (addr & 0x1F) {

        case 0x00: case 0x08: case 0x10: case 0x18: return pa;
        case 0x01: case 0x09: case 0x11: case 0x19: return ddra;
        case 0x02: case 0x0A: case 0x12: case 0x1A: return pb;
        case 0x03: case 0x0B: case 0x13: case 0x1B: return ddrb;
        case 0x04: case 0x0C: case 0x14: case 0x1C: return timer;
        case 0x05: case 0x0D: case 0x15: case 0x1D: return instat;
        case 0x06: case 0x0E: case 0x16: case 0x1E: return timer;
        case 0x07: case 0x0F: case 0x17: case 0x1F: return instat;

        default:
            fatalError;
    }
}

void
PIA::pokeRam(u16 addr, u8 val)
{
    ram[addr & 0x7F] = val;
}

void
PIA::pokeReg(u16 addr, u8 val)
{
    addr &= 0x1F;

    logmsg(LOG_PIA_REG, "PIA::poke(%s, %02x)\n", PIARegisterEnum::key(PIARegister(addr)), val);

    // 000x x0xx: IO
    // 0001 x1xx: Interval timer
    // 0000 x1xx: Edge detect control

    switch (addr) {

        case 0x00: case 0x08: case 0x10: case 0x18:

            pokePRA(val);
            break;

        case 0x01: case 0x09: case 0x11: case 0x19:

            pokeDDRA(val);
            break;

        case 0x02: case 0x0A: case 0x12: case 0x1A:

            pokePRB(val);
            break;

        case 0x03: case 0x0B: case 0x13: case 0x1B:

            pokeDDRB(val);
            break;

        case 0x04: case 0x05: case 0x06: case 0x07:
        case 0x0C: case 0x0D: case 0x0E: case 0x0F:

            posEdgeDetect = GET_BIT(addr, 0);
            REPLACE_BIT(intena, 6, GET_BIT(addr, 1));
            break;

        case 0x14:  pokeTIMxT(1, val, false); break;
        case 0x15:  pokeTIMxT(8, val, false); break;
        case 0x16:  pokeTIMxT(64, val, false); break;
        case 0x17:  pokeTIMxT(1024, val, false); break;
        case 0x1C:  pokeTIMxT(1, val, true); break;
        case 0x1D:  pokeTIMxT(8, val, true); break;
        case 0x1E:  pokeTIMxT(64, val, true); break;
        case 0x1F:  pokeTIMxT(1024, val, true); break;

        default:
            fatalError;
    }
}

void
PIA::pokePRA(u8 val)
{
    pra = val;
    updatePA();
}

void
PIA::pokeDDRA(u8 val)
{
    ddra = val;
    updatePA();
}

void
PIA::pokePRB(u8 val)
{
    prb = val;
    updatePB();
}

void
PIA::pokeDDRB(u8 val)
{
    ddrb = val;
    updatePB();
}

void
PIA::pokeTIMxT(isize x, u8 val, bool irqEnable)
{
    interval = x;
    timer = val;
    REPLACE_BIT(intena, 7, irqEnable);
    CLR_BIT(instat, 7);
    timerStart = cpu.clock + 1;
    scheduleTimer();
}

void
PIA::updatePA()
{
    updatePA((ddra & pra) | (~ddra & paExternal()));
}

void
PIA::updatePA(u8 val)
{
    if (posEdgeDetect) {

        // Check for a rising edge on PA7
        if (RISING_EDGE_BIT(pa, val, 7)) SET_BIT(instat, 6);

    } else {

        // Check for a falling edge on PA7
        if (FALLING_EDGE_BIT(pa, val, 7)) SET_BIT(instat, 6);
    }

    if (pa != val) {

        pa = val;

        // Port A selects the rows of a keypad
        tia.updateInpt();
    }
}

void
PIA::updatePB()
{
    updatePB((ddrb & prb) | (~ddrb & pbExternal()));
}

void
PIA::updatePB(u8 val)
{
    pb = val;
}

u8
PIA::paExternal() const
{
    return port1.getPiaBits() & port2.getPiaBits();
}

u8
PIA::pbExternal() const
{
    u8 result = 0xFF;

    if (atari.getSwitch(PanelSwitch::RESET)) CLR_BIT(result, 0);
    if (atari.getSwitch(PanelSwitch::SELECT)) CLR_BIT(result, 1);
    // In SECAM consoles, this line is hard-wired to the position for black and white
    auto secam = tia.getTraits().palette == TIAPalette::SECAM;
    if (atari.getSwitch(PanelSwitch::COLOR) || secam) CLR_BIT(result, 3);
    if (atari.getSwitch(PanelSwitch::DIFF_A)) CLR_BIT(result, 6);
    if (atari.getSwitch(PanelSwitch::DIFF_B)) CLR_BIT(result, 7);

    return result;
}

void
PIA::processEvent()
{
    // The timer expires if it is decremented at zero
    if (timer == 0) SET_BIT(instat, 7);

    timer--;
    scheduleTimer();
}

Cycle
PIA::timerPeriod() const
{
    // A soft reset leaves the interval at zero. The prescaler has 10 bits.
    return interval ? interval : 1024;
}

void
PIA::scheduleTimer()
{
    auto next = cpu.clock + 1;

    if (GET_BIT(instat, 7)) {

        // Count in each cycle until the final value has been reached
        if (timer == 0x80) {
            atari.cancel<SLOT_PIA>();
        } else {
            atari.scheduleAbs<SLOT_PIA>(next, PIA_TICK);
        }

    } else {

        // Find the first tick that has not been processed yet
        auto period = timerPeriod();
        auto ticks = (next - timerStart + period - 1) / period;

        atari.scheduleAbs<SLOT_PIA>(timerStart + ticks * period, timer ? PIA_TICK : PIA_EXPIRE);
    }
}

void
PIA::setTimer(u8 timer, isize counter, isize interval, bool expired)
{
    this->timer = timer;
    this->interval = interval;
    REPLACE_BIT(instat, 7, expired);
    timerStart = cpu.clock + 1 - counter;
    scheduleTimer();
}

}
