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
#include "Defaults.h"
#include "Atari.h"

namespace tiara {

Defaults::Defaults()
{
    setFallback(Opt::HOST_REFRESH_RATE,         60);
    setFallback(Opt::HOST_SAMPLE_RATE,          44100);
    setFallback(Opt::HOST_TEX_FORMAT,           (i64)TexFormat::RGBA);
    setFallback(Opt::HOST_FRAMEBUF_WIDTH,       0);
    setFallback(Opt::HOST_FRAMEBUF_HEIGHT,      0);

    setFallback(Opt::ATARI_WARP_MODE,             (i64)Warp::NEVER);
    setFallback(Opt::ATARI_VSYNC,                 false);
    setFallback(Opt::ATARI_SPEED_BOOST,           100);
    setFallback(Opt::ATARI_RUN_AHEAD,             0);

    setFallback(Opt::DASM_NUMBERS,              (i64)DasmNumbers::HEX0);

    setFallback(Opt::TIA_REVISION,              (i64)TIARevision::NTSC);
    setFallback(Opt::TIA_AUTO_DETECT,           true);
    setFallback(Opt::TIA_COLLISIONS,            0xFFFF);
    setFallback(Opt::TIA_REG_LOCK,              0);
    setFallback(Opt::TIA_REG_WATCH,             0);

    setFallback(Opt::XRAY_MODE,                 (i64)XRayMode::NONE);
    setFallback(Opt::XRAY_OVERLAY,              false);
    setFallback(Opt::XRAY_OVERLAY_STYLE,        (i64)XRayDisplayMode::FG_LAYER);
    setFallback(Opt::XRAY_OVERLAY_OPACITY,      0x80);
    setFallback(Opt::XRAY_CUT_LAYERS,           0);
    setFallback(Opt::XRAY_CHANNEL0,             true);
    setFallback(Opt::XRAY_CHANNEL1,             true);
    setFallback(Opt::XRAY_CHANNEL2,             true);
    setFallback(Opt::XRAY_CHANNEL3,             true);
    setFallback(Opt::XRAY_CHANNEL4,             true);
    setFallback(Opt::XRAY_CHANNEL5,             true);
    setFallback(Opt::XRAY_CHANNEL6,             true);
    setFallback(Opt::XRAY_CHANNEL7,             true);
    setFallback(Opt::XRAY_CHANNEL8,             true);
    setFallback(Opt::XRAY_COLOR0,               GpuColor<TexelFormat::ABGR>(0x40, 0x80, 0xFF).rawValue);
    setFallback(Opt::XRAY_COLOR1,               GpuColor<TexelFormat::ABGR>(0xFF, 0x40, 0x40).rawValue);
    setFallback(Opt::XRAY_COLOR2,               GpuColor<TexelFormat::ABGR>(0xFF, 0xC0, 0x00).rawValue);
    setFallback(Opt::XRAY_COLOR3,               GpuColor<TexelFormat::ABGR>(0xFF, 0xFF, 0x00).rawValue);
    setFallback(Opt::XRAY_COLOR4,               GpuColor<TexelFormat::ABGR>(0x00, 0xFF, 0x00).rawValue);
    setFallback(Opt::XRAY_COLOR5,               GpuColor<TexelFormat::ABGR>(0xFF, 0x00, 0xFF).rawValue);
    setFallback(Opt::XRAY_COLOR6,               GpuColor<TexelFormat::ABGR>(0x00, 0xC0, 0xC0).rawValue);
    setFallback(Opt::XRAY_COLOR7,               GpuColor<TexelFormat::ABGR>(0xFF, 0x80, 0x00).rawValue);
    setFallback(Opt::XRAY_COLOR8,               GpuColor<TexelFormat::ABGR>(0x60, 0x60, 0x60).rawValue);
    setFallback(Opt::XRAY_COMPOSITOR,           (i64)XRayCompositor::CPU);

    setFallback(Opt::AUD_VOL0,                  100);
    setFallback(Opt::AUD_VOL1,                  100);
    setFallback(Opt::AUD_PAN0,                  0);
    setFallback(Opt::AUD_PAN1,                  0);
    setFallback(Opt::AUD_VOL_L,                 50);
    setFallback(Opt::AUD_VOL_R,                 50);
    setFallback(Opt::AUD_BUFFER_SIZE,           4096);
    setFallback(Opt::AUD_ASR,                   true);
    setFallback(Opt::AUD_SAMPLING,              (i64)SamplingMethod::AVERAGE);

    setFallback(Opt::VID_WHITE_NOISE,           true);

    setFallback(Opt::MON_PALETTE,               (i64)Palette::COLOR);
    setFallback(Opt::MON_BRIGHTNESS,            50);
    setFallback(Opt::MON_CONTRAST,              100);
    setFallback(Opt::MON_SATURATION,            50);
    setFallback(Opt::MON_HCENTER,               0);
    setFallback(Opt::MON_VCENTER,               0);
    setFallback(Opt::MON_HZOOM,                 55);
    setFallback(Opt::MON_VZOOM,                 0);
    setFallback(Opt::MON_UPSCALER,              (i64)Upscaler::NONE);
    setFallback(Opt::MON_BLUR,                  true);
    setFallback(Opt::MON_BLUR_RADIUS,           0);
    setFallback(Opt::MON_BLOOM,                 false);
    setFallback(Opt::MON_BLOOM_RADIUS,          200);
    setFallback(Opt::MON_BLOOM_BRIGHTNESS,      200);
    setFallback(Opt::MON_BLOOM_WEIGHT,          100);
    setFallback(Opt::MON_DOTMASK,               (i64)Dotmask::NONE);
    setFallback(Opt::MON_DOTMASK_BRIGHTNESS,    550);
    setFallback(Opt::MON_SCANLINES,             (i64)Scanlines::NONE);
    setFallback(Opt::MON_SCANLINE_BRIGHTNESS,   550);
    setFallback(Opt::MON_SCANLINE_WEIGHT,       110);
    setFallback(Opt::MON_DISALIGNMENT,          0);
    setFallback(Opt::MON_DISALIGNMENT_H,        250);
    setFallback(Opt::MON_DISALIGNMENT_V,        250);

    setFallback(Opt::MEM_INIT_PATTERN,          (i64)RamPattern::RANDOM);

    setFallback(Opt::PORT_DEVICE,               (i64)ControlPortDevice::JOYSTICK);
    setFallback(Opt::PORT_AUTO_DETECT,          true);

    setFallback(Opt::AUTOFIRE,                  false);
    setFallback(Opt::AUTOFIRE_BURSTS,           false);
    setFallback(Opt::AUTOFIRE_BULLETS,          3);
    setFallback(Opt::AUTOFIRE_DELAY,            5);

    setFallback(Opt::LA_CONNECT,                false);
    setFallback(Opt::LA_PROBE0,                 (i64)Probe::NONE);
    setFallback(Opt::LA_PROBE1,                 (i64)Probe::NONE);
    setFallback(Opt::LA_PROBE2,                 (i64)Probe::NONE);
    setFallback(Opt::LA_PROBE3,                 (i64)Probe::NONE);
    setFallback(Opt::LA_ADDR0,                  0);
    setFallback(Opt::LA_ADDR1,                  0);
    setFallback(Opt::LA_ADDR2,                  0);
    setFallback(Opt::LA_ADDR3,                  0);

    setFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::RSH });
    setFallback(Opt::SRV_PORT,                  8081,                   { (i64)ServerType::RSH });
    setFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::RSH });
    setFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::RSH });

    setFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::RPC });
    setFallback(Opt::SRV_PORT,                  8082,                   { (i64)ServerType::RPC });
    setFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::TCP, { (i64)ServerType::RPC });
    setFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::RPC });

    setFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::PROM });
    setFallback(Opt::SRV_PORT,                  8084,                   { (i64)ServerType::PROM });
    setFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::HTTP, { (i64)ServerType::PROM });
    setFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::PROM });

    setFallback(Opt::SRV_ENABLE,                false,                  { (i64)ServerType::MCP });
    setFallback(Opt::SRV_PORT,                  8085,                   { (i64)ServerType::MCP });
    setFallback(Opt::SRV_TRANSPORT,             (i64)TransportProtocol::HTTP, { (i64)ServerType::MCP });
    setFallback(Opt::SRV_VERBOSE,               false,                  { (i64)ServerType::MCP });
}

