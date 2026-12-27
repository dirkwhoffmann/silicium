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

u8
TIA::spy(TIARegister reg) const
{
    auto setCX = [&](u8 val) { return u8((val & 0xC0) | (atari.dataBus & 0x3F)); };
    auto mask = [&]() { return cx & config.collMask; };
    auto strobed = [&]() { return u8(lastWrite == reg && lastWriteCycle == cpu.clock); };

    switch (reg) {

        case TIA_VSYNC:     return vsync ? 0x02 : 0x00;
        case TIA_VBLANK:    return vblank;
        case TIA_WSYNC:     return strobed();
        case TIA_RSYNC:     return strobed();
        case TIA_NUSIZ0:    return (u8)p0.getNUSIZ();
        case TIA_NUSIZ1:    return (u8)p1.getNUSIZ();
        case TIA_COLUP0:    return colu[TIA_COLOR_P0];
        case TIA_COLUP1:    return colu[TIA_COLOR_P1];
        case TIA_COLUPF:    return colu[TIA_COLOR_PF];
        case TIA_COLUBK:    return colu[TIA_COLOR_BK];
        case TIA_CTRLPF:    return ctrlpf;
        case TIA_REFP0:     return p0.getREFP();
        case TIA_REFP1:     return p1.getREFP();
        case TIA_PF0:       return pf.spyPF0();
        case TIA_PF1:       return pf.spyPF1();
        case TIA_PF2:       return pf.spyPF2();
        case TIA_RESP0:     return strobed();
        case TIA_RESP1:     return strobed();
        case TIA_RESM0:     return strobed();
        case TIA_RESM1:     return strobed();
        case TIA_RESBL:     return strobed();
        case TIA_AUDC0:     return audio[0].getAUDC();
        case TIA_AUDC1:     return audio[1].getAUDC();
        case TIA_AUDF0:     return audio[0].getAUDF();
        case TIA_AUDF1:     return audio[1].getAUDF();
        case TIA_AUDV0:     return audio[0].getAUDV();
        case TIA_AUDV1:     return audio[1].getAUDV();
        case TIA_GRP0:      return p0.getGRP();
        case TIA_GRP1:      return p1.getGRP();
        case TIA_ENAM0:     return m0.spyENAM();
        case TIA_ENAM1:     return m1.spyENAM();
        case TIA_ENABL:     return bl.spyENABL();
        case TIA_HMP0:      return p0ec.spyHM();
        case TIA_HMP1:      return p1ec.spyHM();
        case TIA_HMM0:      return m0ec.spyHM();
        case TIA_HMM1:      return m1ec.spyHM();
        case TIA_HMBL:      return blec.spyHM();
        case TIA_VDELP0:    return p0.getVDELP();
        case TIA_VDELP1:    return p1.getVDELP();
        case TIA_VDELBL:    return bl.spyVDELBL();
        case TIA_RESMP0:    return m0.spyRESMP();
        case TIA_RESMP1:    return m1.spyRESMP();
        case TIA_HMOVE:     return strobed();
        case TIA_HMCLR:     return strobed();
        case TIA_CXCLR:     return strobed();

        case TIA_CXM0P:     return setCX(u8(mask() << 6));
        case TIA_CXM1P:     return setCX(u8(mask() << 4));
        case TIA_CXP0FB:    return setCX(u8(mask() << 2));
        case TIA_CXP1FB:    return setCX(u8(mask() << 0));
        case TIA_CXM0FB:    return setCX(u8(mask() >> 2));
        case TIA_CXM1FB:    return setCX(u8(mask() >> 4));
        case TIA_CXBLPF:    return setCX(u8(mask() >> 6));
        case TIA_CXPPMM:    return setCX(u8(mask() >> 8));
        case TIA_INPT0:     return inpt[0] | (atari.dataBus & 0x3F);
        case TIA_INPT1:     return inpt[1] | (atari.dataBus & 0x3F);
        case TIA_INPT2:     return inpt[2] | (atari.dataBus & 0x3F);
        case TIA_INPT3:     return inpt[3] | (atari.dataBus & 0x3F);
        case TIA_INPT4:     return inpt[4] | (atari.dataBus & 0x3F);
        case TIA_INPT5:     return inpt[5] | (atari.dataBus & 0x3F);

        default:

            logmsg(LOG_TIA_REG, "Ignoring READ from TIA register %lx (%s)\n", long(reg), TIARegisterEnum::key(reg));

            return atari.dataBus & 0x3F;
    }
}

