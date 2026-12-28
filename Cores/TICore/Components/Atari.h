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
#include "ShaderSettings.h"

// Media files
#include "Snapshot.h"

// Misc
#include "Host.h"
#include "LogicAnalyzer.h"
#include "RegressionTester.h"
#include "RetroShell.h"
#include "RemoteManager.h"
#include "utl/types/UUID.h"

namespace retro::vault { class RVMFile; }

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
class Atari final : public ConfigurableComponent {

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

    /* Settings of the shaders in the GUI. This is not a subcomponent, because
     * each subcomponent adds a header to the snapshot format.
     */
    ShaderSettings shaderSettings = ShaderSettings(msgQueue);

    // Misc
    LogicAnalyzer logicAnalyzer = LogicAnalyzer(*this);
    RegressionTester regressionTester = RegressionTester(*this);
    RetroShell retroShell = RetroShell(*this, 0);
    RetroShell rshShell = RetroShell(*this, 1);
    RetroShell rpcShell = RetroShell(*this, 2);
    RemoteManager remoteManager = RemoteManager(*this);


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

    // Time span between two automatic inspections (in seconds)
    static constexpr double inspectionInterval = 0.1;

    // Components to inspect periodically (one bit per Class)
    u64 inspectionMask = 0;


    //
    // Event scheduler
    //

private:

    /* Trigger cycles (NEVER if the slot is empty). An event is processed at the
     * beginning of its trigger cycle, that is, before the CPU is executed.
     */
    Cycle trigger[SLOT_COUNT];

    // The event IDs (0 if the slot is empty)
    EventID eventid[SLOT_COUNT] = { };

    /* Nothing is due before this cycle. The value can be too low if an event
     * has been cancelled or moved, so it is not part of a snapshot.
     */
    Cycle nextTrigger = NEVER;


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

    // The RVM the machine is stored in (see loadVm and saveVmAs)
    std::unique_ptr<retro::vault::RVMFile> rvm;

public:

    // The number of snapshots an RVM keeps by default
    static constexpr isize defaultSnapshotLimit = 16;

private:

    // The number of snapshots an RVM keeps (the oldest ones go first)
    isize snapshotLimit = defaultSnapshotLimit;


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

        CLONE_ARRAY(trigger)
        CLONE_ARRAY(eventid)
        CLONE(nextTrigger)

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

        << trigger
        << eventid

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
    void _didLoad() override;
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

    // Schedules the next automatic inspection (if any)
    void scheduleInspection();


    //
    // Methods from Configurable
    //

public:

    const AtariConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;

    // These functions also take care of the shader settings
    void resetConfigItems(const class Defaults &defaults, isize objid = 0) override;
    using ConfigurableComponent::exportConfig;
    void exportConfig(std::ostream &ss, bool diff = false, std::vector<Class> exclude = {}) const override;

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


    //
    // Managing events
    //

public:

    // Returns the name of an event
    static const char *eventName(EventSlot slot, EventID id);

    // Processes all events that are due
    void processEvents(Cycle cycle);

    // Returns true iff the specified slot contains any event
    template<EventSlot s> bool hasEvent() const { return eventid[s] != EVENT_NONE; }

    // Returns true iff the specified slot contains a specific event
    template<EventSlot s> bool hasEvent(EventID id) const { return eventid[s] == id; }

    // Returns true iff the specified slot contains a due event
    template<EventSlot s> bool isDue(Cycle cycle) const { return cycle >= trigger[s]; }

