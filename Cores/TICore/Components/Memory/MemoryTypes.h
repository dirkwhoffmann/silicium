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

#include "BasicTypes.h"

namespace tiara {

//
// Constants
//

constexpr u16 TIA_MASK   = 0b0001'0000'1000'0000;
constexpr u16 TIA_MATCH  = 0b0000'0000'0000'0000;

constexpr u16 RAM_MASK   = 0b0001'0010'1000'0000;
constexpr u16 RAM_MATCH  = 0b0000'0000'1000'0000;

constexpr u16 PIA_MASK   = 0b0001'0010'1000'0000;
constexpr u16 PIA_MATCH  = 0b0000'0010'1000'0000;

constexpr u16 CART_MASK  = 0b0001'0000'0000'0000;
constexpr u16 CART_MATCH = 0b0001'0000'0000'0000;


//
// Enumerations
//

/// Memory type
enum class MemType : long
{
    NONE,         ///< Unmapped
    TIA,          ///< Television Interface Adaptor
    PIA,          ///< Peripheral Interface Adapter (registers)
    RAM,          ///< Peripheral Interface Adapter (RAM)
    CART          ///< Cartridge
};

struct MemTypeEnum : utl::Reflectable<MemTypeEnum, MemType> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(MemType::CART);

    static const char *_key(MemType value)
    {
        switch (value) {

            case MemType::NONE:    return "NONE";
            case MemType::TIA:     return "TIA";
            case MemType::PIA:     return "PIA";
            case MemType::RAM:     return "RAM";
            case MemType::CART:    return "CART";
        }
        return "???";
    }

    static const char *help(MemType value)
    {
        return "";
    }
};


//
// Structures
//

/// State of the memory
typedef struct
{
    /// Component that is accessed in each 128 byte segment of the address space
    MemType source[64];
}
MemInfo;

/// Configuration of the memory
typedef struct
{
    bool heatmap;                           ///< Count the memory accesses for the heatmap
}
MemConfig;

/// Access counters (recorded if the heatmap is enabled)
typedef struct
{
    isize reads[65536];
    isize writes[65536];
}
MemMetrics;

}