void
TIA::poke(TIARegister reg, u8 val)
{
    logmsg(LOG_TIA_REG, "%s = %02X\n", TIARegisterEnum::key(reg), val);

    if (config.lockMask >> long(reg) & 1) [[unlikely]] return;

    dataBus = val;
    xray.reg = reg;
    lastWrite = reg;
    lastWriteCycle = cpu.clock;

    switch (reg) {

        case TIA_VSYNC:

            vsedge = RISING_EDGE(vsync, val & 0x02);
            vsync = val & 0x02;
            break;

        case TIA_VBLANK:    strobe = reg; break;
        case TIA_WSYNC:     strobe = reg; break;
        case TIA_RSYNC:     strobe = reg; break;
        case TIA_NUSIZ0:    strobe = reg; break;
        case TIA_NUSIZ1:    strobe = reg; break;

        case TIA_COLUP0:    colu[TIA_COLOR_P0] = val & 0b11111110; break;
        case TIA_COLUP1:    colu[TIA_COLOR_P1] = val & 0b11111110; break;
        case TIA_COLUPF:    colu[TIA_COLOR_PF] = val & 0b11111110; break;
        case TIA_COLUBK:    colu[TIA_COLOR_BK] = val & 0b11111110; break;

        case TIA_CTRLPF:

            ctrlpf = val & 0b00110111;
            pf.setREF(val & 0b00000001);
            bl.pokeCTLRPF(val);
            break;

        case TIA_REFP0:     p0.pokeREFP(val); break;
        case TIA_REFP1:     p1.pokeREFP(val); break;
        case TIA_PF0:       pf.setPF0(val); break;
        case TIA_PF1:       pf.setPF1(val); break;
        case TIA_PF2:       pf.setPF2(val); break;
        case TIA_RESP0:     strobe = reg; break;
        case TIA_RESP1:     strobe = reg; break;
        case TIA_RESM0:     strobe = reg; break;
        case TIA_RESM1:     strobe = reg; break;
        case TIA_RESBL:     strobe = reg; break;

        case TIA_AUDC0:     audio[0].setAUDC(val); break;
        case TIA_AUDC1:     audio[1].setAUDC(val); break;
        case TIA_AUDF0:     audio[0].setAUDF(val); break;
        case TIA_AUDF1:     audio[1].setAUDF(val); break;
        case TIA_AUDV0:     audio[0].setAUDV(val); break;
        case TIA_AUDV1:     audio[1].setAUDV(val); break;

        case TIA_GRP0:      strobe = reg; break;
        case TIA_GRP1:      strobe = reg; break;
        case TIA_ENAM0:     m0.pokeENAM(val); break;
        case TIA_ENAM1:     m1.pokeENAM(val); break;
        case TIA_ENABL:     bl.pokeENABL(val); break;
        case TIA_HMP0:      strobe = reg; break;
        case TIA_HMP1:      strobe = reg; break;
        case TIA_HMM0:      strobe = reg; break;
        case TIA_HMM1:      strobe = reg; break;
        case TIA_HMBL:      strobe = reg; break;
        case TIA_VDELP0:    p0.pokeVDELP(val); break;
        case TIA_VDELP1:    p1.pokeVDELP(val); break;
        case TIA_VDELBL:    bl.pokeVDELBL(val); break;
        case TIA_RESMP0:    m0.pokeRESMP(val); break;
        case TIA_RESMP1:    m1.pokeRESMP(val); break;
        case TIA_HMOVE:     strobe = reg; break;

        case TIA_HMCLR:

            blec.setHM(0);
            p0ec.setHM(0);
            p1ec.setHM(0);
            m0ec.setHM(0);
            m1ec.setHM(0);
            break;

        case TIA_CXCLR:

            cx = 0;
            break;

        case TIA_CXM0P:
        case TIA_CXM1P:
        case TIA_CXP0FB:
        case TIA_CXP1FB:
        case TIA_CXM0FB:
        case TIA_CXM1FB:
        case TIA_CXBLPF:
        case TIA_CXPPMM:
        case TIA_INPT0:
        case TIA_INPT1:
        case TIA_INPT2:
        case TIA_INPT3:
        case TIA_INPT4:
        case TIA_INPT5:

            logmsg(LOG_XFILES, "Write to read-only TIA register %s\n", TIARegisterEnum::key(reg));
            break;

        default:
            logmsg(LOG_XFILES, "Write to unmapped TIA register %s\n", TIARegisterEnum::key(reg));
            break;
    }
}

