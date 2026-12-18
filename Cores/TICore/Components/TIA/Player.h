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

class Player final : public Serializable {

    DualPhaseCounter<39> counter {};
    DualPhaseDelay<isize> start {};
    u8 grp[2] {};
    isize sc = 0;
    isize nusiz = 0;
    bool vdelp = false;
    bool ena = false;
    bool refp = false;

public:

    Player& operator= (const Player& other) {

        CLONE(counter);
        CLONE(start);
        CLONE_ARRAY(grp);
        CLONE(sc);
        CLONE(nusiz);
        CLONE(vdelp);
        CLONE(ena);
        CLONE(refp);

        return *this;
    }

    template <class W>
    void operator<<(W& worker)
    {
        worker

        << counter
        << start
        << grp
        << sc
        << nusiz
        << vdelp
        << ena
        << refp;

    }

    void pokeNUSIZ(u8 val) { nusiz = val & 0x7; }
    void pokeGRP(u8 val) { grp[0] = val; }
    void pokeVDELP(u8 val) { vdelp = val & 0x1; }
    void pokeREFP(u8 val) { refp = val & 0x8; }
    void vshift() { grp[1] = grp[0]; }

    isize getNUSIZ() const { return nusiz; }
    u8 getGRP() const { return grp[0]; }
    u8 getVDELP() const { return vdelp; }
    u8 getREFP() const { return refp ? 0x08 : 0x00; }
    bool getRESMP() const { return ena && (sc == 1) && (start.get() == 1); }

    bool get() const;

    void execute(bool clk, bool rst);
};

inline void
Player::execute(bool clk, bool rst)
{
    auto phi1 = counter.phi1();
    auto phi2 = counter.phi2();

    if (clk) {

        if (ena) {

            if (sc < 8) {
                sc++;
            } else if (start.get()) {
                sc = 0;
            }
        }
        if (nusiz == 5) {
            ena = (phi1 || phi2);
        } else if (nusiz == 7) {
            ena = phi2;
        } else {
            ena = true;
        }
    }

    counter.execute(clk, rst);
    phi1 = counter.phi1();
    phi2 = counter.phi2();

    auto current = counter.current;

    start.execute(phi1, phi2, (current == 39)
                  ? 1
                  : 2 * (((current == 3) && (nusiz == 1 || nusiz == 3)) ||
                         ((current == 7) &&
                          (nusiz == 2 || nusiz == 3 || nusiz == 6)) ||
                         ((current == 15) && (nusiz == 4 || nusiz == 6))));
}

inline bool
Player::get() const
{
    return sc < 8 ? GET_BIT(grp[vdelp], refp ? sc : 7 - sc) : false;
}

}
