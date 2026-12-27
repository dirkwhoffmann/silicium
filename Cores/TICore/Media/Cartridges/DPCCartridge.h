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

#include "Cartridge.h"

namespace tiara {

/* Cartridge with Activision's Display Processor Chip (Pitfall II)
 *
 *     Area           Contents                       Hotspots
 *     -----------------------------------------------------------
 *     000 - 03F      DPC registers (read)
 *     040 - 07F      DPC registers (write)
 *     080 - FFF      Selectable bank (4 KB)         FF8 - FF9
 *
 * Besides 8 KB of program Rom, the cartridge holds 2 KB of display Rom, which
 * the CPU reads through eight data fetchers. Each fetcher has an 11-bit counter,
 * a top and a bottom register, and a flag. The flag is set when the low byte of
 * the counter matches the top register and cleared when it matches the bottom
 * register. Each register access steps the counter downwards.
 *
 * Fetchers 5 to 7 can run in music mode. Then, their counters are clocked by an
 * oscillator on the cartridge and the flags make up a square wave. The program
 * reads the mixed amplitude of the three voices and writes it into an audio
 * volume register of the TIA.
 *
 * In an address of the register area, bits 0 to 2 select the fetcher and bits
 * 3 to 5 the function. Reading:
 *
 *     Function 0 :  Random number (fetchers 0 - 3) or music amplitude (4 - 7)
 *     Function 1 :  Display data
 *     Function 2 :  Display data AND flag
 *     Function 7 :  Flag
 *
 * Writing:
 *
 *     Function 0 :  Top register (clears the flag)
 *     Function 1 :  Bottom register
 *     Function 2 :  Counter, low byte
 *     Function 3 :  Counter, high bits (0 - 2) and music mode (4, fetchers 5 - 7)
 *     Function 6 :  Resets the random number generator
 *
 * Images hold the program Rom followed by the display Rom. Some have 255 more
 * bytes at the end, which are ignored.
 */
class DPCCartridge final : public Cartridge {

    // Frequency of the music oscillator in Hz. It is an RC oscillator, and
    // emulators commonly use this value.
    static constexpr double musicClock = 20000.0;

    // Location of the display Rom in the Rom buffer
    static constexpr isize displayRom = 0x2000;

    // Data fetchers
    u8 top[8] = { };
    u8 bottom[8] = { };
    u16 counter[8] = { };
    u8 flag[8] = { };

    // Music mode of fetchers 5 to 7
    bool musicMode[3] = { };

    // Random number generator
    u8 random = 1;

    // CPU cycle of the latest music update and the fraction of a music clock
    i64 musicCycle = 0;
    double musicFraction = 0.0;

    isize romSize(isize imageSize) const override { return 0x2800; }

    template <class T> void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << top
        << bottom
        << counter
        << flag
        << musicMode
        << random
        << musicCycle
        << musicFraction;
    }

    void switchBank(u16 addr)
    {
        if (auto nr = (addr & 0xFFF) - 0xFF8; nr >= 0 && nr < 2) bank[0] = nr;
    }

    // Advances the random number generator (inverted feedback from bits 7, 5, 4, 3)
    void clockRandom()
    {
        u8 bit = ~((random >> 7) ^ (random >> 5) ^ (random >> 4) ^ (random >> 3)) & 1;
        random = u8(random << 1 | bit);
    }

    // Lets the music fetchers catch up with the oscillator
    void updateMusic()
    {
        auto elapsed = std::max(i64(0), cycle - musicCycle);
        musicCycle = cycle;

        musicFraction += musicClock * double(elapsed) / double(cpuFrequency);
        auto clocks = i64(musicFraction);
        musicFraction -= double(clocks);

        if (clocks == 0) return;

        for (isize i = 5; i < 8; i++) {

            if (!musicMode[i - 5]) continue;

            // The counter runs from top down to 0 and starts over
            isize low = counter[i] & 0xFF;

            if (top[i]) {

                low -= clocks % (top[i] + 1);
                if (low < 0) low += top[i] + 1;

            } else {

                low = 0;
            }
            counter[i] = u16((counter[i] & 0x700) | low);

            if (low <= bottom[i]) flag[i] = 0x00;
            else if (low <= top[i]) flag[i] = 0xFF;
        }
    }

