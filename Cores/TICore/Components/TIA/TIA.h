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
#include "AudioChannel.h"
#include "ControlPortTypes.h"
#include "AtariTypes.h"
#include "SubComponent.h"
#include "Playfield.h"
#include "Player.h"
#include "Missile.h"
#include "Ball.h"
#include "Constants.h"
#include "Texture.h"
#include "XRay.h"
#include "BeamTraps.h"

namespace tiara {

class TIA final : public SubComponent {

    friend class XRay;

    Descriptions descriptions = {{

        .type           = Class::TIA,
        .name           = "TIA",
        .description    = "Television Interface Adaptor",
        .shell          = "tia"
    }};

    static constexpr TIATraits traits[6] = {
        {
            // TIARevision::NTSC
            .palette            = TIAPalette::NTSC,
            .cpuFrequency       = NTSC::CPU_FREQUENCY,
            .fps                = NTSC::FPS,
            .height             = NTSC::HEIGHT,
            .firstVisibleLine   = NTSC::FIRST_VISIBLE_LINE,
            .visibleHeight      = NTSC::VISIBLE_HEIGHT
        },{
            // TIARevision::PAL
            .palette            = TIAPalette::PAL,
            .cpuFrequency       = PAL::CPU_FREQUENCY,
            .fps                = PAL::FPS,
            .height             = PAL::HEIGHT,
            .firstVisibleLine   = PAL::FIRST_VISIBLE_LINE,
            .visibleHeight      = PAL::VISIBLE_HEIGHT
        },{
            // TIARevision::SECAM
            .palette            = TIAPalette::SECAM,
            .cpuFrequency       = SECAM::CPU_FREQUENCY,
            .fps                = PAL::FPS,
            .height             = PAL::HEIGHT,
            .firstVisibleLine   = PAL::FIRST_VISIBLE_LINE,
            .visibleHeight      = PAL::VISIBLE_HEIGHT
        },{
            // TIARevision::NTSC50
            .palette            = TIAPalette::NTSC,
            .cpuFrequency       = PAL::CPU_FREQUENCY,
            .fps                = PAL::FPS,
            .height             = PAL::HEIGHT,
            .firstVisibleLine   = PAL::FIRST_VISIBLE_LINE,
            .visibleHeight      = PAL::VISIBLE_HEIGHT
        },{
            // TIARevision::PAL60
            .palette            = TIAPalette::PAL,
            .cpuFrequency       = NTSC::CPU_FREQUENCY,
            .fps                = NTSC::FPS,
            .height             = NTSC::HEIGHT,
            .firstVisibleLine   = NTSC::FIRST_VISIBLE_LINE,
            .visibleHeight      = NTSC::VISIBLE_HEIGHT
        },{
            // TIARevision::SECAM60
            .palette            = TIAPalette::SECAM,
            .cpuFrequency       = NTSC::CPU_FREQUENCY,
            .fps                = NTSC::FPS,
            .height             = NTSC::HEIGHT,
            .firstVisibleLine   = NTSC::FIRST_VISIBLE_LINE,
            .visibleHeight      = NTSC::VISIBLE_HEIGHT
        }
    };

    Options options = {

        Opt::TIA_REVISION,
        Opt::TIA_AUTO_DETECT,
        Opt::TIA_COLLISIONS,
        Opt::TIA_REG_LOCK,
        Opt::TIA_REG_WATCH
    };

    // Current configuration
    TIAConfig config = { };


    //
    // Subcomponents
    //

public:

    XRay xray;
    BeamTraps beamTraps;

private:


    //
    // Lookup tables
    //

    // Color lookup table ( [PFP][SCORE][RIGHT][<TIA objects>] )
    TIAColor colorTable[2][2][2][64];

    // Collision lookup table ( [<TIA objects>] )
    u32 collisionTable[64];


    //
    // Objects
    //

    Playfield pf;
    Player p0;
    Player p1;
    Missile m0;
    Missile m1;
    Ball bl;


    //
    // Extra motion clocks
    //

    isize hmc = 0;
    ExtraClock blec;
    ExtraClock m0ec;
    ExtraClock m1ec;
    ExtraClock p0ec;
    ExtraClock p1ec;


    //
    // Counters
    //

    // Beam position
    isize x = 0;
    isize y = 0;


    //
    // Registers
    //

    // Color registers (COLUP0, COLUP1, COLUPF, COLUBK)
    u8 colu[4] = { };

    // Control playfield, ball size, collisions
    u8 ctrlpf = 0;

    // Collision bits
    u32 cx = 0;

    // Port bits
    u8 inpt[6] = { };

    // Charge of the capacitors that are connected to INPT0 - INPT3
    i32 charge[4] = { };


    //
    // Sound
    //

    AudioChannel audio[2];


    //
    // Internal components
    //

    // VSYNC and VBLANK latches
    bool vsync = false;
    u8 vblank = 0;

    // Controls the vertical beam reset
    bool vsedge = false;

    // RDY latch (controls the CPU's RDY input)
    bool rdy = false;

    // Dual-phase horizontal counter
    DualPhaseCounter<56> hc;

    // SEC logic
    SEC sec;

    // Latched SEC signal
    bool secl = false;

