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

/* Supercharger by Starpath (AR)
 *
 * The Supercharger holds 6 KB of RAM and 2 KB of Rom. Games are loaded from tape
 * into the RAM. Two banks with 2 KB are visible at a time:
 *
 *     Area           Contents
 *     -----------------------------------------------------------
 *     000 - 7FF      Selectable bank (RAM)
 *     800 - FFF      Selectable bank (RAM or Rom)
 *
 * The cartridge port has no R/W line and the Supercharger can't use the trick
 * with separate areas for reading and writing, because the RAM fills the entire
 * address space. Instead, values are passed on the address bus:
 *
 *     000 - 0FF      Stores the lower half of the address in the data register
 *     FF8            Copies the data register into the control register
 *
 * If writing is enabled, the data register is also written into RAM. This is
 * done by the access in which the address bus changes for the fifth time.
 *
 *     Control register
 *     -----------------------------------------------------------
 *     Bit 0          Turns off the Rom
 *     Bit 1          Enables writing
 *     Bits 2 - 4     Selects the banks
 *
 * Images consist of one or more loads with 8448 bytes each. A load starts with
 * up to 24 pages of data, followed by a header at offset 2000 (hex):
 *
 *     00 - 01        Start address
 *     02             Control register
 *     03             Number of pages
 *     05             Load number
 *     10 - 27        Destination of each page (bank in bits 0 - 1, page in bits 2 - 4)
 *
 * The remaining bytes are checksums and the speed of the progress bar. They are
 * ignored. There are also images with 6 KB that contain nothing but the RAM.
 *
 * The original Rom is protected by copyright. It is replaced by a small program
 * that lets the cartridge copy the data, so games start without a delay. Games
 * with several parts call the Rom to load the next one. Like a real tape, the
 * search starts behind the most recent load and starts over at the end. This is
 * how the parts of games are reached that all have the same number: Each time
 * the console is switched on, the next part is loaded.
 */
class SuperchargerCartridge final : public Cartridge {

    static constexpr isize loadSize = 8448;
    static constexpr isize headerOffset = 0x2000;
    static constexpr isize rawSize = 0x1800;

    // Bank number of the Rom (0 to 2 are RAM banks)
    static constexpr isize romBank = 3;

