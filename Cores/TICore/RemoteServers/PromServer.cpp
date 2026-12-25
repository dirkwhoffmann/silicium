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
#include "PromServer.h"
#include "Emulator.h"
#include "httplib.h"
#include <thread>

namespace tiara {

void
PromServer::_initialize()
{
    config.transport = TransportProtocol::HTTP;
}

void
PromServer::_dump(Category category, std::ostream &os) const
{
    RemoteServer::_dump(category, os);
}

Transport &
PromServer::transport()
{
    switch (config.transport) {

        case TransportProtocol::HTTP: return http;

        default:
            fatalError;
    }
}

const Transport &
PromServer::transport() const
{
    return const_cast<PromServer *>(this)->transport();
}

bool
PromServer::isSupported(TransportProtocol protocol) const
{
    return protocol == TransportProtocol::HTTP;
}

void
PromServer::didReceive(const httplib::Request &req, httplib::Response &res)
{
    res.set_content(respond(req), "text/plain");
}

string
PromServer::respond(const httplib::Request& request)
{
    std::ostringstream output;

    auto translate = [&](const string& metric,
                         const string& help,
                         const string& type,
                         auto value,
                         const std::map<string, string>& labels = {}) {

        if (!help.empty()) {
            output << "# HELP " << metric << " " << help << "\n";
        }
        if (!metric.empty()) {
            output << "# TYPE " << metric << " " << type << "\n";
        }
        output << metric;
        if (!labels.empty()) {
            output << "{";
            bool first = true;
            for (const auto& [key,val] : labels) {
                if (!first) output << ",";
                output << key << "=\"" << val << "\"";
                first = false;
            }
            output << "}";
        }
        output << " " << value << "\n\n";
    };

    output << std::fixed << std::setprecision(4);

    {   auto stats = emulator.metrics.current();

        translate("tiara_cpu_load", "",
                  "gauge", std::to_string(stats.cpuLoad),
                  {{"component","emulator"}});

        translate("tiara_fps", "",
                  "gauge", std::to_string(stats.fps),
                  {{"component","emulator"}});

        translate("tiara_cpu_mhz", "",
                  "gauge", std::to_string(stats.mhz),
                  {{"component","emulator"}});

        translate("tiara_resyncs", "",
                  "gauge", std::to_string(stats.resyncs),
                  {{"component","emulator"}});
    }

    {   auto stats = tia.metrics.current();

        translate("tiara_wsync_halt", "",
                  "gauge", std::to_string(stats.wsyncHalt),
                  {{"component","tia"}});
    }

    {   auto stats = videoPort.metrics.current();

        translate("tiara_dropped_frames", "",
                  "gauge", std::to_string(stats.droppedFrames),
                  {{"component","video"}});
    }

    {   auto stats = audioPort.metrics.current();

        translate("tiara_audio_buffer_exceptions", "",
                  "gauge", std::to_string(stats.bufferOverflows),
                  {{"component","audio"},{"type","overflow"}});
        translate("tiara_audio_buffer_exceptions", "",
                  "gauge", std::to_string(stats.bufferUnderflows),
                  {{"component","audio"},{"type","underflow"}});

        translate("tiara_audio_samples", "",
                  "gauge", std::to_string(stats.consumedSamples),
                  {{"component","audio"},{"type","consumed"}});
        translate("tiara_audio_samples", "",
                  "gauge", std::to_string(stats.producedSamples),
                  {{"component","audio"},{"type","produced"}});

        translate("tiara_audio_fill_level", "",
                  "gauge", std::to_string(stats.fillLevel),
                  {{"component","audio"}});
    }

    return output.str();
}

}