void
TIA::updateInpt()
{
    // In latched mode, a pressed button is seen until the latch is turned off
    bool latched = vblank & 0x40;

    inpt[4] = (latched ? inpt[4] : 0x80) & port1.getTiaBits();
    inpt[5] = (latched ? inpt[5] : 0x80) & port2.getTiaBits();
}

void
TIA::updatePots()
{
    /* Each input is connected to a capacitor. The game discharges all of them
     * by setting the highest bit in VBLANK. After clearing this bit, they are
     * charged via the paddles. The game counts the lines until the input is seen
     * as 1.
     */
    for (isize i = 0; i < 4; i++) {

        auto rate = (i < 2 ? port1 : port2).getPotRate(i & 1);

        charge[i] = (vblank & 0x80) ? 0 : std::clamp(charge[i] + rate, 0, POT_CHARGED);
        inpt[i] = charge[i] == POT_CHARGED ? 0x80 : 0x00;
    }
}

const Texture &
TIA::getStableBuffer(isize offset) const
{
    assert(offset <= 0 && offset > 1 - NUM_TEXTURES);

    return emuTex[(activeBuffer + offset - 1 + NUM_TEXTURES) % NUM_TEXTURES];
}

const Texture &
TIA::getStableXRayBuffer(isize offset) const
{
    assert(offset <= 0 && offset > 1 - NUM_TEXTURES);

    return xrayTex[(activeBuffer + offset - 1 + NUM_TEXTURES) % NUM_TEXTURES];
}

void
TIA::clearXRayTextures()
{
    for (auto &tex : xrayTex) { tex.clear(Texture::black, Texture::black); tex.nr = 0; }
}

void
TIA::execute()
{
    // Count the cycles in which WSYNC has held the CPU's RDY line low
    frameCycles++;
    if (!rdy) haltCycles++;

    executeColorClock(0);
    executeColorClock(1);

    strobe = TIA_VOID;

    executeColorClock(2);

    xray.reg = TIA_VOID;

    audioPort.execute(audio[0].get(), audio[1].get());

    // VSYNC logic
    if (vsedge) atari.endFrame();
}

void
TIA::executeColorClock(isize cycle)
{
    hc.execute(true, strobe == TIA_RSYNC);

    if (hc.phi1()) {
        execute <1, 0> (cycle);
    } else if (hc.phi2()) {
        execute <0, 1> (cycle);
    } else {
        execute <0, 0> (cycle);
    }
}

