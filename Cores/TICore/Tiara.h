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

#include "TiaraTypes.h"
#include "CoreError.h"
#include "MediaError.h"
#include "Snapshot.h"
#include "Texture.h"
#include "Images/RVM/Manifest.h"
#include <functional>
#include <memory>
#include <optional>

namespace tiara {

/* Describes the RVM a machine is stored in. This is a copy. It does not change
 * when the RVM is written later.
 */
struct RVMInfo {

    std::filesystem::path path;
    retro::vault::Manifest manifest;
};

/* Public interface of the emulator core
 *
 * All functions have to be called from a user thread, i.e., from any thread
 * except the emulator thread. Requests that change the state are carried out
 * on the emulator thread, in the order in which they arrive:
 *
 *   plain name : The function waits until the emulator thread has carried out
 *                the request and passes on failures as exceptions. It throws a
 *                CoreError if the emulator thread has not been launched.
 *   "Async"    : The function queues the request and returns at once.
 *
 * Functions that return a piece of the machine state pause the emulator thread
 * for a moment if this is needed to get consistent values.
 */
class Tiara {

    std::unique_ptr<class Emulator> emu;

public:

    Tiara();
    ~Tiara();

    Tiara(const Tiara &) = delete;
    Tiara &operator= (const Tiara &) = delete;


    //
    // Static methods
    //

    // Returns a version string for this release, the snapshot format, or both
    static string version();
    static string snapshotVersion();
    static string build();


    //
    // Launching and halting the emulator thread
    //

    // Launches the emulator thread and registers a message listener
    void launch(const void *listener, Callback *func);
    bool isLaunched() const;

    // Detaches the message listener (no messages are delivered from now on)
    void removeListener();

    // Terminates the emulator thread
    void halt();

    // Suspends or resumes the emulator thread. The calls can be nested
    void suspend();
    void resume();


    //
    // Controlling the emulator
    //

    bool isPoweredOn() const;
    bool isPaused() const;
    bool isRunning() const;

    void powerOn();
    void powerOff();
    void run();
    void pause();
    void hardReset();
    void softReset();

    void powerOnAsync();
    void powerOffAsync();
    void runAsync();
    void pauseAsync();
    void hardResetAsync();
    void softResetAsync();

    // Returns the state of the emulator and its performance figures
    EmulatorInfo getInfo() const;
    EmulatorMetrics getMetrics() const;

    /* Warp mode runs the machine as fast as possible. It is on as long as it is
     * requested by at least one source (0 ... 6).
     */
    bool isWarping() const;
    void warpOnAsync(isize source = 0);
    void warpOffAsync(isize source = 0);

    // Informs the emulator thread about the next vertical sync of the display
    void wakeUp();


    //
    // Configuring
    //

    i64 get(Opt opt, isize objid = 0) const;
    void set(Opt opt, i64 value);
    void set(Opt opt, i64 value, isize objid);
    void set(MonitorPreset monitor);
    void set(ProfilePreset profile);

    // Returns the options which are set by a preset
    static OptionList presetOptions(MonitorPreset monitor);
    static OptionList presetOptions(ProfilePreset profile);

    // Returns the value an option has by default
    static i64 getDefault(Opt opt, isize objid = 0);

    // Throws an exception if an option cannot be set to a value
    void check(Opt opt, i64 value, isize objid = 0) const;

    /* Queues a configuration request. A failure is reported with Msg::CONFIG.
     * Without an object id, all components with this option are configured.
     */
    void setAsync(Opt opt, i64 value);
    void setAsync(Opt opt, i64 value, isize objid);


    //
    // Using the machine
    //

    // Attaches a cartridge and restarts the console
    void attachCartridge(const std::filesystem::path &path);
    void attachTestCartridge();
    void detachCartridge();
    CartPortInfo getCartridgeInfo() const;

    // Returns the state of the remote servers
    RemoteManagerInfo getServerInfo() const;

    // Returns the position of a switch on the front panel, or operates it
    bool getSwitch(PanelSwitch s) const;
    void setSwitchAsync(PanelSwitch s, bool value);

