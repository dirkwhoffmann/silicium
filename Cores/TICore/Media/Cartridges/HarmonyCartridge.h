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

/* Extended version of the CBS RAM Plus cartridge (FA2)
 *
 * This type only exists as a program for the Harmony cartridge. It has six or
 * seven 4 KB banks (hotspots FF5 - FFB) and 256 bytes of RAM. The first half of
 * the RAM area is for writing, the second for reading.
 *
 * A program can keep the RAM in the flash memory of the cartridge, e.g., to
 * save high scores. The last byte of the RAM selects the operation (1 = load,
 * 2 = save), and an access to FF4 starts it. Bit 6 of FF4 is set until the
 * operation is completed. If it was successful, the last byte of the RAM is 0.
 *
 * Here, the flash memory is part of the cartridge state. It survives a reset and
 * is stored in snapshots, but it is empty if the cartridge is inserted again.
 */
class HarmonyCartridge final : public Cartridge {

    // CPU cycle in which the current flash operation ends (0 = no operation)
    i64 ready = 0;

    // Some images start with 1 KB of code for the ARM processor
    isize romOffset(isize imageSize) const override { return imageSize > 0x7200 ? 0x400 : 0; }
    isize romSize(isize imageSize) const override { return imageSize <= 0x6200 ? 0x6000 : 0x7000; }

    // The RAM is followed by the flash memory
    isize ramSize() const override { return 2 * 0x100; }

    void switchBank(u16 addr)
    {
        if (auto nr = (addr & 0xFFF) - 0xFF5; nr >= 0 && nr < rom.size / 0x1000) bank[0] = nr;
    }

    void accessFlash()
    {
        if (ready == 0) {

            auto *flash = ram.ptr + 0x100;
            auto operation = ram[0xFF];

            if (operation == 1) std::copy_n(flash, 0x100, ram.ptr);
            if (operation == 2) std::copy_n(ram.ptr, 0x100, flash);

            // Loading takes 0.5 ms, saving takes 101 ms
            ram[0xFF] = operation;
            ready = cycle + 1 + i64(cpuFrequency) * (operation == 2 ? 1010 : 5) / 10000;

        } else if (cycle >= ready) {

            ready = 0;
            ram[0xFF] = 0;
        }
    }

    template <class T> void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker << ready;
    }

public:

    void operator << (SerChecker &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerCounter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerResetter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerReader &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerWriter &worker) override { Cartridge::operator<<(worker); serialize(worker); }

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<HarmonyCartridge>(*this); }

    void cloneState(const Cartridge &other) override
    {
        Cartridge::cloneState(other);
        ready = dynamic_cast<const HarmonyCartridge &>(other).ready;
    }

    void reset() override
    {
        // The flash memory keeps its contents
        std::fill_n(ram.ptr, 0x100, u8(0));
        bank[0] = 0;
        ready = 0;
    }

    u8 peek(u16 addr, u8 bus) override
    {
        if ((addr & 0xFFF) < 0x100) return ram[addr & 0xFF] = bus;

        if ((addr & 0xFFF) == 0xFF4) accessFlash();
        switchBank(addr);
        return spy(addr);
    }

    u8 spy(u16 addr) const override
    {
        if ((addr & 0xFFF) < 0x200) return ram[addr & 0xFF];

        auto result = readRom(bank[0], 0x1000, addr);
        return (addr & 0xFFF) == 0xFF4 ? u8((result & ~0x40) | (ready ? 0x40 : 0)) : result;
    }

    void poke(u16 addr, u8 value) override
    {
        if ((addr & 0xFFF) < 0x100) ram[addr & 0xFF] = value;

        if ((addr & 0xFFF) == 0xFF4) accessFlash();
        switchBank(addr);
    }
};

}