    /* Schedules an event at a certain cycle. Secondary and tertiary slots are
     * only checked when the trigger cycle of SLOT_SEC or SLOT_TER is reached,
     * so these triggers are pulled forward, too.
     */
    template<EventSlot s> void scheduleAbs(Cycle cycle, EventID id)
    {
        trigger[s] = cycle;
        eventid[s] = id;

        if (cycle < nextTrigger) nextTrigger = cycle;

        if constexpr (isTertiarySlot(s)) {
            if (cycle < trigger[SLOT_TER]) { trigger[SLOT_TER] = cycle; eventid[SLOT_TER] = TER_TRIGGER; }
        }
        if constexpr (isSecondarySlot(s) || isTertiarySlot(s)) {
            if (cycle < trigger[SLOT_SEC]) { trigger[SLOT_SEC] = cycle; eventid[SLOT_SEC] = SEC_TRIGGER; }
        }
    }

    // Schedules an event relative to the current cycle
    template<EventSlot s> void scheduleRel(Cycle cycle, EventID id)
    {
        scheduleAbs<s>(cpu.clock + cycle, id);
    }

    // Empties a slot
    template<EventSlot s> void cancel()
    {
        trigger[s] = NEVER;
        eventid[s] = EVENT_NONE;

        if constexpr (isTertiarySlot(s)) updateTertiaryTrigger();
        if constexpr (isSecondarySlot(s) || isTertiarySlot(s)) updateSecondaryTrigger();
    }

private:

    // Sets the trigger of SLOT_TER to the earliest tertiary event
    void updateTertiaryTrigger()
    {
        auto next = *std::min_element(trigger + SLOT_TER + 1, trigger + SLOT_COUNT);
        trigger[SLOT_TER] = next;
        eventid[SLOT_TER] = next == NEVER ? EVENT_NONE : TER_TRIGGER;
    }

    // Sets the trigger of SLOT_SEC to the earliest secondary event
    void updateSecondaryTrigger()
    {
        auto next = *std::min_element(trigger + SLOT_SEC + 1, trigger + SLOT_TER + 1);
        trigger[SLOT_SEC] = next;
        eventid[SLOT_SEC] = next == NEVER ? EVENT_NONE : SEC_TRIGGER;
    }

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
    void signalBeamtrap() { setFlag(RL::BEAMTRAP); }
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
    // Owning an RVM
    //

public:

    // Returns the RVM the machine is stored in, or nullptr
    const retro::vault::RVMFile *getRVM() const { return rvm.get(); }

    /* Opens an RVM and makes it the machine's RVM. Then loads its workspace.
     * If a snapshot is given, it is restored afterwards. Nothing changes if
     * the RVM cannot be opened or has no such snapshot.
     */
    void loadVm(const fs::path &path, const utl::UUID &snapshot = {});

    /* Saves the workspace into the machine's RVM ("Save"). This is the same
     * as hibernate(true, false).
     */
    void saveVm();

    /* Saves the machine into the RVM at the given path, and makes it the
     * machine's RVM ("Save As"). Snapshots and screenshots of the current
     * RVM are taken along. If the path names the current RVM, this is the
     * same as saveVm(). Any other existing item is refused (VM_EXISTS):
     * creating an RVM replaces what is stored under its name. The GUI is
     * told with a HIBERNATED message at the end.
     */
    void saveVmAs(const fs::path &path);

    /* Saves the workspace and/or a snapshot (including a screenshot) into the
     * machine's RVM and updates its manifest. The GUI is told with a
     * SNAPSHOT_SAVED message as soon as the snapshot is saved, and with a
     * HIBERNATED message at the end, even if nothing was requested. Throws
     * if the machine has no RVM yet.
     */
    void hibernate(bool workspace, bool snapshot);

    // Returns the machine's RVM, or throws if the machine has none
    retro::vault::RVMFile &requireRVM();

private:

    /* Makes an RVM the machine's RVM and informs the GUI (RVM_CHANGED) and
     * the RPC client (Silicium's Hub). 'reason' is "load" or "saveAs".
     */
    void adoptRVM(std::unique_ptr<retro::vault::RVMFile> newRVM, const string &reason);

public:

    /* Re-reads the manifest of the machine's RVM. Called when another
     * process (Silicium's Hub) has rewritten it. Only the manifest is re-read,
     * as the Hub changes bookkeeping only. Files the manifest no longer
     * mentions are swept by the next persist().
     */
    void reloadManifest();

private:

