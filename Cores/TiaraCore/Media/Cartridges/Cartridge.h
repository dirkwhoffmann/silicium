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

#include "Serializable.h"
#include "Carts/CartTypes.h"
#include "utl/storage/Buffer.h"
#include <memory>
#include <span>

namespace tiara {

using retro::vault::CartType;
using retro::vault::CartTypeEnum;

/* Base class of all cartridges
 *
 * A cartridge sees the lower 12 address lines and decides on its own what to
 * do with an access. Types with bank switching or additional hardware store
 * their state in a derived class and extend the functions for cloning and
 * serializing it.
 */
class Cartridge : public Serializable {

protected:

    // Rom contents, extended to the size the cartridge type requires
    utl::Buffer<u8> rom;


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

        worker << rom;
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
    virtual void cloneState(const Cartridge &other) { }


    //
    // Accessing
    //

protected:

    // Returns the Rom size of this cartridge type in bytes
    virtual isize romSize() const = 0;

public:

    virtual u8 peek(u16 addr) { return spy(addr); }
    virtual u8 spy(u16 addr) const = 0;
    virtual void poke(u16 addr, u8 value) { }
};

}
