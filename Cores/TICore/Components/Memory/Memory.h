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
#include "Heatmap.h"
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

        Opt::MEM_HEATMAP
    };

    friend class Heatmap;

    // Current configuration
    MemConfig config = { };

    // Access counters (not part of the emulation state, kept on the heap due to their size)
    std::unique_ptr<MemMetrics> stats = std::make_unique<MemMetrics>();

public:

    // Subcomponents
    MemoryDebugger debugger = MemoryDebugger(atari);

    // Visualizes the memory accesses (kept on the heap due to its size)
    std::unique_ptr<Heatmap> heatmap = std::make_unique<Heatmap>();


    //
    // Methods
    //

public:

    Memory(Atari &ref);

    Memory& operator= (const Memory& other) {

        CLONE(config)

        return *this;
    }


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

    const MemConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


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

    // Updates the heatmap at the end of each frame
    void endFrame();
};

}
