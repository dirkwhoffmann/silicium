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

/* Successor of the Tigervision cartridge for homebrew games (3E+)
 *
 * The cartridge area is divided into four areas of 1 KB. Each of them shows a
 * 1 KB Rom bank or a 512 byte RAM bank, which is readable in the first half of
 * the area and writable in the second.
 *
 *     Address        Written value
 *     -----------------------------------------------------------
 *     3F             Area (bits 6 - 7), Rom bank (bits 0 - 5)
 *     3E             Area (bits 6 - 7), RAM bank (bits 0 - 5)
 *
 * All areas start with the first Rom bank, which contains the reset vector.
 */
class TigervisionPlusCartridge final : public Cartridge {

    // Added to the bank number if an area shows RAM
    static constexpr isize RAM = 64;

    // Selected bank of each area
    isize area[4] = { };

    // The size is a multiple of 1 KB with up to 64 banks
    isize romSize(isize imageSize) const override
    {
        return std::clamp((imageSize + 0x200) / 0x400, isize(1), isize(64)) * 0x400;
    }
    isize ramSize() const override { return 0x8000; }

    isize selected(u16 addr) const { return area[(addr >> 10) & 3]; }
    bool showsRam(u16 addr) const { return selected(addr) & RAM; }
    isize ramCell(u16 addr) const { return (selected(addr) & 63) * 0x200 + (addr & 0x1FF); }
    static bool isWriteArea(u16 addr) { return addr & 0x200; }

    template <class T> void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker << area;
    }

public:

    void operator << (SerChecker &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerCounter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerResetter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerReader &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerWriter &worker) override { Cartridge::operator<<(worker); serialize(worker); }

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<TigervisionPlusCartridge>(*this); }

    void cloneState(const Cartridge &other) override
    {
        Cartridge::cloneState(other);

        auto &cart = dynamic_cast<const TigervisionPlusCartridge &>(other);
        std::copy(std::begin(cart.area), std::end(cart.area), std::begin(area));
    }

    void reset() override
    {
        Cartridge::reset();
        for (auto &it : area) it = 0;
    }

    u8 peek(u16 addr, u8 bus) override
    {
        if (showsRam(addr) && isWriteArea(addr)) return ram[ramCell(addr)] = bus;

        return spy(addr);
    }

    u8 spy(u16 addr) const override
    {
        return showsRam(addr) ? ram[ramCell(addr)] : readRom(selected(addr), 0x400, addr);
    }

    void poke(u16 addr, u8 value) override
    {
        if (showsRam(addr) && isWriteArea(addr)) ram[ramCell(addr)] = value;
    }

    void snoop(u16 addr, u8 value, bool write) override
    {
        addr &= 0x1FFF;

        if (write && addr == 0x3F) area[value >> 6] = (value & 63) % (rom.size / 0x400);
        if (write && addr == 0x3E) area[value >> 6] = (value & 63) | RAM;
    }
};

}