    // Moves a joystick
    void joystickAsync(isize port, GamePadAction action);

    /* Sets the state of all switches of a joystick at once. The bits 0 to 4
     * stand for up, down, left, right, and fire. A fire button that is already
     * down is not pressed again, so autofire keeps going.
     */
    void joystickStateAsync(isize port, u8 state, u8 previous);

    /* Turns the knob of a paddle (-1.0 = left, 1.0 = right) to a position or by
     * a certain amount, or operates the fire button. Two paddles (nr = 0, 1) are
     * connected to each port.
     */
    void paddleAsync(isize port, isize nr, double position);
    void movePaddleAsync(isize port, isize nr, double delta);
    void paddleButtonAsync(isize port, isize nr, bool pressed);

    // Presses or releases a key of a keypad
    void keypadAsync(isize port, KeypadKey key, bool pressed);

    // Takes or restores a snapshot
    std::unique_ptr<Snapshot> takeSnapshot(Compressor compressor = Compressor::GZIP);
    void loadSnapshot(const Snapshot &snapshot);

    // Saves a snapshot to a file, or restores it
    void saveSnapshot(const std::filesystem::path &path, Compressor compressor = Compressor::GZIP);
    void loadSnapshot(const std::filesystem::path &path);


    //
    // Using virtual machine files (RVM)
    //

    /* A machine can be stored in an RVM, together with its snapshots and
     * screenshots. The Async functions report success and failure by
     * Msg::HIBERNATED or Msg::SNAPSHOT_SAVED.
     */

    // Returns a description of the machine's RVM (if any)
    std::optional<RVMInfo> getRVMInfo() const;

    /* Opens an RVM, which becomes the machine's RVM (Msg::RVM_CHANGED), and
     * loads its workspace. Nothing changes if the RVM cannot be opened.
     */
    void loadVm(const std::filesystem::path &path);

    // Saves the workspace and/or a snapshot into the machine's RVM
    void hibernate(bool workspace, bool snapshot);
    void hibernateAsync(bool workspace, bool snapshot);

    // Saves the machine into a new RVM, which becomes the machine's RVM
    void saveVmAs(const std::filesystem::path &path);
    void saveVmAsAsync(const std::filesystem::path &path);

    // Saves, restores, or deletes a snapshot of the machine's RVM
    void saveSnapshotAsync(Compressor compressor = Compressor::LZ4);
    void loadSnapshotAsync(const utl::UUID &uuid);
    void removeSnapshot(const utl::UUID &uuid);

    // Sets the number of snapshots an RVM keeps. The oldest ones are deleted
    void setSnapshotLimit(isize limit);


    //
    // Communicating with the process that has launched the app
    //

    /* Sends a JSON-RPC packet. It is dropped if the RPC server is not running.
     * Received packets are reported by Msg::SRV_RECEIVE.
     */
    void sendRpc(const string &packet);


    //
    // Getting pictures
    //

    /* Passes the most recent frame to a function. The texture is valid until
     * the function returns.
     */
    void withTexture(const std::function<void(const Texture &)> &func) const;

    /* Does the same for the X-Ray texture. The host merges it into the picture
     * if Opt::XRAY_COMPOSITOR is set to GPU.
     */
    void withXRayTexture(const std::function<void(const Texture &)> &func) const;

    /* Returns the signals that have been recorded by X-Ray in a line of the
     * previous frame (one entry per color clock cycle). The result is only
     * meaningful if X-Ray is active.
     */
    std::vector<RecordedSignals> getSignals(isize line) const;

    // Returns the X-Ray channel a register belongs to (if any)
    static std::optional<XRayChannel> getXRayChannel(TIARegister reg);

    // Returns the samples recorded by the logic analyzer (oldest first)
    std::vector<LogicAnalyzerSample> getLogicTrace() const;

    // Returns the name of the register or the component an address belongs to
    static string symbolize(u16 addr, bool read);

    // Returns the properties of the TV standard that is in use
    TIATraits getVideoTraits() const;

    // Returns one of the 128 TIA colors in the texture format of the host
    u32 getColor(isize nr) const;