void
Defaults::_dump(Category category, std::ostream &os) const
{
    SYNCHRONIZED

    using namespace utl;
    
    for (const auto &it: fallbacks) {

        const string key = it.first;

        if (values.contains(key)) {

            os << tab(key);
            os << values.at(key) << std::endl;

        } else {

            os << tab(key);
            os << fallbacks.at(key) << " (Default)" << std::endl;
        }
    }
}

void
Defaults::load(const fs::path &path)
{
    auto fs = std::ifstream(path, std::ifstream::binary);

    if (!fs.is_open()) {
        throw IOError(IOError::FILE_NOT_FOUND, path);
    }

    logmsg(LOG_DEF, "Loading user defaults from %s...\n", path.string().c_str());
    load(fs);
}

void
Defaults::load(std::ifstream &stream)
{
    std::stringstream ss;
    ss << stream.rdbuf();

    load(ss);
}

void
Defaults::load(std::stringstream &stream)
{
    {   SYNCHRONIZED

        isize line = 0;
        isize accepted = 0;
        isize skipped = 0;
        string input;
        string section;

        logmsg(LOG_DEF, "Loading user defaults from string stream...\n");

        while(std::getline(stream, input)) {

            line++;

            // Remove white spaces
            utl::trim(input);

            // Ignore empty lines
            if (input == "") continue;

            // Ignore comments
            if (input.substr(0,1) == "#") continue;

            // Check if this line contains a section marker
            if (input.front() == '[' && input.back() == ']') {

                // Extract the section name
                section = input.substr(1, input.size() - 2);
                continue;
            }

            // Check if this line is a key-value pair
            if (auto pos = input.find("="); pos != std::string::npos) {

                auto key = input.substr(0, pos);
                auto value = input.substr(pos + 1, std::string::npos);

                // Remove white spaces
                utl::trim(key);
                utl::trim(value);

                // Assemble the key
                auto delimiter = section.empty() ? "" : ".";
                key = section + delimiter + key;

                // Check if the key is a known key
                if (!fallbacks.contains(key)) {

                    logmsg(LOG_WARN, "Ignoring invalid key %s = %s\n", key.c_str(), value.c_str());
                    skipped++;
                    continue;
                }

                // Add the key-value pair
                values[key] = value;
                accepted++;
                continue;
            }

            throw CoreError(CoreError::SYNTAX, line);
        }

        if (accepted || skipped) {
            logmsg(LOG_DEF, "%ld keys accepted, %ld ignored\n", accepted, skipped);
        }
    }
}