    // HB latch (Horizontal Blank)
    DualPhaseDelayLatch<bool> hb;


    //
    // Signals
    //

    // The register strobed in the current CPU cycle
    TIARegister strobe = TIA_VOID;

    // The register written last and the CPU cycle of this access. The inspectors use
    // this information to show the strobes (not part of the emulation state).
    TIARegister lastWrite = TIA_VOID;
    i64 lastWriteCycle = -1;

    // CPU cycles of the current frame and the cycles in which WSYNC held RDY low.
    // They feed the statistics (not part of the emulation state).
    i64 frameCycles = 0;
    i64 haltCycles = 0;
    double wsyncHalt = 0.0;

    // The value written into this register
    u8 dataBus = 0;


    //
    // Screen buffers
    //

    /* The TIA writes its output into the active buffer. All other buffers
     * contain the previous frames, which can be accessed by the GUI. Buffers
     * are switched at the end of each frame (see endFrame()). The second set of
     * textures belongs to X-Ray.
     */
    static constexpr isize NUM_TEXTURES = RUN_BEHIND_FRAMES + 2;
    Texture emuTex[NUM_TEXTURES];
    Texture xrayTex[NUM_TEXTURES];

    // The active buffer
    isize activeBuffer = 0;


    //
    // Methods
    //

public:

    TIA(Atari &ref);

    TIA& operator= (const TIA& other) {

        CLONE(config)
        CLONE(xray)

        CLONE(pf)
        CLONE(p0)
        CLONE(p1)
        CLONE(m0)
        CLONE(m1)
        CLONE(bl)

        CLONE(hmc)
        CLONE(blec)
        CLONE(m0ec)
        CLONE(m1ec)
        CLONE(p0ec)
        CLONE(p1ec)

        CLONE(x)
        CLONE(y)

        CLONE_ARRAY(colu)
        CLONE(ctrlpf)
        CLONE(cx)
        CLONE_ARRAY(inpt)
        CLONE_ARRAY(charge)
        CLONE_ARRAY(audio)

        CLONE(vsync)
        CLONE(vblank)
        CLONE(vsedge)
        CLONE(rdy)
        CLONE(hc)
        CLONE(sec)
        CLONE(secl)
        CLONE(hb)

        CLONE(strobe)
        CLONE(dataBus)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) {

        if (isSoftResetter(worker)) return;

        worker

        << pf
        << p0
        << p1
        << m0
        << m1
        << bl

        << hmc
        << blec
        << m0ec
        << m1ec
        << p0ec
        << p1ec

        << x
        << y

        << colu
        << ctrlpf
        << cx
        << inpt
        << charge
        << audio[0]
        << audio[1]

        << vsync
        << vblank
        << vsedge
        << rdy
        << hc
        << sec
        << secl
        << hb

        << strobe
        << dataBus;

        if (isResetter(worker)) return;

        worker

        << config.revision
        << config.autoDetect
        << config.collMask;

        // Locked and watched registers are debugger settings, like breakpoints

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _initialize() override;
    void _didReset(bool hard) override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<TIAInfo> info = utl::Backed<TIAInfo>([this] { return cacheInfo(); });

    TIAInfo cacheInfo() const;

    // Latest statistics
    utl::Backed<TIAMetrics> metrics = utl::Backed<TIAMetrics>([this] { return cacheMetrics(); });

    TIAMetrics cacheMetrics() const;

    // Returns the beam position
    isize getX() const { return x; }
    isize getY() const { return y; }


    //
    // Methods from Configurable
    //

public:

    const TIAConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Deriving chip properties
    //

public:

    // Returns properties about the currently selected TIA chip
    const TIATraits &getTraits() const { return traits[long(config.revision)]; }


    //
    // Accessing registers
    //

public:

    // Reads a register
    u8 peek(u16 addr) { return spy(addr); }
    u8 spy(u16 addr) const { return spy(TIARegister((addr & 0x0F) | 0x30)); }
    u8 spy(TIARegister reg) const;

    // Writes a register (locked registers keep their value)
    void poke(TIARegister reg, u8 val);

    // Checks whether a write access has to pause the emulator
    bool isWatched(TIARegister reg) const { return config.watchMask >> long(reg) & 1; }
    bool hasWatches() const { return config.watchMask != 0; }

    // Updates the registers connected to the fire buttons
    void updateInpt();

    // Updates the registers connected to the paddles (once per scanline)
    void updatePots();

    // Returns the current output of a sound channel
    u8 getSound(isize channel) const { return audio[channel].get(); }


    //
    // Accessing textures
    //

public:

    // Returns the active texture buffer
    Texture &getWorkingBuffer() { return emuTex[activeBuffer]; }

    // Returns the most recent finished texture, or an older one
    const Texture &getStableBuffer(isize offset = 0) const;
    const Texture &getStableXRayBuffer(isize offset = 0) const;

private:

    void clearXRayTextures();


    //
    // Executing
    //

public:

    // Executes three color clock cycles
    void execute();

    // Finishes the current frame and starts a new one
    void endFrame();

private:

    // Executes a single color clock cycle
    template <bool phi1, bool phi2> void execute(isize cycle);
    void executeColorClock(isize cycle);
};

}
