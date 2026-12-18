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
#include "Player.h"

namespace tiara {

class Missile final : public Serializable {

    DualPhaseCounter<39> counter;
    isize siz = 0;
    bool ena = false;
    bool resmp = false;
    DualPhaseDelay<bool> start1;
    DualPhaseDelay<bool> start2;

public:

    Missile& operator= (const Missile& other) {

        CLONE(counter);
        CLONE(siz);
        CLONE(ena);
        CLONE(resmp);
        CLONE(start1);
        CLONE(start2);

        return *this;
    }

    template <class W>
    void operator<<(W& worker)
    {
        worker

        << counter
        << siz
        << ena
        << resmp
        << start1
        << start2;

    }

    u8 spyNUSIZ() const { return (u8)siz; }
    u8 spyENAM() const { return ena ? 0x02 : 0x00; }
    u8 spyRESMP() const { return resmp ? 0x02 : 0x00; }

    void pokeNUSIZ(u8 val) { siz = (val >> 4) & 0x03; }
    void pokeENAM(u8 val) { ena = val & 0x02; }
    void pokeRESMP(u8 val) { resmp = val & 0x02; }

    bool get() const;

    void execute(bool clk, bool rst, const Player &player);
};

inline bool
Missile::get() const
{
    if (ena && !resmp) {

        if (start1.get()) {
            return (siz >= 2) || ((siz >= 1) & (counter.phase >= 2)) || (counter.phase == 2);
        } else if (start2.get()) {
            return (siz == 3);
        }
    }
    return false;
}

inline void
Missile::execute(bool clk, bool rst, const Player &player)
{
    counter.execute(clk, rst || (resmp && player.getRESMP()));
    auto phi1 = counter.phi1();
    auto phi2 = counter.phi2();
    auto curr = counter.current;

    isize nusiz = player.getNUSIZ();

    start1.execute(phi1, phi2, ((curr == 39)) ||
                 ((curr == 3) && (nusiz == 1 || nusiz == 3)) ||
                 ((curr == 7) && (nusiz == 2 || nusiz == 3 || nusiz == 6)) ||
                 ((curr == 15) && (nusiz == 4 || nusiz == 6)));
    start2.execute(phi1, phi2, start1.get());
}

}
