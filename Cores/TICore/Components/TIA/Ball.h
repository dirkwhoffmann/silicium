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

class Ball final : public Serializable {

    DualPhaseCounter<39> counter {};
    DualPhaseDelay<bool> start2 {};
    bool blen[2] {};
    isize blsiz = 0;
    bool blvd = false;

public:

    Ball& operator= (const Ball& other) {

        CLONE(counter);
        CLONE(start2);
        CLONE_ARRAY(blen);
        CLONE(blsiz);
        CLONE(blvd);

        return *this;
    }

    template <class W>
    void operator<<(W& worker)
    {
        worker

        << counter
        << start2
        << blen
        << blsiz
        << blvd;

    }

    u8 spyENABL() const { return blen[0] ? 0x02 : 0x00; }
    u8 spyVDELBL() const { return blvd ? 0x01 : 0x00; }

    void pokeENABL(u8 val) { blen[0] = val & 0x02; }
    void pokeVDELBL(u8 val) { blvd = val & 0x01; }
    void pokeCTLRPF(u8 val) { blsiz = val >> 4 & 0x03; }
    void vshift() { blen[1] = blen[0]; }

    bool get() const;

    void execute(bool clk, bool rst);
};

inline bool
Ball::get() const
{
    // Adapted from Jigo2600 (see Tests/ThirdParty/Jigo2600/COPYING)
    if (blen[blvd]) {

        auto start1 = counter.res;

        if (start1) {
            return (blsiz >= 2) || ((blsiz >= 1) && (counter.phase >= 2)) || (counter.phase == 2);
        } else if (start2.get()) {
            return blsiz == 3;
        }
    }
    return false;
}

inline void
Ball::execute(bool clk, bool rst)
{
    counter.execute(clk, rst);
    auto start1 = counter.res;
    start2.execute(counter.phi1(), counter.phi2(), start1);
}

}
