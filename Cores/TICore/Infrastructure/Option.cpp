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
#include "Option.h"
#include <sstream>
#include "HostTypes.h"
#include "LogicAnalyzerTypes.h"
#include "AtariTypes.h"
#include "ControlPortTypes.h"
#include "CPUTypes.h"
#include "MonitorTypes.h"
#include "PIATypes.h"
#include "AudioPortTypes.h"
#include "RemoteManagerTypes.h"
#include "TIATypes.h"
#include "XRayTypes.h"
#include "CoreError.h"

namespace tiara {

std::unique_ptr<OptionParser>
OptionParser::create(Opt opt, i64 arg)
{
    auto enumParser = [&]<class T, typename E>() { return std::unique_ptr<EnumParser<T,E>>(new EnumParser<T,E>(opt, arg)); };
    auto boolParser = [&]() { return std::unique_ptr<BoolParser>(new BoolParser(opt, arg)); };
    auto numParser  = [&](string unit = "") { return std::unique_ptr<NumParser>(new NumParser(opt, arg, unit)); };
    auto hexParser  = [&](string unit = "") { return std::unique_ptr<HexParser>(new HexParser(opt, arg, unit)); };

    switch (opt) {

        case Opt::HOST_SAMPLE_RATE:          return numParser(" Hz");
        case Opt::HOST_REFRESH_RATE:         return numParser(" fps");
        case Opt::HOST_TEX_FORMAT:           return enumParser.template operator()<TexFormatEnum,TexFormat>();
        case Opt::HOST_FRAMEBUF_WIDTH:       return numParser(" pixels");
        case Opt::HOST_FRAMEBUF_HEIGHT:      return numParser(" pixels");

        case Opt::ATARI_WARP_MODE:             return enumParser.template operator()<WarpEnum,Warp>();
        case Opt::ATARI_VSYNC:                 return boolParser();
        case Opt::ATARI_SPEED_BOOST:           return numParser("%");
        case Opt::ATARI_RUN_AHEAD:             return numParser(" frames");

        case Opt::DASM_NUMBERS:              return enumParser.template operator()<DasmNumbersEnum,DasmNumbers>();

        case Opt::TIA_REVISION:              return enumParser.template operator()<TIARevisionEnum,TIARevision>();
        case Opt::TIA_AUTO_DETECT:           return boolParser();
        case Opt::TIA_COLLISIONS:            return hexParser();
        case Opt::TIA_REG_LOCK:              return hexParser();
        case Opt::TIA_REG_WATCH:             return hexParser();

        case Opt::XRAY_MODE:                 return enumParser.template operator()<XRayModeEnum,XRayMode>();
        case Opt::XRAY_OVERLAY:              return boolParser();
        case Opt::XRAY_OVERLAY_STYLE:        return enumParser.template operator()<XRayDisplayModeEnum,XRayDisplayMode>();
        case Opt::XRAY_OVERLAY_OPACITY:      return numParser();
        case Opt::XRAY_CUT_LAYERS:           return hexParser();
        case Opt::XRAY_CHANNEL0:             return boolParser();
        case Opt::XRAY_CHANNEL1:             return boolParser();
        case Opt::XRAY_CHANNEL2:             return boolParser();
        case Opt::XRAY_CHANNEL3:             return boolParser();
        case Opt::XRAY_CHANNEL4:             return boolParser();
        case Opt::XRAY_CHANNEL5:             return boolParser();
        case Opt::XRAY_CHANNEL6:             return boolParser();
        case Opt::XRAY_CHANNEL7:             return boolParser();
        case Opt::XRAY_CHANNEL8:             return boolParser();
        case Opt::XRAY_COLOR0:               return numParser();
        case Opt::XRAY_COLOR1:               return numParser();
        case Opt::XRAY_COLOR2:               return numParser();
        case Opt::XRAY_COLOR3:               return numParser();
        case Opt::XRAY_COLOR4:               return numParser();
        case Opt::XRAY_COLOR5:               return numParser();
        case Opt::XRAY_COLOR6:               return numParser();
        case Opt::XRAY_COLOR7:               return numParser();
        case Opt::XRAY_COLOR8:               return numParser();
        case Opt::XRAY_COMPOSITOR:           return enumParser.template operator()<XRayCompositorEnum,XRayCompositor>();

        case Opt::AUD_VOL0:                  return numParser("%");
        case Opt::AUD_VOL1:                  return numParser("%");
        case Opt::AUD_PAN0:                  return numParser();
        case Opt::AUD_PAN1:                  return numParser();
        case Opt::AUD_VOL_L:                 return numParser("%");
        case Opt::AUD_VOL_R:                 return numParser("%");
        case Opt::AUD_BUFFER_SIZE:           return numParser(" samples");
        case Opt::AUD_ASR:                   return boolParser();
        case Opt::AUD_SAMPLING:              return enumParser.template operator()<SamplingMethodEnum,SamplingMethod>();

        case Opt::VID_WHITE_NOISE:           return boolParser();
            
        case Opt::MON_PALETTE:               return enumParser.template operator()<PaletteEnum,Palette>();
        case Opt::MON_BRIGHTNESS:            return numParser("%");
        case Opt::MON_CONTRAST:              return numParser("%");
        case Opt::MON_SATURATION:            return numParser("%");
        case Opt::MON_HCENTER:               return numParser();
        case Opt::MON_VCENTER:               return numParser();
        case Opt::MON_HZOOM:                 return numParser();
        case Opt::MON_VZOOM:                 return numParser();
        case Opt::MON_UPSCALER:              return enumParser.template operator()<UpscalerEnum,Upscaler>();
        case Opt::MON_BLUR:                  return boolParser();
        case Opt::MON_BLUR_RADIUS:           return numParser();
        case Opt::MON_BLOOM:                 return boolParser();
        case Opt::MON_BLOOM_RADIUS:          return numParser();
        case Opt::MON_BLOOM_BRIGHTNESS:      return numParser();
        case Opt::MON_BLOOM_WEIGHT:          return numParser();
        case Opt::MON_DOTMASK:               return enumParser.template operator()<DotmaskEnum,Dotmask>();
        case Opt::MON_DOTMASK_BRIGHTNESS:    return numParser();
        case Opt::MON_SCANLINES:             return enumParser.template operator()<ScanlinesEnum,Scanlines>();
        case Opt::MON_SCANLINE_BRIGHTNESS:   return numParser();
        case Opt::MON_SCANLINE_WEIGHT:       return numParser();
        case Opt::MON_DISALIGNMENT:          return boolParser();
        case Opt::MON_DISALIGNMENT_H:        return numParser();
        case Opt::MON_DISALIGNMENT_V:        return numParser();

        case Opt::MEM_INIT_PATTERN:          return enumParser.template operator()<RamPatternEnum,RamPattern>();
        case Opt::MEM_HEATMAP:               return boolParser();

        case Opt::PORT_DEVICE:               return enumParser.template operator()<ControlPortDeviceEnum,ControlPortDevice>();
        case Opt::PORT_AUTO_DETECT:          return boolParser();

        case Opt::AUTOFIRE:                  return boolParser();
        case Opt::AUTOFIRE_BURSTS:           return boolParser();
        case Opt::AUTOFIRE_BULLETS:          return numParser(" bullets");
        case Opt::AUTOFIRE_DELAY:            return numParser(" frames");

        case Opt::LA_CONNECT:                return boolParser();
        case Opt::LA_PROBE0:                 return enumParser.template operator()<ProbeEnum,Probe>();
        case Opt::LA_PROBE1:                 return enumParser.template operator()<ProbeEnum,Probe>();
        case Opt::LA_PROBE2:                 return enumParser.template operator()<ProbeEnum,Probe>();
        case Opt::LA_PROBE3:                 return enumParser.template operator()<ProbeEnum,Probe>();
        case Opt::LA_ADDR0:                  return hexParser();
        case Opt::LA_ADDR1:                  return hexParser();
        case Opt::LA_ADDR2:                  return hexParser();
        case Opt::LA_ADDR3:                  return hexParser();

        case Opt::SRV_ENABLE:                return boolParser();
        case Opt::SRV_PORT:                  return numParser();
        case Opt::SRV_TRANSPORT:             return enumParser.template operator()<TransportProtocolEnum,TransportProtocol>();
        case Opt::SRV_VERBOSE:               return boolParser();

        case Opt::DBG_WATCHDOG:              return numParser();

        default:
            fatalError;
    }
}

i64 
OptionParser::parse(Opt opt, const string &arg)
{
    return create(opt)->parse(arg);
}

std::vector<std::pair<string, long>>
OptionParser::pairs(Opt opt)
{
    return create(opt)->pairs();
}

string
OptionParser::asPlainString(Opt opt, i64 arg)
{
    return create(opt, arg)->asPlainString();
}

string
OptionParser::asString(Opt opt, i64 arg)
{
    return create(opt, arg)->asString();
}

string
OptionParser::keyList(Opt opt)
{
    return create(opt)->keyList();
}

string
OptionParser::argList(Opt opt)
{
    return create(opt)->argList();
}

string
OptionParser::help(Opt opt, i64 arg)
{
    return create(opt)->help(arg);
}

string
HexParser::asPlainString()
{
    std::stringstream ss;
    ss << std::hex << "0x" << std::setw(4) << std::setfill('0') << arg;

    return ss.str();
}

}
