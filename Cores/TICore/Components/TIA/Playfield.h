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

#include "TIAComponents.h"
#include "TIATypes.h"

namespace tiara {

class Playfield final : public Serializable {

    // The 20-bit playfield register
    u32 playfield = 0;

    // PF line (playfield serial graphics output)
    DualPhaseDelay<bool> pf{};

    // REF bit (reflect playfield bit in CTRLPF)
    bool ref = false;

    // Bit selection masks
    u32 fwdMask = 0;
    u32 bwdMask = 0;

    // Register PF1 is shifted out in reverse order
    static constexpr u8 reversed(u8 value)
    {
        u8 result = 0;
        for (isize i = 0; i < 8; i++) if (value & (1 << i)) result |= u8(0x80 >> i);
        return result;
    }

public:

    Playfield& operator= (const Playfield& other) {

        CLONE(playfield);
        CLONE(pf);
        CLONE(ref);
        CLONE(fwdMask);
        CLONE(bwdMask);

        return *this;
    }

    template <class W>
    void operator<<(W& worker)
    {
        worker

        << playfield
        << pf
        << ref
        << fwdMask
        << bwdMask;

    }

public:

    u8 spyPF0() const;
    u8 spyPF1() const;
    u8 spyPF2() const;

    void setPF0(u8 val);
    void setPF1(u8 val);
    void setPF2(u8 val);

    void setREF(bool val) { ref = val; }
    bool get() const;

    template <bool phi1, bool phi2> void execute(isize curr)
    {
        // Shift bit selection masks
        if (phi2) { fwdMask <<= 1; bwdMask >>= 1; }

        // Reset masks at the proper horizontal positions
        if (curr == 16) { fwdMask = 0x00001; }
        if (curr == 36) { ref ? (bwdMask = 0x80000) : (fwdMask = 0x00001); }

        // Feed the dual-phase latch
        pf.execute(phi1, phi2, playfield & (fwdMask | bwdMask));
    }
};

inline u8
Playfield::spyPF0() const
{
    // 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- xx xx xx xx

    return (u8)((playfield & 0x000F) << 4);
}

inline u8
Playfield::spyPF1() const
{
    // 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // -- -- -- -- -- -- -- -- xx xx xx xx xx xx xx xx -- -- -- --
    //                               (reversed)

    return reversed(u8(playfield >> 4 & 0xFF));
}

inline u8
Playfield::spyPF2() const
{
    // 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // xx xx xx xx xx xx xx xx -- -- -- -- -- -- -- -- -- -- -- --

    return (u8)(playfield >> 12 & 0xFF);
}

inline void
Playfield::setPF0(u8 val)
{
    // 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- xx xx xx xx

    u32 bits = u32(val) >> 4;
    playfield = (playfield & 0xFFFF0) | bits;
}

inline void
Playfield::setPF1(u8 val) {

    // 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // -- -- -- -- -- -- -- -- xx xx xx xx xx xx xx xx -- -- -- --
    //                               (reversed)

    u32 bits = u32(reversed(val)) << 4;
    playfield = (playfield & 0xFF00F) | bits;
}

inline void
Playfield::setPF2(u8 val) {

    // 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // xx xx xx xx xx xx xx xx -- -- -- -- -- -- -- -- -- -- -- --

    u32 bits = u32(val) << 12;
    playfield = (playfield & 0x00FFF) | bits;
}

inline bool
Playfield::get() const
{
    return pf.get();
}

}
