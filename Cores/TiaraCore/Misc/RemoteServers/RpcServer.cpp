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
#include "RpcServer.h"
#include "Emulator.h"
#include "json.h"
#include "utl/support.h"

namespace tiara {

using nlohmann::json;

void
RpcServer::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        os << tab("State");
        os << SrvStateEnum::key(getState()) << std::endl;
    }
}

i64
RpcServer::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::SRV_ENABLE:       return (i64)config.enable;
        case Opt::SRV_TRANSPORT:    return (i64)config.transport;
        case Opt::SRV_VERBOSE:      return (i64)config.verbose;

        default:
            fatalError;
    }
}

void
RpcServer::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::SRV_ENABLE:
        case Opt::SRV_VERBOSE:

            return;

        case Opt::SRV_TRANSPORT:

            if (!TransportProtocolEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, TransportProtocolEnum::keyList());
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
RpcServer::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::SRV_ENABLE:

            // Takes effect in update()
            config.enable = bool(value);
            return;

        case Opt::SRV_TRANSPORT:

            config.transport = TransportProtocol(value);
            return;

        case Opt::SRV_VERBOSE:

            config.verbose = bool(value);
            return;

        default:
            fatalError;
    }
}

void
RpcServer::update()
{
    /* A broken connection is left alone. It means that the process on the other
     * side is gone, and there is nobody else to talk to on the stdio transport.
     */
    if (config.enable) {
        if (getState() == SrvState::OFF) transport.start();
    } else {
        if (getState() != SrvState::OFF) transport.stop();
    }
}

void
RpcServer::send(const string &packet)
{
    if (transport.send(packet)) msgQueue.put(Msg::SRV_SEND, packet);
}

void
RpcServer::reportState()
{
    // The run-ahead instance has no client
    if (isRunAheadInstance()) return;

    auto state =
    emulator.isRunning() ? ExecState::RUNNING :
    emulator.isPaused()  ? ExecState::PAUSED  :
    emulator.isHalted()  ? ExecState::HALTED  : ExecState::OFF;

    notify("vmState", ExecStateEnum::key(state));
}

void
RpcServer::reportRVMChange(const string &kind, const string &uuid)
{
    json params = { {"kind", kind} };
    if (!uuid.empty()) params["uuid"] = uuid;

    notify("persist", nullptr);
    notify("rvmChanged", params);
}

void
RpcServer::reportRVMSwitch(const fs::path &path, const string &uuid, const string &reason)
{
    std::error_code ec;
    auto absolute = fs::absolute(path, ec);

    // JSON strings are UTF-8 on all platforms
    auto utf8 = (ec ? path : absolute).u8string();

    notify("rvmSwitched", {

        {"path", string(utf8.begin(), utf8.end())},
        {"uuid", uuid},
        {"reason", reason}
    });
}

void
RpcServer::notify(const string &method, const json &params)
{
    json packet = { {"jsonrpc", "2.0"}, {"method", method} };
    if (!params.is_null()) packet["params"] = params;

    // A notification must never disturb the caller (e.g., a state change)
    try { send(packet.dump() + "\n"); } catch (const std::exception &) { }
}

void
RpcServer::didSwitch(SrvState state)
{
    msgQueue.put(Msg::SRV_STATE, i64(state));

    // Announce the state the client may have missed
    if (state == SrvState::CONNECTED) reportState();
}

void
RpcServer::didReceive(const string &packet)
{
    if (config.verbose) retroShell << "R: " << utl::makePrintable(packet) << "\n";

    msgQueue.put(Msg::SRV_RECEIVE, packet);
    process(packet);
}

void
RpcServer::process(const string &packet)
{
    json request;

    try { request = json::parse(packet); } catch (const json::exception &) {

        sendError(nullptr, RPC::PARSE_ERROR, "Parse error: " + packet);
        return;
    }

    if (!request.is_object() || !request.contains("method") || !request["method"].is_string()) {

        sendError(nullptr, RPC::INVALID_REQUEST, "Missing 'method'");
        return;
    }

    const string method = request["method"];
    const json params = request.value("params", json());
    const json id = request.value("id", json());

    if (method == "retroshell") {

        if (!params.is_string()) {

            sendError(id, RPC::INVALID_PARAMS, "'params' must be a string");
            return;
        }

        // The handler is called once the command has been carried out
        rpcShell.asyncExec(InputLine {

            .id = 0,
            .type = InputLine::Source::RPC,
            .input = params.get<string>(),
            .completion = [this, id](const string &output, std::exception_ptr error) {

                try {

                    if (error) std::rethrow_exception(error);
                    send(json { {"jsonrpc", "2.0"}, {"result", output}, {"id", id} }.dump() + "\n");

                } catch (const std::exception &e) {

                    sendError(id, RPC::INTERNAL_ERROR, e.what());
                }
            }
        });

    } else if (method == "loadSnapshot") {

        // Notifications are never answered. A malformed one is ignored.
        try {

            auto uuid = utl::UUID::fromString(params.get<string>());
            emulator.callAsync([this, uuid]{ atari.loadSnapshot(uuid); });

        } catch (const std::exception &) { }

    } else if (method == "rvmChanged") {

        emulator.callAsync([this]{ atari.reloadManifest(); });
    }
}

void
RpcServer::sendError(const json &id, long code, const string &message)
{
    json response = {

        {"jsonrpc", "2.0"},
        {"error", {{"code", code}, {"message", message}}},
        {"id", id}
    };

    // The message may contain anything the client has sent
    try { send(response.dump(-1, ' ', false, json::error_handler_t::replace) + "\n"); } catch (const std::exception &) { }
}

}