    /* Tells the RPC client (Silicium's Hub) and the GUI (RVM_UPDATED) that
     * an RVM has been written, provided it is the machine's RVM. The UUID
     * names the added snapshot or the added or removed screenshot.
     */
    void reportRVMChange(const retro::vault::RVMFile &rvm,
                             const string &kind, const utl::UUID &uuid = {});


    //
    // Handling workspaces
    //

public:

    /* Loads a workspace from a folder. The epilogue, if given, is a script
     * that runs on the loaded machine.
     */
    void loadWorkspace(const fs::path &path, const string &epilogue = "");

private:

    // Saves the workspace into an RVM and persists the manifest
    void hibernateWorkspace(retro::vault::RVMFile &rvm);

    /* Adds a snapshot to an RVM, persists the manifest, and informs the GUI
     * (SNAPSHOT_SAVED). This is the only way snapshots get into an RVM.
     * Returns the UUID of the new snapshot.
     */
    utl::UUID storeSnapshot(retro::vault::RVMFile &rvm, Compressor compressor);

    // Writes the workspace into a folder
    void writeWorkspace(const fs::path &path);

    // Replaces the workspace of an RVM and notes it in the manifest
    void updateWorkspace(retro::vault::RVMFile &rvm);

    /* Adds a snapshot, including a screenshot, to an RVM and notes it in
     * the manifest. The oldest snapshots are deleted beyond snapshotLimit.
     * Returns the UUID of the new snapshot.
     */
    utl::UUID updateSnapshot(retro::vault::RVMFile &rvm, Compressor compressor);

public:

    /* Components whose options are not part of a workspace. Workspace scripts
     * leave them out (see writeWorkspace), and loading a workspace leaves
     * them alone (see initWorkspace).
     */
    inline static const std::vector<Class> workspaceExclusions = { Class::Host, Class::RemoteManager };

    // Checks whether an option is part of a workspace (see workspaceExclusions)
    bool isWorkspaceOption(Opt opt);

    // Called by (hidden) RetroShell 'workspace' commands
    void initWorkspace();
    void activateWorkspace();


    //
    // Handling snapshots
    //

public:

    // Takes a snapshot
    std::unique_ptr<Snapshot> takeSnapshot(Compressor compressor);

    // Loads a snapshot
    void loadSnapshot(const fs::path &path);
    void loadSnapshot(const Snapshot &snapshot);
    void loadSnapshot(const utl::UUID &uuid);

    // Saves a snapshot to a file (without telling the GUI)
    void saveSnapshot(const fs::path &path, Compressor compressor);

    // Saves a snapshot into the machine's RVM (SNAPSHOT_SAVED)
    void saveSnapshot(Compressor compressor);

    // Deletes a snapshot from the machine's RVM
    void removeSnapshot(const utl::UUID &uuid);

    /* Gets or sets the number of snapshots an RVM keeps. A new limit takes
     * effect when the next snapshot is added.
     */
    isize getSnapshotLimit() const { return snapshotLimit; }
    void setSnapshotLimit(isize limit);

public:

    /* Encodes the visible part of the picture as PNG data. The picture is
     * enlarged to about the right proportions for square pixels.
     */
    std::vector<u8> encodePicture() const;

private:

    // Saves the visible part of the picture
    void savePicture(const fs::path &path) const;


    //
    // Handling screenshots
    //

public:

    /* Stores an encoded image (e.g., a PNG file) in the screenshots folder
     * of the machine's RVM and lists it in the manifest (see
     * RVMFile::addScreenshot). Returns the UUID of the new screenshot.
     */
    utl::UUID saveScreenshot(const u8 *data, isize size, const string &extension);

    // Deletes a screenshot from the machine's RVM
    void removeScreenshot(const utl::UUID &uuid);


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
