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

#include "MemoryTypes.h"
#include "MemoryDebugger.h"
#include "SubComponent.h"

namespace tiara {

/* The address decoder of the console
 *
 * The CPU has 13 address lines. The topmost selects the cartridge. The other
 * half of the address space is shared by the TIA and the PIA, which show up
 * many times because most address lines are ignored.
 */
class Memory final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::Memory,
        .name           = "Memory",
        .description    = "Address decoder",
        .shell          = "memory"
    }};

    Options options = {

    };

public:

    // Subcomponents
    MemoryDebugger debugger = MemoryDebugger(atari);


    //
    // Methods
    //

public:

    Memory(Atari &ref);

    Memory& operator= (const Memory& other) { return *this; }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<MemInfo> info = utl::Backed<MemInfo>([this] { return cacheInfo(); });

    MemInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Accessing
    //

public:

    // Returns the component that responds to an address
    static constexpr MemType decode(u16 addr) {

        if ((addr & TIA_MASK) == TIA_MATCH) return MemType::TIA;
        if ((addr & RAM_MASK) == RAM_MATCH) return MemType::RAM;
        if ((addr & PIA_MASK) == PIA_MATCH) return MemType::PIA;

        return MemType::CART;
    }

    // Reads a value from memory
    u8 peek(u16 addr);

    // Reads a value from memory without side effects
    u8 spy(u16 addr) const { return spy(addr, decode(addr)); }
    u8 spy(u16 addr, MemType source) const;

    // Writes a value into memory
    void poke(u16 addr, u8 value);
};

}
