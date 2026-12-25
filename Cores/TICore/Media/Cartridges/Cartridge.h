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

#include "Cloneable.h"
#include "utl/abilities/Serializable.h"
#include "Carts/CartTypes.h"
#include "utl/storage/Buffer.h"
#include <memory>
#include <span>

namespace tiara {

using retro::vault::CartType;
using retro::vault::CartTypeEnum;

/* Base class of all cartridges
 *
 * A cartridge is selected by address line A12 and decides on its own what to do
 * with an access. The Atari 2600 has no bank switching logic. If a cartridge
 * contains more than 4 KB, it watches the bus for certain addresses. These are
 * called hotspots. The cartridge port has no R/W line, so most hotspots react to
 * read and write accesses alike.
 *
 * For the same reason, cartridge RAM shows up in two areas: one for reading and
 * one for writing. Reading from the area for writing stores whatever is on the
 * data bus.
 */
class Cartridge : public Streamable {

protected:

    // Rom contents, extended to the size the cartridge type requires
    utl::Buffer<u8> rom;

    // Additional RAM (empty for most cartridge types)
    utl::Buffer<u8> ram;

    // Selected banks (the meaning depends on the cartridge type)
    isize bank[3] = { };

    /* Current CPU cycle and CPU frequency in Hz. Most cartridges don't care.
     * Those with a clock of their own use them to catch up (see setClock).
     */
    i64 cycle = 0;
    isize cpuFrequency = 1;


    //
    // Creating
    //

public:

    // Checks whether a cartridge type is supported
    static bool isSupported(CartType type);

    // Creates a cartridge without or with contents (nullptr if unsupported)
    static std::unique_ptr<Cartridge> make(CartType type);
    static std::unique_ptr<Cartridge> make(CartType type, std::span<const u8> image);

    virtual ~Cartridge() = default;


    //
    // Serializing
    //

private:

    template <class T> void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << rom
        << ram
        << bank;
    }

public:

    virtual void operator << (SerChecker &worker) { serialize(worker); }
    virtual void operator << (SerCounter &worker) { serialize(worker); }
    virtual void operator << (SerResetter &worker) { serialize(worker); }
    virtual void operator << (SerReader &worker) { serialize(worker); }
    virtual void operator << (SerWriter &worker) { serialize(worker); }


    //
    // Cloning
    //

public:

    // Creates an exact copy
    virtual std::unique_ptr<Cartridge> clone() const = 0;

    // Copies everything but the Rom from a cartridge with the same contents
    virtual void cloneState(const Cartridge &other)
    {
        ram = other.ram;
        CLONE_ARRAY(bank)
    }


    //
    // Accessing
    //

protected:

    // Returns the Rom size of this cartridge type in bytes
    virtual isize romSize(isize imageSize) const = 0;

    // Returns the number of bytes to skip at the beginning of an image
    virtual isize romOffset(isize imageSize) const { return 0; }

    // Returns the RAM size of this cartridge type in bytes
    virtual isize ramSize() const { return 0; }

    /* Returns the 4 KB bank that is selected when the console is switched on
     *
     * On a real cartridge, this is a matter of chance. Robust programs start in
     * each bank, others rely on a certain one. If there are two banks, most of
     * the latter expect the second one. If there are more, they expect the
     * first. Banks are skipped if their reset vector doesn't point into the
     * cartridge.
     */
    isize startBank() const;

    // Reads a byte from Rom
    u8 readRom(isize bankNr, isize bankSize, u16 addr) const
    {
        return rom[bankNr * bankSize + (addr & (bankSize - 1))];
    }

public:

    // Puts the cartridge in the state it has after switching on the console
    virtual void reset();

    // Returns the Rom contents
    const utl::Buffer<u8> &getRom() const { return rom; }

    // Returns the number of the selected bank (the first one if there are several)
    isize getBank() const { return bank[0]; }

    // Informs the cartridge about the current CPU cycle (called before each access)
    void setClock(i64 cycle, isize frequency) { this->cycle = cycle; cpuFrequency = frequency; }

    // Reads a byte. The second argument is the current value on the data bus
    virtual u8 peek(u16 addr, u8 bus) { return spy(addr); }
    virtual u8 spy(u16 addr) const = 0;
    virtual void poke(u16 addr, u8 value) { }

    /* Watches the bus. This function is called at the end of each access, even
     * if the cartridge was not selected (A12 = 0).
     */
    virtual void snoop(u16 addr, u8 value, bool write) { }
};

}