    //
    // Sound
    //

    /* Copies audio samples into a buffer of the host. These functions are meant
     * to be called by the audio thread. If there are not enough samples, the
     * rest of the buffer is filled with zeroes. The number of samples that have
     * been available is returned.
     */
    isize copyMono(float *buffer, isize n);
    isize copyStereo(float *left, float *right, isize n);
    isize copyInterleaved(float *buffer, isize n);

    AudioPortMetrics getAudioMetrics() const;

    /* Plots the waveform of the left (channel = 0) or the right (channel = 1)
     * output, or the one of the first (channel = 2) or the second (channel = 3)
     * sound channel of the TIA into a pixel buffer. Returns the highest amplitude, which is meant
     * to be passed in as 'highest' in the next call to scale the picture.
     */
    float drawWaveform(u32 *buffer, isize width, isize height, float highest, u32 color, isize channel) const;


    //
    // Inspecting
    //

    AtariInfo getAtariInfo() const;
    CPUInfo getCPUInfo() const;
    PIAInfo getPIAInfo() const;
    TIAInfo getTIAInfo() const;

    // Writes a TIA register and locks it, so that the program can't overwrite it
    void forceRegister(TIARegister reg, u8 value);
    MemInfo getMemInfo() const;

    // Returns the number of the selected cartridge bank
    isize getBank() const;

    /* Returns a portion of memory. The values are read without side effects. If
     * a memory type is given, the memory is accessed directly. Otherwise, the
     * values are the ones that are seen by the CPU.
     */
    std::vector<u8> readMemory(u16 addr, isize count) const;
    std::vector<u8> readMemory(MemType type, u16 addr, isize count) const;


    //
    // Debugging
    //

    // Executes a single instruction or cycle (the emulator has to be paused)
    void stepIntoAsync();
    void stepOverAsync();
    void stepCycleAsync();

    // Runs until the end of the scanline or the frame (the emulator has to be paused)
    void finishLineAsync();
    void finishFrameAsync();

    // Lets the CPU execute a BRK instruction
    void breakAsync();

    // Disassembles a number of instructions
    std::vector<DasmLine> disassemble(u16 addr, isize count) const;

    /* Track mode records the executed instructions. It is on as long as it is
     * requested by at least one source (0 ... 6).
     */
    bool isTracking() const;
    void trackOnAsync(isize source = 0);
    void trackOffAsync(isize source = 0);

    /* Auto inspection makes the emulator thread call inspect() periodically,
     * which shows up as an event in slot SLOT_INS. It is on while the mask is
     * nonzero.
     */
    void setAutoInspectionMaskAsync(u64 mask);

    // Returns the recorded instructions (the oldest one first), or forgets them
    std::vector<DasmLine> getTrace() const;
    void clearTrace();

    // Returns or modifies the list of breakpoints or watchpoints
    std::vector<GuardInfo> getGuards(GuardType type) const;
    void setGuardAtAsync(GuardType type, u32 addr);
    void moveGuardAsync(GuardType type, isize nr, u32 addr);
    void toggleGuardAsync(GuardType type, isize nr);
    void removeGuardAsync(GuardType type, isize nr);
    void removeAllGuardsAsync(GuardType type);


    //
    // RetroShell
    //

    // Queues a script. The returned number identifies the job in messages
    isize execScriptAsync(const std::filesystem::path &path);
    isize execScriptAsync(const string &contents);

    // Types a special key, a character, or a text
    void pressAsync(RSKey key, bool shift = false);
    void pressAsync(char c);
    void pressAsync(const string &text);

    // Returns the cursor position relative to the end of the input line
    isize shellCursor() const;

    // Returns the shell contents, or redirects the output to a stream
    string shellText() const;
    void setShellStream(std::ostream &os);


    //
    // Internals
    //

    // Executes a function on the emulator thread (used for testing)
    void call(const std::function<void(class Atari &)> &func);

private:

    // Reads from the machine while the emulator thread is suspended
    void inspect(const std::function<void(const class Atari &)> &func) const;
};

}
