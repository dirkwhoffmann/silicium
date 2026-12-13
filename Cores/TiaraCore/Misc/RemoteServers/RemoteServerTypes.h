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

#include "BasicTypes.h"

namespace tiara {

//
// Enumerations
//

enum class SrvState : long
{
    OFF,            ///< The server is inactive
    CONNECTED,      ///< The server is connected to a client
    INVALID         ///< The connection is broken
};

struct SrvStateEnum : utl::Reflectable<SrvStateEnum, SrvState>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(SrvState::INVALID);

    static const char *_key(SrvState value)
    {
        switch (value) {

            case SrvState::OFF:         return "OFF";
            case SrvState::CONNECTED:   return "CONNECTED";
            case SrvState::INVALID:     return "INVALID";
        }
        return "???";
    }
    static const char *help(SrvState value)
    {
        switch (value) {

            case SrvState::OFF:         return "Inactive";
            case SrvState::CONNECTED:   return "Connected to a client";
            case SrvState::INVALID:     return "The connection is broken";
        }
        return "???";
    }
};

enum class TransportProtocol : long
{
    STDIO           ///< Standard input and standard output
};

struct TransportProtocolEnum : utl::Reflectable<TransportProtocolEnum, TransportProtocol>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(TransportProtocol::STDIO);

    static const char *_key(TransportProtocol value)
    {
        switch (value) {

            case TransportProtocol::STDIO:  return "STDIO";
        }
        return "???";
    }
    static const char *help(TransportProtocol value)
    {
        switch (value) {

            case TransportProtocol::STDIO:  return "Standard input and output";
        }
        return "???";
    }
};

//
// Structures
//

/// Configuration of a remote server
struct ServerConfig
{
    /// Enable status
    bool enable = false;

    /// The transport protocol of this server
    TransportProtocol transport = TransportProtocol::STDIO;

    /// If true, received packets are shown in RetroShell
    bool verbose = false;
};

//
// Protocols
//

class TransportDelegate {

public:

    virtual ~TransportDelegate() = default;

    // Called from the server thread, or from the thread that stops the server
    virtual void didSwitch(SrvState state) = 0;

    // Called from the server thread
    virtual void didReceive(const string &packet) = 0;
};

}