    // Mixes the three voices
    u8 amplitude() const
    {
        static constexpr u8 table[8] = { 0x00, 0x04, 0x05, 0x09, 0x06, 0x0A, 0x0B, 0x0F };

        isize index = 0;
        for (isize i = 0; i < 3; i++) if (musicMode[i] && flag[5 + i]) index |= isize(1) << i;
        return table[index];
    }

    u8 displayData(isize nr) const { return rom[displayRom + 0x7FF - (counter[nr] & 0x7FF)]; }

    // Reads a register without side effects
    u8 readRegister(isize nr, isize function) const
    {
        switch (function) {

            case 0:  return nr < 4 ? random : amplitude();
            case 1:  return displayData(nr);
            case 2:  return displayData(nr) & flag[nr];
            case 7:  return flag[nr];
            default: return 0;
        }
    }

public:

    void operator << (SerChecker &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerCounter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerResetter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerReader &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerWriter &worker) override { Cartridge::operator<<(worker); serialize(worker); }

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<DPCCartridge>(*this); }

    void cloneState(const Cartridge &other) override
    {
        Cartridge::cloneState(other);

        auto &dpc = dynamic_cast<const DPCCartridge &>(other);
        std::copy(std::begin(dpc.top), std::end(dpc.top), std::begin(top));
        std::copy(std::begin(dpc.bottom), std::end(dpc.bottom), std::begin(bottom));
        std::copy(std::begin(dpc.counter), std::end(dpc.counter), std::begin(counter));
        std::copy(std::begin(dpc.flag), std::end(dpc.flag), std::begin(flag));
        std::copy(std::begin(dpc.musicMode), std::end(dpc.musicMode), std::begin(musicMode));
        random = dpc.random;
        musicCycle = dpc.musicCycle;
        musicFraction = dpc.musicFraction;
    }

    void reset() override
    {
        Cartridge::reset();
        bank[0] = startBank();

        std::fill(std::begin(top), std::end(top), u8(0));
        std::fill(std::begin(bottom), std::end(bottom), u8(0));
        std::fill(std::begin(counter), std::end(counter), u16(0));
        std::fill(std::begin(flag), std::end(flag), u8(0));
        std::fill(std::begin(musicMode), std::end(musicMode), false);
        random = 1;
        musicCycle = cycle;
        musicFraction = 0.0;
    }

    u8 peek(u16 addr, u8 bus) override
    {
        if ((addr & 0xFFF) >= 0x80) { switchBank(addr); return spy(addr); }

        clockRandom();
        if ((addr & 0xFFF) >= 0x40) return spy(addr);

        isize nr = addr & 7, function = (addr >> 3) & 7;

        // Update the flag
        if ((counter[nr] & 0xFF) == top[nr]) flag[nr] = 0xFF;
        else if ((counter[nr] & 0xFF) == bottom[nr]) flag[nr] = 0x00;

        if (function == 0 && nr >= 4) updateMusic();
        auto result = readRegister(nr, function);

        // Step the counter (the music oscillator clocks fetchers 5 to 7 in music mode)
        if (nr < 5 || !musicMode[nr - 5]) counter[nr] = (counter[nr] - 1) & 0x7FF;

        return result;
    }

    u8 spy(u16 addr) const override
    {
        if ((addr & 0xFFF) < 0x40) return readRegister(addr & 7, (addr >> 3) & 7);

        return readRom(bank[0], 0x1000, addr);
    }

    void poke(u16 addr, u8 value) override
    {
        if ((addr & 0xFFF) >= 0x80) { switchBank(addr); return; }

        clockRandom();
        if ((addr & 0xFFF) < 0x40) return;

        isize nr = addr & 7, function = (addr >> 3) & 7;
        bool music = nr >= 5 && musicMode[nr - 5];

        switch (function) {

            case 0: top[nr] = value; flag[nr] = 0x00; break;
            case 1: bottom[nr] = value; break;
            case 2: counter[nr] = u16((counter[nr] & 0x700) | (music ? top[nr] : value)); break;

            case 3:

                counter[nr] = u16((counter[nr] & 0xFF) | (value & 0x07) << 8);
                if (nr >= 5) musicMode[nr - 5] = value & 0x10;
                break;

            case 6: random = 1; break;

            default:
                break;
        }
    }
};

}