void
Defaults::save(const fs::path &path)
{
    auto fs = std::ofstream(path, std::ofstream::binary);

    if (!fs.is_open()) {
        throw IOError(IOError::FILE_CANT_WRITE);
    }

    save(fs);
}

void
Defaults::save(std::ofstream &stream)
{
    std::stringstream ss;
    save(ss);

    stream << ss.rdbuf();
}

void
Defaults::save(std::stringstream &stream)
{
    {   SYNCHRONIZED

        logmsg(LOG_DEF, "Saving user defaults...\n");

        std::map <string, std::map <string, string>> groups;

        // Write header
        stream << "# Tiara " << Atari::build() << std::endl;
        stream << "# dirkwhoffmann.github.io/tiara" << std::endl;
        stream << std::endl;

        // Iterate through all known keys
        for (const auto &it: fallbacks) {

            auto key = it.first;
            auto value = getRaw(key);

            // Check if the key belongs to a group
            if (auto pos = key.find('.'); pos == std::string::npos) {

                // Write ungrouped keys immediately
                stream << key << "=" << value << std::endl;

            } else {

                // Save the key temporarily
                auto prefix = key.substr(0, pos);
                auto suffix = key.substr(pos + 1, string::npos);
                groups[prefix][suffix] = value;
            }
        }

        // Write all groups
        for (const auto &[group, values]: groups) {

            stream << std::endl << "[" << group << "]" << std::endl;

            for (const auto &[key, value]: values) {

                stream << key << "=" << value << std::endl;
            }
        }
    }
}

