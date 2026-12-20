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

TIA::TIA(Atari &ref) : SubComponent(ref), xray(ref), beamTraps(ref)
{
    subComponents = std::vector<CoreComponent *> { &xray, &beamTraps };

    clearXRayTextures();
}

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

                    /* In score mode, the playfield is drawn in the color of a
                     * player and gets the priority of this player. The ball is
                     * not affected. PFP overrides the score mode.
                     *
                     * Adapted from Jigo2600 (see Tests/ThirdParty/Jigo2600/COPYING)
                     */
                    bool front = pfp && (pf || bl);
                    bool col0 = !front && (p0 || m0 || (score && !side && pf));
                    bool col1 = !front && (p1 || m1 || (score && side && pf));

                    colorTable[pfp][score][side][obj] =
                    col0 ? TIA_COLOR_P0 :
                    col1 ? TIA_COLOR_P1 :
                    pf || bl ? TIA_COLOR_PF :
                    TIA_COLOR_BK;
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

    for (auto &it : audio) it.reset();

    rdy = true;
    strobe = TIA_VOID;

    frameCycles = haltCycles = 0;
    wsyncHalt = 0.0;

    for (auto &tex : emuTex) { tex.clear(Texture::black, Texture::black); tex.nr = 0; }
    clearXRayTextures();
    activeBuffer = 0;

    updateInpt();
}

TIAMetrics
TIA::cacheMetrics() const
{
    return TIAMetrics { .wsyncHalt = wsyncHalt };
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
        for (isize i = 0; i < 2; i++) {

            result.poly4[i] = audio[i].getPoly4();
            result.poly5[i] = audio[i].getPoly5();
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
        os << hex(spy(reg));
        if (config.lockMask >> long(reg) & 1) os << " (Locked)";
        if (config.watchMask >> long(reg) & 1) os << " (Watched)";
        os << std::endl;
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
        case Opt::TIA_REG_LOCK:     return (i64)config.lockMask;
        case Opt::TIA_REG_WATCH:    return (i64)config.watchMask;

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

        case Opt::TIA_REG_LOCK:
        case Opt::TIA_REG_WATCH:

            if (value < 0 || value >= 1LL << (TIA_CXCLR + 1)) {
                throw CoreError(CoreError::OPT_INV_ARG, "0x0000...0x1FFFFFFFFFFF");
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
            pia.updatePB();
            msgQueue.put(Msg::VIDEO_FORMAT, value);
            return;

        case Opt::TIA_AUTO_DETECT:

            config.autoDetect = bool(value);
            return;

        case Opt::TIA_COLLISIONS:

            config.collMask = u16(value);
            return;

        case Opt::TIA_REG_LOCK:

            config.lockMask = u64(value);
            return;

        case Opt::TIA_REG_WATCH:

            config.watchMask = u64(value);
            return;

        default:
            fatalError;
    }
}

}
