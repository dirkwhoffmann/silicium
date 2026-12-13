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

#include "StdioTransport.h"
#include "SubComponent.h"
#include "json_fwd.h"

namespace tiara {

namespace RPC {

const long PARSE_ERROR      = -32700; // Invalid JSON was received by the server
const long INVALID_REQUEST  = -32600; // The JSON sent is not a valid Request object
const long INVALID_PARAMS   = -32602; // Invalid method parameter(s)
const long INTERNAL_ERROR   = -32603; // Internal JSON-RPC error

}

/* JSON-RPC server
 *
 * Silicium's Hub launches the emulator with the server on the stdio transport.
 * The server keeps the Hub informed about the machine with notifications
 * (requests without an id). Notifications are dropped while no client is
 * connected. The current state is announced again on connection.
 *
 * In the other direction, the server understands:
 *
 *   retroshell <command> : Executes a command and answers with its output
 *   loadSnapshot <uuid>  : Restores a snapshot of the machine's RVM
 *   rvmChanged           : Re-reads the manifest of the machine's RVM
 *
 * Everything else is left to the GUI, which gets to see all packets
 * (Msg::SRV_RECEIVE).
 *
 * The settings are neither part of a snapshot nor of a workspace. Both must not
 * cut the connection to the Hub.
 */
class RpcServer final : public SubComponent, public TransportDelegate {

    Descriptions descriptions = {{

        .type           = Class::RemoteServer,
        .name           = "RpcServer",
        .description    = "JSON RPC Server",
        .shell          = "server rpc"
    }};

    Options options = {

        // ENABLE comes last, so a script starts the server with the right settings
        Opt::SRV_TRANSPORT,
        Opt::SRV_VERBOSE,
        Opt::SRV_ENABLE
    };

    // Current configuration
    ServerConfig config;

    // The connection to the client
    StdioTransport transport = StdioTransport(*this);


    //
    // Methods
    //

public:

    RpcServer(Atari &ref) : SubComponent(ref) { }

    RpcServer& operator= (const RpcServer& other) { return *this; }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _halt() override { transport.stop(); }


    //
    // Methods from Configurable
    //

public:

    const ServerConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Running the server
    //

public:

    SrvState getState() const { return transport.getState(); }

    // Starts or stops the server if needed (called by the Atari)
    void update();

    // Sends a packet. It is dropped if no client is connected
    void send(const string &packet);


    //
    // Notifying the client
    //

public:

    // Reports the execution state ("vmState")
    void reportState();

    /* Reports that the machine's RVM has been written ("persist", followed by
     * "rvmChanged"). 'kind' is "workspace", "snapshot", "snapshots", or
     * "screenshot". The UUID names the item that has been added or removed.
     */
    void reportRVMChange(const string &kind, const string &uuid = "");

    /* Reports that the machine is stored in another RVM now ("rvmSwitched").
     * 'reason' is "load" or "saveAs".
     */
    void reportRVMSwitch(const fs::path &path, const string &uuid, const string &reason);

private:

    void notify(const string &method, const nlohmann::json &params);


    //
    // Methods from TransportDelegate
    //

public:

    void didSwitch(SrvState state) override;
    void didReceive(const string &packet) override;


    //
    // Handling requests
    //

private:

    void process(const string &packet);
    void sendError(const nlohmann::json &id, long code, const string &message);
};

}
