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

#include "tiaraconfig.h"
#include "TIA.h"
#include "Atari.h"

namespace tiara {

void
TIA::_initialize()
{
    for (isize obj = 0; obj < 64; obj++) {

        bool pf = obj & (1 << TIA_PF);
        bool bl = obj & (1 << TIA_BL);
        bool m0 = obj & (1 << TIA_M0);
        bool m1 = obj & (1 << TIA_M1);
        bool p0 = obj & (1 << TIA_P0);
        bool p1 = obj & (1 << TIA_P1);

        u32 collision =
        (m0 && p0) << 0  | // CXM0P
        (m0 && p1) << 1  | //
        (m1 && p1) << 2  | // CXM1P
        (m1 && p0) << 3  | //
        (p0 && bl) << 4  | // CXP0FB
        (p0 && pf) << 5  | //
        (p1 && bl) << 6  | // CXP1FB
        (p1 && pf) << 7  | //
        (m0 && bl) << 8  | // CXM0FB
        (m0 && pf) << 9  | //
        (m1 && bl) << 10 | // CXM1FB
        (m1 && pf) << 11 | //
        // unused          // CXBLPF
        (bl && pf) << 13 | //
        (m0 && m1) << 14 | // CXPPMM
        (p0 && p1) << 15 ; //

        collisionTable[obj] = collision;

        for (isize pfp = 0; pfp < 2; pfp++) {
            for (isize score = 0; score < 2; score++) {
                for (isize side = 0; side < 2; side++) {

                    TIAColor pfcolor =
                    score ? (side ? TIA_COLOR_P1 : TIA_COLOR_P0) : TIA_COLOR_PF;

                    if (pfp) {

                        colorTable[pfp][score][side][obj] =
                        pf || bl ? pfcolor :        // Highest Priority PF, BL
                        p0 || m0 ? TIA_COLOR_P0 :   // Second Highest P0, M0
                        p1 || m1 ? TIA_COLOR_P1 :   // Third Highest P1, M1
                        TIA_COLOR_BK;               // Lowest Priority BK

                    } else {

                        colorTable[pfp][score][side][obj] =
                        p0 || m0 ? TIA_COLOR_P0 :   // Highest Priority P0, M0
                        p1 || m1 ? TIA_COLOR_P1 :   // Second Highest P1, M1
                        pf || bl ? pfcolor  :       // Third Highest PF, BL
                        TIA_COLOR_BK;               // Lowest Priority BK

                    }
                }
            }
        }
    }
}

void
TIA::_didReset(bool hard)
{
    if (!hard) return;

    // The first line starts right away
    hc.phase = 1;
    hc.current = 56;
    hc.res = true;

    rdy = true;
    strobe = TIA_VOID;

    for (auto &tex : emuTex) { tex.clear(); tex.nr = 0; }
    activeBuffer = 0;

    updateInpt();
}

TIAInfo
TIA::cacheInfo() const
{
    TIAInfo result = { };

    {   SYNCHRONIZED

        result.posx = x;
        result.posy = y;

        for (isize i = 0; i < 64; i++) {
            result.regs[i] = spy(TIARegister(i));
        }
    }

    return result;
}

void
TIA::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    auto dumpReg = [&](TIARegister reg) {

        std::stringstream ss;
        ss << TIARegisterEnum::key(reg) << " (0x" << std::hex << long(reg) << ")";
        os << tab(ss.str());
        os << hex(spy(reg)) << std::endl;
    };

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        os << tab("Beam position");
        os << "(" << dec(y) << "," << dec(x) << ")" << std::endl;
        os << tab("Horizontal counter");
        os << dec(hc.current) << " (Phase " << dec(hc.phase) << ")" << std::endl;
        os << tab("Vertical sync");
        os << bol(vsync) << std::endl;
        os << tab("Vertical blank");
        os << bol(vblank & 0x02) << std::endl;
        os << tab("Ready line");
        os << bol(rdy) << std::endl;
    }

    if (category == Category::Registers) {

        os << "Writable registers:" << std::endl << std::endl;
        for (isize i = TIA_VSYNC; i <= TIA_CXCLR; i++) { dumpReg(TIARegister(i)); }
        os << std::endl;
        os << "Readable registers:" << std::endl << std::endl;
        for (isize i = TIA_CXM0P; i <= TIA_INPT5; i++) { dumpReg(TIARegister(i)); }
    }
}

i64
TIA::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::TIA_REVISION:     return (i64)config.revision;
        case Opt::TIA_AUTO_DETECT:  return (i64)config.autoDetect;
        case Opt::TIA_COLLISIONS:   return (i64)config.collMask;

        default:
            fatalError;
    }
}

void
TIA::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::TIA_REVISION:

            if (!TIARevisionEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, TIARevisionEnum::keyList());
            }
            return;

        case Opt::TIA_AUTO_DETECT:

            return;

        case Opt::TIA_COLLISIONS:

            if (value < 0 || value > 0xFFFF) {
                throw CoreError(CoreError::OPT_INV_ARG, "0x0000...0xFFFF");
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
TIA::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::TIA_REVISION:

            config.revision = TIARevision(value);
            monitor.updateColors();
            msgQueue.put(Msg::VIDEO_FORMAT, value);
            return;

        case Opt::TIA_AUTO_DETECT:

            config.autoDetect = bool(value);
            return;

        case Opt::TIA_COLLISIONS:

            config.collMask = u16(value);
            return;

        default:
            fatalError;
    }
}

}
