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

#include "RemoteServerTypes.h"
#include <atomic>
#include <mutex>
#include <thread>

namespace tiara {

// Interruptible access to the standard input and the standard output
class Stdio {

#ifdef _WIN32
    // Manual-reset event used to interrupt a blocking get() call. Stored as a
    // void* so this header does not need to pull in <windows.h>.
    void *wakeEvent = nullptr;
#else
    // Self-pipe used to interrupt the blocking select() inside get()
    int term[2];
#endif

public:

    Stdio();
    ~Stdio();

    // Interrupts a blocking get()
    [[nodiscard]] bool terminate();

    // Blocking read from stdin
    string get();

    // Write to stdout
    void put(const string &str);

    // Overloads
    Stdio& operator<<(const std::string &s) { put(s); return *this; }
    Stdio& operator>>(std::string &s) { s = get(); return *this; }
};

/* Exchanges packets with the process that has launched the emulator. A packet
 * is a single line of text.
 *
 * The transport runs a thread of its own, which waits for input. The delegate
 * is called from this thread.
 */
class StdioTransport {

    Stdio stdio;

    // Receives the packets
    TransportDelegate &delegate;

    // The server thread
    std::thread thread;

    // Current state
    std::atomic<SrvState> state { SrvState::OFF };

    // Asks the server thread to terminate
    std::atomic<bool> stopRequested { false };

    // Keeps the packets of concurrent senders apart
    std::mutex sendMutex;

public:

    StdioTransport(TransportDelegate &delegate) : delegate(delegate) { }
    ~StdioTransport() { stop(); }

    SrvState getState() const { return state; }
    bool isConnected() const { return state == SrvState::CONNECTED; }

    // Launches or terminates the server thread. Must not be called by this thread
    void start();
    void stop();

    // Sends a packet. Returns false if there is no connection
    bool send(const string &packet);

private:

    void switchState(SrvState newState);

    // Entry point of the server thread
    void main();
};

}
