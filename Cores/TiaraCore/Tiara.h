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
#include <functional>
#include <memory>

namespace tiara {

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
 * The interface covers what is needed to run the core. It will be extended
 * along with the app.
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


    //
    // Using the machine
    //

    // Attaches a cartridge and restarts the console
    void attachCartridge(const std::filesystem::path &path);
    void detachCartridge();
    CartPortInfo getCartridgeInfo() const;

    // Operates a switch on the front panel
    void setSwitchAsync(PanelSwitch s, bool value);

    // Moves a joystick
    void joystickAsync(isize port, GamePadAction action);

    // Takes or restores a snapshot
    std::unique_ptr<Snapshot> takeSnapshot(Compressor compressor = Compressor::GZIP);
    void loadSnapshot(const Snapshot &snapshot);

    /* Passes the most recent frame to a function. The texture is valid until
     * the function returns.
     */
    void withTexture(const std::function<void(const Texture &)> &func) const;


    //
    // RetroShell
    //

    // Queues a script. The returned number identifies the job in messages
    isize execScriptAsync(const std::filesystem::path &path);
    isize execScriptAsync(const string &contents);

    // Returns the shell contents, or redirects the output to a stream
    string shellText() const;
    void setShellStream(std::ostream &os);


    //
    // Internals
    //

    // Executes a function on the emulator thread (used for testing)
    void call(const std::function<void(class Atari &)> &func);
};

}