    /* The loader program
     *
     * Reading from F900 + n loads the part with number n. The result is negative
     * if there is no such part. After that, FA02 contains the value of the
     * control register and FA03 - FA08 a program that starts the game:
     *
     *     CMP $FFF8
     *     JMP <start address>
     *
     * It is run in the RAM of the console, because the Rom may disappear.
     *
     * Games enter the program at F800 with the load number in FA. The original
     * Rom needs the addresses 80 - 9D for itself. Games expect to find a copy of
     * the control register in 80 and preserve everything they still need from the
     * other cells. If a part is missing, the screen turns red.
     */
    static constexpr u8 loader[] = {

        0x4C, 0x0F, 0xF8,     // entry:  JMP next
        0x78,                 // cold:   SEI
        0xD8,                 //         CLD
        0xA2, 0xFF,           //         LDX #$FF
        0x9A,                 //         TXS
        0xE8,                 //         INX
        0x8A,                 //         TXA
        0x95, 0x00,           // clear:  STA $00,X
        0xE8,                 //         INX
        0xD0, 0xFB,           //         BNE clear
        0xD8,                 // next:   CLD
        0xA2, 0xFF,           //         LDX #$FF
        0x9A,                 //         TXS
        0xA9, 0x00,           //         LDA #$00
        0xA2, 0x28,           //         LDX #$28
        0x95, 0x04,           // tia:    STA $04,X
        0xCA,                 //         DEX
        0x10, 0xFB,           //         BPL tia
        0xA2, 0x1C,           //         LDX #$1C
        0x95, 0x81,           // ram:    STA $81,X
        0xCA,                 //         DEX
        0x10, 0xFB,           //         BPL ram
        0xA6, 0xFA,           //         LDX $FA
        0xBD, 0x00, 0xF9,     //         LDA $F900,X
        0x30, 0x17,           //         BMI error
        0xA2, 0x05,           //         LDX #$05
        0xBD, 0x03, 0xFA,     // copy:   LDA $FA03,X
        0x95, 0xFA,           //         STA $FA,X
        0xCA,                 //         DEX
        0x10, 0xF8,           //         BPL copy
        0xAE, 0x02, 0xFA,     //         LDX $FA02
        0x86, 0x80,           //         STX $80
        0xA0, 0x00,           //         LDY #$00
        0xBD, 0x00, 0xF0,     //         LDA $F000,X
        0x4C, 0xFA, 0x00,     //         JMP $00FA
        0xA9, 0x02,           // error:  LDA #$02
        0x85, 0x02,           //         STA $02
        0x85, 0x00,           //         STA $00
        0x85, 0x02,           //         STA $02
        0x85, 0x02,           //         STA $02
        0x85, 0x02,           //         STA $02
        0xA9, 0x00,           //         LDA #$00
        0x85, 0x00,           //         STA $00
        0xA9, 0x44,           //         LDA #$44
        0x85, 0x09,           //         STA $09
        0xA2, 0x00,           //         LDX #$00
        0x85, 0x02,           // line:   STA $02
        0xCA,                 //         DEX
        0xD0, 0xFB,           //         BNE line
        0x85, 0x02,           //         STA $02
        0x85, 0x02,           //         STA $02
        0xF0, 0xDF,           //         BEQ error
    };
    static constexpr u16 resetVector = 0xF803;

    // The most recent load
    u8 startLo = 0;
    u8 startHi = 0;
    u8 startControl = 0;

    // Registers
    u8 data = 0;
    u8 control = 0;

    // Indicates that the data register is waiting to be written
    bool pending = false;

    // Number of address bus changes since the data register has been set
    isize changes = 0;

    // The most recent address
    u16 latest = 0;

    isize romSize(isize imageSize) const override
    {
        // Some images are a little too short
        return imageSize == rawSize ? rawSize : std::max(isize(1), (imageSize + loadSize / 2) / loadSize) * loadSize;
    }
    isize ramSize() const override { return 0x1800; }

