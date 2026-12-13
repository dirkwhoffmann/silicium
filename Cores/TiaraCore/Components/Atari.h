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

#include "AtariTypes.h"
#include "utl/hints.h"
#include "MsgQueue.h"
#include "Thread.h"

// Components
#include "Memory.h"
#include "CPU.h"
#include "PIA.h"
#include "TIA.h"

// Ports
#include "AudioPort.h"
#include "CartPort.h"
#include "ControlPort.h"
#include "VideoPort.h"

// Peripherals
#include "Monitor.h"

// Media files
#include "Snapshot.h"

// Misc
#include "Host.h"
#include "RetroShell.h"

namespace tiara {

/* The emulated console
 *
 * The clock of the Atari 2600 is the color clock, which drives the TIA. The CPU
 * and the PIA run at a third of it. The emulator proceeds in CPU cycles, each
 * of which lets the TIA run for three color clock cycles.
 *
 * A special feature of this machine is that the game decides how many lines a
 * frame has, because it is the CPU that starts the vertical sync. Frames differ
 * in length, and nothing must rely on the nominal number of lines.
 */
class Atari final : public CoreComponent {

    friend class Emulator;

    Descriptions descriptions = {
        {
            .type           = Class::Atari,
            .name           = "Atari",
            .description    = "Atari 2600",
            .shell          = "atari"
        },
        {
            .type           = Class::Atari,
            .name           = "Atari[run-ahead]",
            .description    = "Atari 2600",
            .shell          = ""
        }
    };

    Options options = {

        Opt::ATARI_WARP_MODE,
        Opt::ATARI_SPEED_BOOST,
        Opt::ATARI_VSYNC,
        Opt::ATARI_RUN_AHEAD
    };

    // The current configuration
    AtariConfig config = { };


    //
    // Subcomponents
    //

public:

    // Host system information
    Host host = Host(*this);

    // Components
    Memory mem = Memory(*this);
    CPU cpu = CPU(*this);
    PIA pia = PIA(*this);
    TIA tia = TIA(*this);

    // Ports
    AudioPort audioPort = AudioPort(*this);
    CartPort cartPort = CartPort(*this);
    VideoPort videoPort = VideoPort(*this);
    ControlPort port1 = ControlPort(*this, PORT_1);
    ControlPort port2 = ControlPort(*this, PORT_2);

    // Peripherals
    Monitor monitor = Monitor(*this);

    // Gateway to the GUI
    MsgQueue msgQueue = MsgQueue();

    // Misc
    RetroShell retroShell = RetroShell(*this, 0);


    //
    // Emulator thread
    //

private:

    /* Run loop flags. This variable is checked at the end of each runloop
     * iteration. Most of the time, the variable is 0 which causes the runloop
     * to repeat. A value greater than 0 means that one or more runloop control
     * flags are set. These flags are flags processed and the loop either
     * repeats or terminates depending on the provided flags.
     */
    RunLoopFlags flags = 0;

    // Target address for step mode
    std::optional<u16> stepTo = { };

    // The frame to complete when the FINISH_FRAME flag is set
    i64 stepFrame = 0;

    // Number of frames between two automatic inspections
    static constexpr isize inspectionInterval = 6;

    // Components to inspect periodically (one bit per Class)
    u64 inspectionMask = 0;


    //
    // State
    //

public:

    // The total number of frames drawn since power up
    i64 frame = 0;

    // The most recent values on the address bus and the data bus
    u16 addrBus = 0;
    u8 dataBus = 0;

    // Direction of the most recent access (true = read)
    bool rw = true;

private:

    // Positions of the console switches (see PanelSwitch)
    bool panel[5] = { };


    //
    // Static methods
    //

public:

    // Returns a version string for this release
    static string version();

    // Returns a version string for the supported snapshot format
    static string snapshotVersion();

    // Returns a build number string for this release
    static string build();


    //
    // Methods
    //

public:

    Atari(class Emulator& ref, isize id);
    ~Atari();

    Atari& operator= (const Atari& other) {

        CLONE(mem)
        CLONE(cpu)
        CLONE(pia)
        CLONE(tia)
        CLONE(audioPort)
        CLONE(cartPort)
        CLONE(videoPort)
        CLONE(port1)
        CLONE(port2)
        CLONE(monitor)
        CLONE(retroShell)

        CLONE(frame)
        CLONE(addrBus)
        CLONE(dataBus)
        CLONE(rw)
        CLONE_ARRAY(panel)

        CLONE(config)

        return *this;
    }

    bool isRunAheadInstance() const { return objid == 1; }


    //
    // Methods from Serializable
    //

public:

    template <class T>
    void serialize(T& worker)
    {
        if (isSoftResetter(worker)) return;

        worker

        << frame
        << addrBus
        << dataBus
        << rw;

        if (isResetter(worker)) return;

        worker

        << panel

        << config.warpMode
        << config.vsync
        << config.speedBoost
        << config.runAhead;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }
    string prefix(long, const std::source_location &) const override;

private:

    void _dump(Category category, std::ostream &os) const override;

    void _didReset(bool hard) override;
    void _powerOn() override;
    void _powerOff() override;
    void _run() override;
    void _pause() override;
    void _halt() override;
    void _warpOn() override;
    void _warpOff() override;
    void _trackOn() override;
    void _trackOff() override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<AtariInfo> info = utl::Backed<AtariInfo>([this] { return cacheInfo(); });

    AtariInfo cacheInfo() const;

    // Selects the components that are inspected periodically
    u64 getAutoInspectionMask() const { return inspectionMask; }
    void setAutoInspectionMask(u64 mask);

private:

    // Inspects all selected components
    void inspect();


    //
    // Methods from Configurable
    //

public:

    const AtariConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;

    //
    // Main API for configuring the emulator
    //

public:

    // Queries an option
    i64 get(Opt opt, isize objid = 0) const;

    // Checks an option
    void check(Opt opt, i64 value, const std::vector<isize> objids = { });

    // Sets an option
    void set(Opt opt, i64 value, const std::vector<isize> objids = { });

    // Convenience wrappers
    void set(Opt opt, const string &value, const std::vector<isize> objids = { });
    void set(const string &opt, const string &value, const std::vector<isize> objids = { });

    // Applies a list of option values
    void set(const OptionList &options);

    // Configures the monitor to match a monitor type
    void set(MonitorPreset monitor);

    // Configures the emulator for a usage profile
    void set(ProfilePreset profile);

    // Returns the option values of a preset
    static OptionList presetOptions(MonitorPreset monitor);
    static OptionList presetOptions(ProfilePreset profile);

private:

    // Returns the target component for an option
    Configurable *routeOption(Opt opt, isize objid);
    const Configurable *routeOption(Opt opt, isize objid) const;

    // Overrides a config option if the corresponding debug option is enabled
    i64 overrideOption(Opt opt, i64 value) const;


    //
    // Analyzing
    //

public:

    // Returns the native refresh rate (differs between PAL and NTSC)
    double nativeRefreshRate() const;

    // Returns the native clock frequency (differs between PAL and NTSC)
    i64 nativeClockFrequency() const;

    // Returns the emulated refresh rate
    double refreshRate() const;


    //
    // Emulating
    //

public:

    // Invoked by the TIA at the end of each frame
    void endFrame();

    // Emulates a single CPU cycle
    void executeCycle();

private:

    // Called by the Emulator class in it's own update function
    void update(CmdQueue &queue);

    // Emulates the (rest of the) current frame
    void computeFrame();

    // Processes all pending run loop flags
    void processFlags();

    // Fast-forward the run-ahead instance
    void fastForward(isize frames);


    //
    // Controlling the run loop
    //

public:

    /* Sets or clears a flag for controlling the run loop. The functions are
     * thread-safe and can be called safely from outside the emulator thread.
     */
    void setFlag(u32 flags);
    void clearFlag(u32 flags);

    // Convenience wrappers
    void signalBreakpoint() { setFlag(RL::BREAKPOINT); }
    void signalWatchpoint() { setFlag(RL::WATCHPOINT); }
    void signalJammed() { setFlag(RL::CPU_JAM); }
    void signalStop() { setFlag(RL::STOP); }


    //
    // Operating the console
    //

public:

    // Reads or operates a switch on the front panel
    bool getSwitch(PanelSwitch s) const { return panel[long(s)]; }
    void setSwitch(PanelSwitch s, bool value);

    // Returns a control port
    ControlPort &controlPort(isize nr) { assert(nr == PORT_1 || nr == PORT_2); return nr == PORT_1 ? port1 : port2; }

    // Processes a command from the command queue
    void processCommand(const Command &cmd);


    //
    // Handling snapshots
    //

public:

    // Takes a snapshot
    std::unique_ptr<Snapshot> takeSnapshot(Compressor compressor);

    // Loads a snapshot
    void loadSnapshot(const fs::path &path);
    void loadSnapshot(const Snapshot &snapshot);

    // Saves a snapshot to a file
    void saveSnapshot(const fs::path &path, Compressor compressor);


    //
    // Miscellaneous
    //

public:

    /* Returns a pseudo-random number. The sequence depends on the CPU clock
     * only, so a recorded session can be reproduced.
     */
    u32 random();
    u32 random(u32 seed);
};

}