template <bool phi1, bool phi2> alwaysinline void
TIA::execute(isize cycle)
{
    //
    // SHB logic (Start HBlank)
    //

    bool shb = hc.res;

    if constexpr (phi2) if (shb) {

        // Fill up the line if it was cut short by RSYNC
        bool jump = x < Texture::width;
        for (; x < Texture::width; x++) {
            emuTex[activeBuffer].pixels.ptr[y * Texture::width + x] = Texture::black;
        }

        x = 0;
        y++;

        // Force a VSYNC event if the texture end has been reached
        if (y == Texture::height) {

            logmsg(LOG_TIA, "Emergency VSYNC\n");
            y = 0;
            vsedge = true;
            jump = true;
        }

        // The beam did not move to the expected position
        if (jump) [[unlikely]] beamTraps.update(cycle);
    }


    //
    // HM logic (Horizontal Motion)
    //
    //             ---             ---             ---
    //     Phi2   | 1 | 0   0   0 | 1 | 0   0   0 | 1 | 0   0   0
    //                 -----------     -----------    ------------
    //             ---------------
    //     SEC    | 1   1   1   1 | 0   0   0   0   0   0   0   0
    //                             -------------------------------
    //
    //     HMC     <0> <0> <0> <0> <1> <1> <1> <1> <2> <2> <2> <2>
    //
    //                             ... <15> <15> <15> <15> <0> <0> <0> <0> ...

    if constexpr (phi2) if (hmc > 0 || sec.get()) hmc = (hmc + 1) & 0xF;


    //
    // Extra-clocking logic
    //

    sec.execute <phi1, phi2> (strobe == TIA_HMOVE);

    if (sec.get()) {

        // Latch the SEC signal
        secl = true;

        // Emulate the extra-clocking logic
        blec.execute <phi1, phi2> (true, hmc);
        m0ec.execute <phi1, phi2> (true, hmc);
        m1ec.execute <phi1, phi2> (true, hmc);
        p0ec.execute <phi1, phi2> (true, hmc);
        p1ec.execute <phi1, phi2> (true, hmc);

    } else {

        // Reset the SEC latch at the beginning of the horizontal blank area
        secl &= !shb;

        // Emulate the extra-clocking logic
        blec.execute <phi1, phi2> (false, hmc);
        m0ec.execute <phi1, phi2> (false, hmc);
        m1ec.execute <phi1, phi2> (false, hmc);
        p0ec.execute <phi1, phi2> (false, hmc);
        p1ec.execute <phi1, phi2> (false, hmc);
    }


    //
    // HB logic (Horizontal Blank)
    //

    hb.execute(phi1, phi2, hc.current == (secl ? 18 : 16), shb);
    auto motck = hb.get();


    //
    // RDY logic
    //

    // The start of a new line has priority over WSYNC
    if (bool value = shb || (rdy && strobe != TIA_WSYNC); value != rdy) {

        rdy = value;
        rdy ? cpu.releaseRdyLine(1) : cpu.pullDownRdyLine(1);
    }


    //
    // Paddles and sound
    //

    if (phi2) {

        if (hc.current == 0) updatePots();

        if (hc.current == 9 || hc.current == 37) {

            audio[0].execute();
            audio[1].execute();
            audioPort.tick(audio[0].get(), audio[1].get());
        }
    }


    //
    // Playfield logic
    //

    pf.execute <phi1, phi2> (hc.current);


    //
    // TIA objects (extra cycles)
    //

    auto blecEnabled = phi1 && blec.enabled();
    auto m0ecEnabled = phi1 && m0ec.enabled();
    auto m1ecEnabled = phi1 && m1ec.enabled();
    auto p0ecEnabled = phi1 && p0ec.enabled();
    auto p1ecEnabled = phi1 && p1ec.enabled();

    if (blecEnabled) bl.execute(true, strobe == TIA_RESBL);
    if (m0ecEnabled) m0.execute(true, strobe == TIA_RESM0, p0);
    if (m1ecEnabled) m1.execute(true, strobe == TIA_RESM1, p1);
    if (p0ecEnabled) p0.execute(true, strobe == TIA_RESP0);
    if (p1ecEnabled) p1.execute(true, strobe == TIA_RESP1);


    //
    // Drawing and collision detection
    //

    assert(y < Texture::height);

    auto texel = Texture::black;
    isize index = 0;
    auto color = TIA_COLOR_BK;

    if (!(vblank & 0x02)) {

        index =
        (pf.get() ? (1 << TIA_PF) : 0) |
        (bl.get() ? (1 << TIA_BL) : 0) |
        (m0.get() ? (1 << TIA_M0) : 0) |
        (m1.get() ? (1 << TIA_M1) : 0) |
        (p0.get() ? (1 << TIA_P0) : 0) |
        (p1.get() ? (1 << TIA_P1) : 0) ;

        cx |= collisionTable[index];

        if (hb.get()) {

            bool score = GET_BIT(ctrlpf, 1);
            bool pfp = GET_BIT(ctrlpf, 2);

            color = colorTable[pfp][score][x >= 148][index];
            texel = monitor.getColor(colu[color] >> 1);
        }
    }

    // Strobing RSYNC at the end of a line makes it a little longer
    if (x < Texture::width) {

        emuTex[activeBuffer].pixels.ptr[y * Texture::width + x] = texel;
        if (xray.isActive()) xray.record(xray.capture(index, color));
    }
    if (logicAnalyzer.isConnected()) logicAnalyzer.record(xray.capture(index, color));


    //
    // TIA objects (normal cycles)
    //

    blecEnabled = phi1 && blec.enabled();
    m0ecEnabled = phi1 && m0ec.enabled();
    m1ecEnabled = phi1 && m1ec.enabled();
    p0ecEnabled = phi1 && p0ec.enabled();
    p1ecEnabled = phi1 && p1ec.enabled();

    bl.execute(motck && !blecEnabled, strobe == TIA_RESBL);
    m0.execute(motck && !m0ecEnabled, strobe == TIA_RESM0, p0);
    m1.execute(motck && !m1ecEnabled, strobe == TIA_RESM1, p1);
    p0.execute(motck && !p0ecEnabled, strobe == TIA_RESP0);
    p1.execute(motck && !p1ecEnabled, strobe == TIA_RESP1);


    //
    // Strobes
    //

    if (cycle == 0) {

        switch (strobe) {

            case TIA_VBLANK:

                vblank = atari.dataBus & 0b11000010;
                updateInpt();
                break;

            case TIA_NUSIZ0:    p0.pokeNUSIZ(dataBus); m0.pokeNUSIZ(dataBus); break;
            case TIA_NUSIZ1:    p1.pokeNUSIZ(dataBus); m1.pokeNUSIZ(dataBus); break;
            case TIA_GRP0:      p0.pokeGRP(dataBus); p1.vshift(); break;
            case TIA_GRP1:      p1.pokeGRP(dataBus); p0.vshift(); bl.vshift(); break;
            case TIA_HMP0:      p0ec.setHM(dataBus); break;
            case TIA_HMP1:      p1ec.setHM(dataBus); break;
            case TIA_HMM0:      m0ec.setHM(dataBus); break;
            case TIA_HMM1:      m1ec.setHM(dataBus); break;
            case TIA_HMBL:      blec.setHM(dataBus); break;

            default:

                break;
        }
    }


    //
    // Beam position
    //

    x++;
}

void
TIA::endFrame()
{
    // Evaluate the statistics of the finished frame
    wsyncHalt = frameCycles ? double(haltCycles) / double(frameCycles) : 0.0;
    frameCycles = haltCycles = 0;

    // Auto-detect the chip revision if requested
    if (config.autoDetect) {

        if (auto revision = videoPort.predict(); revision != config.revision) {

            logmsg(LOG_TIA, "Switching to %s\n", TIARevisionEnum::key(revision));
            setOption(Opt::TIA_REVISION, i64(revision));
        }
    }

    // Finish the X-Ray texture
    if (xray.isActive()) {
        xray.endFrame(getWorkingBuffer().pixels.ptr, xrayTex[activeBuffer].pixels.ptr);
    }
    xrayTex[activeBuffer].nr = atari.frame;

    // Switch texture buffers
    videoPort.buffersWillSwap();
    getWorkingBuffer().nr = atari.frame;
    activeBuffer = (activeBuffer + 1) % NUM_TEXTURES;

    // Start a new frame. The buffer may still show an old one. The lines that are
    // not drawn by the game stay black.
    getWorkingBuffer().clear(Texture::black, Texture::black);
    y = 0;
    vsedge = false;
    beamTraps.update();
}

}