string
Defaults::getRaw(const string &key) const
{
    SYNCHRONIZED

    if (values.contains(key)) return values.at(key);
    if (fallbacks.contains(key)) return fallbacks.at(key);

    throw CoreError(CoreError::INVALID_KEY, key);
}

i64
Defaults::get(const string &key) const
{
    auto value = getRaw(key);

    try {

        return i64(std::stoll(value));

    } catch (...) {

        logmsg(LOG_WARN, "Can't parse value %s\n", key.c_str());
        return 0;
    }
}

i64
Defaults::get(Opt option, isize nr) const
{
    try {

        return get(string(OptEnum::fullKey(option)) + std::to_string(nr));

    } catch (...) {

        return get(string(OptEnum::fullKey(option)));
    }
}

string
Defaults::getFallbackRaw(const string &key) const
{
    SYNCHRONIZED

    if (fallbacks.contains(key)) return fallbacks.at(key);

    throw CoreError(CoreError::INVALID_KEY, key);
}

i64
Defaults::getFallback(const string &key) const
{
    auto value = getFallbackRaw(key);

    try {

        return i64(std::stoll(value));

    } catch (...) {

        logmsg(LOG_WARN, "Can't parse value %s\n", key.c_str());
        return 0;
    }
}

i64
Defaults::getFallback(Opt option, isize nr) const
{
    try {

        return getFallback(string(OptEnum::fullKey(option)) + std::to_string(nr));

    } catch (...) {

        return getFallback(string(OptEnum::fullKey(option)));
    }
}

void
Defaults::set(const string &key, const string &value)
{
    {   SYNCHRONIZED

        logmsg(LOG_DEF, "%s = %s\n", key.c_str(), value.c_str());

        if (!fallbacks.contains(key)) {

            logmsg(LOG_WARN, "Invalid key: %s\n", key.c_str());
            assert(false);
            throw CoreError(CoreError::INVALID_KEY, key);
        }

        values[key] = value;
    }
}

void
Defaults::set(Opt option, const string &value)
{
    set(OptEnum::fullKey(option), value);
}

void
Defaults::set(Opt option, const string &value, std::vector <isize> objids)
{
    auto key = string(OptEnum::fullKey(option));

    for (auto &nr : objids) {
        set(key + std::to_string(nr), value);
    }
}

void
Defaults::set(Opt option, i64 value)
{
    set(option, std::to_string(value));
}

void
Defaults::set(Opt option, i64 value, std::vector <isize> objids)
{
    set(option, std::to_string(value), objids);
}

void
Defaults::setFallback(const string &key, const string &value)
{
    {   SYNCHRONIZED

        // logmsg(LOG_DEF, "Fallback: %s = %s\n", key.c_str(), value.c_str());
        fallbacks[key] = value;
    }
}

void
Defaults::setFallback(Opt option, const string &value)
{
    setFallback(OptEnum::fullKey(option), value);
}

void
Defaults::setFallback(Opt option, const string &value, std::vector <isize> objids)
{
    auto key = string(OptEnum::fullKey(option));

    for (auto &nr : objids) {
        setFallback(key + std::to_string(nr), value);
    }
}

void
Defaults::setFallback(Opt option, i64 value)
{
    setFallback(option, std::to_string(value));
}

void
Defaults::setFallback(Opt option, i64 value, std::vector <isize> objids)
{
    setFallback(option, std::to_string(value), objids);
}

void
Defaults::remove()
{
    {   SYNCHRONIZED

        values.clear();
    }
}

void
Defaults::remove(const string &key)
{
    {   SYNCHRONIZED

        if (!fallbacks.contains(key)) {

            logmsg(LOG_WARN, "Invalid key: %s\n", key.c_str());
            assert(false);
            throw CoreError(CoreError::INVALID_KEY, key);
        }
        if (values.contains(key)) {
            values.erase(key);
        }
    }
}

void
Defaults::remove(Opt option)
{
    remove(string(OptEnum::fullKey(option)));
}

void
Defaults::remove(Opt option, std::vector <isize> nrs)
{
    for (auto &nr : nrs) {
        remove(string(OptEnum::fullKey(option)) + std::to_string(nr));
    }
}

}