    template <class T> void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << startLo
        << startHi
        << startControl
        << data
        << control
        << pending
        << changes
        << latest;
    }


    //
    // Loading
    //

    // Position of the tape (number of the next load)
    isize &tape() { return bank[2]; }

    // Copies the next load with the given number into RAM
    bool load(u8 nr)
    {
        if (rom.size == rawSize) return loadRaw();

        const auto count = rom.size / loadSize;

        for (isize i = 0; i < count; i++) {

            const auto index = (tape() + i) % count;
            const auto *pages = rom.ptr + index * loadSize;
            const auto *header = pages + headerOffset;

            if (header[5] != nr) continue;

            for (isize p = 0; p < std::min(isize(header[3]), isize(24)); p++) {

                const auto destination = header[0x10 + p];
                if ((destination & 3) == romBank) continue;

                const auto offset = (destination & 3) * 0x800 + ((destination >> 2) & 7) * 0x100;
                std::copy_n(pages + p * 0x100, 0x100, ram.ptr + offset);
            }

            startLo = header[0];
            startHi = header[1];
            startControl = header[2];
            tape() = (index + 1) % count;
            return true;
        }

        return false;
    }

    // Without a header, the program starts like on a normal cartridge
    bool loadRaw()
    {
        std::copy_n(rom.ptr, rawSize, ram.ptr);

        const bool usable = (rom[0x17FD] & 0x10) && rom[0x17FD] != 0xFF;
        startLo = usable ? rom[0x17FC] : 0x00;
        startHi = usable ? rom[0x17FD] : 0xF0;
        startControl = 0x0F;
        return true;
    }


    //
    // Accessing
    //

    void setControl(u8 value)
    {
        static constexpr u8 lower[8] = { 2, 0, 2, 0, 2, 1, 2, 1 };
        static constexpr u8 upper[8] = { 3, 3, 0, 2, 3, 3, 1, 2 };

        control = value;
        bank[0] = lower[(value >> 2) & 7];
        bank[1] = upper[(value >> 2) & 7];
    }

    bool writeEnabled() const { return control & 2; }
    bool loaderActive() const { return bank[1] == romBank && !(control & 1); }

    // Maps an address to a RAM cell (-1 if it belongs to the Rom)
    isize ramCell(u16 addr) const
    {
        const auto nr = addr & 0x800 ? bank[1] : bank[0];
        return nr == romBank ? -1 : nr * 0x800 + (addr & 0x7FF);
    }

    u8 readLoader(u16 addr) const
    {
        const auto offset = addr & 0x7FF;

        switch (offset) {

            case 0x202: return startControl;
            case 0x203: return 0xCD;
            case 0x204: return 0xF8;
            case 0x205: return 0xFF;
            case 0x206: return 0x4C;
            case 0x207: return startLo;
            case 0x208: return startHi;
            case 0x7FC: return LO_BYTE(resetVector);
            case 0x7FD: return HI_BYTE(resetVector);
            default:    return offset < isize(sizeof(loader)) ? loader[offset] : 0;
        }
    }

    // Updates the registers and the RAM. Read and write accesses are the same.
    void access(u16 addr)
    {
        addr &= 0x1FFF;

        if (addr == 0x1FF8) {

            setControl(data);
            pending = false;

        } else if ((addr & 0xF00) == 0 && !(pending && writeEnabled())) {

            data = LO_BYTE(addr);
            pending = true;
            changes = 0;
            latest = addr;

        } else if (pending && writeEnabled() && changes + (addr != latest) == 5) {

            if (auto cell = ramCell(addr); cell >= 0) ram[cell] = data;
            pending = false;
        }
    }

public:

    void operator << (SerChecker &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerCounter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerResetter &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerReader &worker) override { Cartridge::operator<<(worker); serialize(worker); }
    void operator << (SerWriter &worker) override { Cartridge::operator<<(worker); serialize(worker); }

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<SuperchargerCartridge>(*this); }

    void cloneState(const Cartridge &other) override
    {
        Cartridge::cloneState(other);

        auto &ar = dynamic_cast<const SuperchargerCartridge &>(other);
        startLo = ar.startLo;
        startHi = ar.startHi;
        startControl = ar.startControl;
        data = ar.data;
        control = ar.control;
        pending = ar.pending;
        changes = ar.changes;
        latest = ar.latest;
    }

    void reset() override
    {
        // The tape stays where it is
        const auto position = tape();
        Cartridge::reset();
        tape() = position;

        startLo = startHi = startControl = 0;
        data = 0;
        pending = false;
        changes = 0;
        latest = 0;
        setControl(0);
    }

    u8 peek(u16 addr, u8 bus) override
    {
        // Let the loader program copy the data
        if ((addr & 0xF00) == 0x900 && loaderActive()) return load(LO_BYTE(addr)) ? 0x00 : 0x80;

        // The banks are switched after the byte has been read
        const auto old = spy(addr);
        access(addr);
        return (addr & 0xFFF) == 0xFF8 ? old : spy(addr);
    }

    u8 spy(u16 addr) const override
    {
        const auto cell = ramCell(addr);
        return cell >= 0 ? ram[cell] : readLoader(addr);
    }

    void poke(u16 addr, u8 value) override { access(addr); }

    void snoop(u16 addr, u8 value, bool write) override
    {
        addr &= 0x1FFF;

        if (pending && addr != latest && ++changes > 5) pending = false;
        latest = addr;
    }
};

}
