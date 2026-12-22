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
/// @file

#pragma once

#include "BasicTypes.h"

namespace tiara {

//
// Enumerations
//

/// Configuration option
enum class Opt : long
{
    // Host
    HOST_REFRESH_RATE,      ///< Video refresh rate of the host display
    HOST_SAMPLE_RATE,       ///< Host audio sample rate
    HOST_TEX_FORMAT,        ///< Texture format
    HOST_FRAMEBUF_WIDTH,    ///< Current width of the emulator window
    HOST_FRAMEBUF_HEIGHT,   ///< Current height of the emulator window

    // Atari
    ATARI_WARP_MODE,          ///< Warp activation mode
    ATARI_VSYNC,              ///< Derive the frame rate to the VSYNC signal
    ATARI_SPEED_BOOST,        ///< Speed adjustment in percent
    ATARI_RUN_AHEAD,          ///< Number of run-ahead frames

    // CPU
    DASM_NUMBERS,           ///< Disassembler number format

    // TIA
    TIA_REVISION,           ///< Chip revision (defines the video standard)
    TIA_AUTO_DETECT,        ///< Choose the video standard based on the picture height
    TIA_COLLISIONS,         ///< Enabled collision checks
    TIA_REG_LOCK,           ///< Write-protected registers
    TIA_REG_WATCH,          ///< Registers that pause the emulator when written

    // X-Ray
    XRAY_MODE,              ///< X-Ray mode (off, signals, layers, crosshairs)
    XRAY_OVERLAY,           ///< Merge the X-Ray texture into the picture
    XRAY_OVERLAY_STYLE,     ///< How the X-Ray texture is merged
    XRAY_OVERLAY_OPACITY,   ///< Opacity of the X-Ray texture
    XRAY_CUT_LAYERS,        ///< Layers to cut out (one bit per XRayLayer)
    XRAY_CHANNEL0,          ///< Show channel 0 (playfield writes)
    XRAY_CHANNEL1,          ///< Show channel 1 (player writes)
    XRAY_CHANNEL2,          ///< Show channel 2 (missile and ball writes)
    XRAY_CHANNEL3,          ///< Show channel 3 (color writes)
    XRAY_CHANNEL4,          ///< Show channel 4 (motion writes)
    XRAY_CHANNEL5,          ///< Show channel 5 (sound writes)
    XRAY_CHANNEL6,          ///< Show channel 6 (CPU wait cycles)
    XRAY_CHANNEL7,          ///< Show channel 7 (HMOVE activity)
    XRAY_CHANNEL8,          ///< Show channel 8 (blanking areas)
    XRAY_COLOR0,            ///< Color of channel 0 and layer 0 (playfield)
    XRAY_COLOR1,            ///< Color of channel 1 and layer 1 (ball)
    XRAY_COLOR2,            ///< Color of channel 2 and layer 2 (missile 0)
    XRAY_COLOR3,            ///< Color of channel 3 and layer 3 (missile 1)
    XRAY_COLOR4,            ///< Color of channel 4 and layer 4 (player 0)
    XRAY_COLOR5,            ///< Color of channel 5 and layer 5 (player 1)
    XRAY_COLOR6,            ///< Color of channel 6 and layer 6 (background)
    XRAY_COLOR7,            ///< Color of channel 7
    XRAY_COLOR8,            ///< Color of channel 8
    XRAY_COMPOSITOR,        ///< Who merges the X-Ray texture into the picture

    // Audio port
    AUD_VOL0,               ///< Volume of the first channel
    AUD_VOL1,               ///< Volume of the second channel
    AUD_PAN0,               ///< Stereo position of the first channel
    AUD_PAN1,               ///< Stereo position of the second channel
    AUD_VOL_L,              ///< Master volume (left)
    AUD_VOL_R,              ///< Master volume (right)
    AUD_BUFFER_SIZE,        ///< Capacity of the output buffer
    AUD_ASR,                ///< Adaptive sample rate
    AUD_SAMPLING,           ///< Sampling method

    // Video port
    VID_WHITE_NOISE,        ///< Generate white-noise when switched off

    // Monitor
    MON_PALETTE,            ///< Color palette
    MON_BRIGHTNESS,         ///< Brightness
    MON_CONTRAST,           ///< Contrast
    MON_SATURATION,         ///< Color saturation
    MON_HCENTER,            ///< Horizontal centering
    MON_VCENTER,            ///< Vertical centering
    MON_HZOOM,              ///< Horizontal zoom
    MON_VZOOM,              ///< Vertical zoom
    MON_UPSCALER,           ///< Pixel upscaler
    MON_BLUR,               ///< Blur enable
    MON_BLUR_RADIUS,        ///< Blur radius
    MON_BLOOM,              ///< Bloom enable
    MON_BLOOM_RADIUS,       ///< Bloom radius
    MON_BLOOM_BRIGHTNESS,   ///< Bloom brightness
    MON_BLOOM_WEIGHT,       ///< Bloom weight
    MON_DOTMASK,            ///< Dotmask pattern
    MON_DOTMASK_BRIGHTNESS, ///< Dotmask brightness
    MON_SCANLINES,          ///< Scanline mode
    MON_SCANLINE_BRIGHTNESS,///< Scanline brightness
    MON_SCANLINE_WEIGHT,    ///< Scanline weight
    MON_DISALIGNMENT,       ///< Cathode ray disalignment enable
    MON_DISALIGNMENT_H,     ///< Horizontal cathode ray disalignment
    MON_DISALIGNMENT_V,     ///< Vertical cathode ray disalignment

    // PIA
    MEM_INIT_PATTERN,       ///< Ram initialization pattern
    MEM_HEATMAP,            ///< Memory heatmap

    // Control ports
    PORT_DEVICE,            ///< Connected device
    PORT_AUTO_DETECT,       ///< Connect the device that matches the cartridge

    // Joystick
    AUTOFIRE,               ///< Autofire status [on/off]
    AUTOFIRE_BURSTS,        ///< Burst mode (on/off)
    AUTOFIRE_BULLETS,       ///< Number of bullets per burst
    AUTOFIRE_DELAY,         ///< Delay between two shots [frames]

    // Logic analyzer
    LA_CONNECT,             ///< Record signals
    LA_PROBE0,              ///< Signal of the first channel
    LA_PROBE1,              ///< Signal of the second channel
    LA_PROBE2,              ///< Signal of the third channel
    LA_PROBE3,              ///< Signal of the fourth channel
    LA_ADDR0,               ///< Probed address of the first channel
    LA_ADDR1,               ///< Probed address of the second channel
    LA_ADDR2,               ///< Probed address of the third channel
    LA_ADDR3,               ///< Probed address of the fourth channel

    // Remote server
    SRV_ENABLE,             ///< Server enable status
    SRV_PORT,               ///< Server port
    SRV_TRANSPORT,          ///< Server transport protocol
    SRV_VERBOSE,            ///< Verbose mode

    // Regression tester
    DBG_WATCHDOG,           ///< Watchdog delay in CPU cycles

    COUNT                   ///< Sentinel: the number of options (not an option)
};

struct OptEnum : utl::Reflectable<OptEnum, Opt> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(Opt::DBG_WATCHDOG);

    static const char *_key(Opt value)
    {
        switch (value) {

            case Opt::HOST_REFRESH_RATE:        return "HOST.REFRESH_RATE";
            case Opt::HOST_SAMPLE_RATE:         return "HOST.SAMPLE_RATE";
            case Opt::HOST_TEX_FORMAT:          return "HOST.TEX_FORMAT";
            case Opt::HOST_FRAMEBUF_WIDTH:      return "HOST.FRAMEBUF_WIDTH";
            case Opt::HOST_FRAMEBUF_HEIGHT:     return "HOST.FRAMEBUF_HEIGHT";
    
            case Opt::ATARI_WARP_MODE:            return "ATARI.WARP_MODE";
            case Opt::ATARI_VSYNC:                return "ATARI.VSYNC";
            case Opt::ATARI_SPEED_BOOST:          return "ATARI.SPEED_BOOST";
            case Opt::ATARI_RUN_AHEAD:            return "ATARI.RUN_AHEAD";
    
            case Opt::DASM_NUMBERS:             return "CPU.DASM_NUMBERS";

            case Opt::TIA_REVISION:             return "TIA.REVISION";
            case Opt::TIA_AUTO_DETECT:          return "TIA.AUTO_DETECT";
            case Opt::TIA_COLLISIONS:           return "TIA.COLLISIONS";
            case Opt::TIA_REG_LOCK:             return "TIA.REG_LOCK";
            case Opt::TIA_REG_WATCH:            return "TIA.REG_WATCH";

            case Opt::XRAY_MODE:                return "XRAY.MODE";
            case Opt::XRAY_OVERLAY:             return "XRAY.OVERLAY";
            case Opt::XRAY_OVERLAY_STYLE:       return "XRAY.OVERLAY_STYLE";
            case Opt::XRAY_OVERLAY_OPACITY:     return "XRAY.OVERLAY_OPACITY";
            case Opt::XRAY_CUT_LAYERS:          return "XRAY.CUT_LAYERS";
            case Opt::XRAY_CHANNEL0:            return "XRAY.CHANNEL0";
            case Opt::XRAY_CHANNEL1:            return "XRAY.CHANNEL1";
            case Opt::XRAY_CHANNEL2:            return "XRAY.CHANNEL2";
            case Opt::XRAY_CHANNEL3:            return "XRAY.CHANNEL3";
            case Opt::XRAY_CHANNEL4:            return "XRAY.CHANNEL4";
            case Opt::XRAY_CHANNEL5:            return "XRAY.CHANNEL5";
            case Opt::XRAY_CHANNEL6:            return "XRAY.CHANNEL6";
            case Opt::XRAY_CHANNEL7:            return "XRAY.CHANNEL7";
            case Opt::XRAY_CHANNEL8:            return "XRAY.CHANNEL8";
            case Opt::XRAY_COLOR0:              return "XRAY.COLOR0";
            case Opt::XRAY_COLOR1:              return "XRAY.COLOR1";
            case Opt::XRAY_COLOR2:              return "XRAY.COLOR2";
            case Opt::XRAY_COLOR3:              return "XRAY.COLOR3";
            case Opt::XRAY_COLOR4:              return "XRAY.COLOR4";
            case Opt::XRAY_COLOR5:              return "XRAY.COLOR5";
            case Opt::XRAY_COLOR6:              return "XRAY.COLOR6";
            case Opt::XRAY_COLOR7:              return "XRAY.COLOR7";
            case Opt::XRAY_COLOR8:              return "XRAY.COLOR8";
            case Opt::XRAY_COMPOSITOR:          return "XRAY.COMPOSITOR";

            case Opt::AUD_VOL0:                 return "AUD.VOL0";
            case Opt::AUD_VOL1:                 return "AUD.VOL1";
            case Opt::AUD_PAN0:                 return "AUD.PAN0";
            case Opt::AUD_PAN1:                 return "AUD.PAN1";
            case Opt::AUD_VOL_L:                return "AUD.VOL_L";
            case Opt::AUD_VOL_R:                return "AUD.VOL_R";
            case Opt::AUD_BUFFER_SIZE:          return "AUD.BUFFER_SIZE";
            case Opt::AUD_ASR:                  return "AUD.ASR";
            case Opt::AUD_SAMPLING:             return "AUD.SAMPLING";

            case Opt::VID_WHITE_NOISE:          return "VID.WHITE_NOISE";

            case Opt::MON_PALETTE:              return "MON.PALETTE";
            case Opt::MON_BRIGHTNESS:           return "MON.BRIGHTNESS";
            case Opt::MON_CONTRAST:             return "MON.CONTRAST";
            case Opt::MON_SATURATION:           return "MON.SATURATION";
            case Opt::MON_HCENTER:              return "MON.HCENTER";
            case Opt::MON_VCENTER:              return "MON.VCENTER";
            case Opt::MON_HZOOM:                return "MON.HZOOM";
            case Opt::MON_VZOOM:                return "MON.VZOOM";
            case Opt::MON_UPSCALER:             return "MON.UPSCALER";
            case Opt::MON_BLUR:                 return "MON.BLUR";
            case Opt::MON_BLUR_RADIUS:          return "MON.BLUR_RADIUS";
            case Opt::MON_BLOOM:                return "MON.BLOOM";
            case Opt::MON_BLOOM_RADIUS:         return "MON.BLOOM_RADIUS";
            case Opt::MON_BLOOM_BRIGHTNESS:     return "MON.BLOOM_BRIGHTNESS";
            case Opt::MON_BLOOM_WEIGHT:         return "MON.BLOOM_WEIGHT";
            case Opt::MON_DOTMASK:              return "MON.DOTMASK";
            case Opt::MON_DOTMASK_BRIGHTNESS:   return "MON.DOTMASK_BRIGHTNESS";
            case Opt::MON_SCANLINES:            return "MON.SCANLINES";
            case Opt::MON_SCANLINE_BRIGHTNESS:  return "MON.SCANLINE_BRIGHTNESS";
            case Opt::MON_SCANLINE_WEIGHT:      return "MON.SCANLINE_WEIGHT";
            case Opt::MON_DISALIGNMENT:         return "MON.DISALIGNMENT";
            case Opt::MON_DISALIGNMENT_H:       return "MON.DISALIGNMENT_H";
            case Opt::MON_DISALIGNMENT_V:       return "MON.DISALIGNMENT_V";

            case Opt::MEM_INIT_PATTERN:         return "MEM.INIT_PATTERN";
            case Opt::MEM_HEATMAP:              return "MEM.HEATMAP";

            case Opt::PORT_DEVICE:              return "PORT.DEVICE";
            case Opt::PORT_AUTO_DETECT:         return "PORT.AUTO_DETECT";

            case Opt::AUTOFIRE:                 return "AUTOFIRE.ENABLE";
            case Opt::AUTOFIRE_BURSTS:          return "AUTOFIRE.BURSTS";
            case Opt::AUTOFIRE_BULLETS:         return "AUTOFIRE.BULLETS";
            case Opt::AUTOFIRE_DELAY:           return "AUTOFIRE.DELAY";

            case Opt::LA_CONNECT:              return "LA.CONNECT";
            case Opt::LA_PROBE0:               return "LA.PROBE0";
            case Opt::LA_PROBE1:               return "LA.PROBE1";
            case Opt::LA_PROBE2:               return "LA.PROBE2";
            case Opt::LA_PROBE3:               return "LA.PROBE3";
            case Opt::LA_ADDR0:                return "LA.ADDR0";
            case Opt::LA_ADDR1:                return "LA.ADDR1";
            case Opt::LA_ADDR2:                return "LA.ADDR2";
            case Opt::LA_ADDR3:                return "LA.ADDR3";

            case Opt::SRV_ENABLE:               return "SRV.ENABLE";
            case Opt::SRV_PORT:                 return "SRV.PORT";
            case Opt::SRV_TRANSPORT:            return "SRV.TRANSPORT";
            case Opt::SRV_VERBOSE:              return "SRV.VERBOSE";

            case Opt::DBG_WATCHDOG:             return "DBG.WATCHDOG";

            case Opt::COUNT:                    return "???";
        }
        return "???";
    }

    static const char *help(Opt value)
    {
        switch (value) {

            case Opt::HOST_REFRESH_RATE:        return "Host video refresh rate";
            case Opt::HOST_SAMPLE_RATE:         return "Host audio sample rate";
            case Opt::HOST_TEX_FORMAT:          return "Texture format";
            case Opt::HOST_FRAMEBUF_WIDTH:      return "Window width";
            case Opt::HOST_FRAMEBUF_HEIGHT:     return "Window height";
    
            case Opt::ATARI_WARP_MODE:            return "Warp activation";
            case Opt::ATARI_VSYNC:                return "VSYNC mode";
            case Opt::ATARI_SPEED_BOOST:          return "Speed adjustment";
            case Opt::ATARI_RUN_AHEAD:            return "Run-ahead frames";
    
            case Opt::DASM_NUMBERS:             return "Disassembler number format";

            case Opt::TIA_REVISION:             return "Chip revision";
            case Opt::TIA_AUTO_DETECT:          return "Video standard auto detection";
            case Opt::TIA_COLLISIONS:           return "Collision checking";
            case Opt::TIA_REG_LOCK:             return "Write-protected registers (bit mask)";
            case Opt::TIA_REG_WATCH:            return "Watched registers (bit mask)";

            case Opt::XRAY_MODE:                return "X-Ray mode";
            case Opt::XRAY_OVERLAY:             return "Enable X-Ray overlay";
            case Opt::XRAY_OVERLAY_STYLE:       return "Overlay style";
            case Opt::XRAY_OVERLAY_OPACITY:     return "Overlay opacity";
            case Opt::XRAY_CUT_LAYERS:          return "Cut out layers";
            case Opt::XRAY_CHANNEL0:            return "Playfield writes";
            case Opt::XRAY_CHANNEL1:            return "Player writes";
            case Opt::XRAY_CHANNEL2:            return "Missile and ball writes";
            case Opt::XRAY_CHANNEL3:            return "Color writes";
            case Opt::XRAY_CHANNEL4:            return "Motion writes";
            case Opt::XRAY_CHANNEL5:            return "Sound writes";
            case Opt::XRAY_CHANNEL6:            return "CPU wait cycles";
            case Opt::XRAY_CHANNEL7:            return "HMOVE activity";
            case Opt::XRAY_CHANNEL8:            return "Blanking areas";
            case Opt::XRAY_COLOR0:              return "Color of channel 0 and playfield layer";
            case Opt::XRAY_COLOR1:              return "Color of channel 1 and ball layer";
            case Opt::XRAY_COLOR2:              return "Color of channel 2 and missile 0 layer";
            case Opt::XRAY_COLOR3:              return "Color of channel 3 and missile 1 layer";
            case Opt::XRAY_COLOR4:              return "Color of channel 4 and player 0 layer";
            case Opt::XRAY_COLOR5:              return "Color of channel 5 and player 1 layer";
            case Opt::XRAY_COLOR6:              return "Color of channel 6 and background layer";
            case Opt::XRAY_COLOR7:              return "Color of channel 7";
            case Opt::XRAY_COLOR8:              return "Color of channel 8";
            case Opt::XRAY_COMPOSITOR:          return "X-Ray compositor";

            case Opt::AUD_VOL0:                 return "Channel 1 volume";
            case Opt::AUD_VOL1:                 return "Channel 2 volume";
            case Opt::AUD_PAN0:                 return "Channel 1 pan";
            case Opt::AUD_PAN1:                 return "Channel 2 pan";
            case Opt::AUD_VOL_L:                return "Left master volume";
            case Opt::AUD_VOL_R:                return "Right master volume";
            case Opt::AUD_BUFFER_SIZE:          return "Audio buffer capacity";
            case Opt::AUD_ASR:                  return "Adaptive sample rate";
            case Opt::AUD_SAMPLING:             return "Sampling method";

            case Opt::VID_WHITE_NOISE:          return "White noise";
    
            case Opt::MON_PALETTE:              return "Color palette";
            case Opt::MON_BRIGHTNESS:           return "Monitor brightness";
            case Opt::MON_CONTRAST:             return "Monitor contrast";
            case Opt::MON_SATURATION:           return "Monitor saturation";
            case Opt::MON_HCENTER:              return "Horizontal center";
            case Opt::MON_VCENTER:              return "Vertical center";
            case Opt::MON_HZOOM:                return "Horizontal zoom";
            case Opt::MON_VZOOM:                return "Vertical zoom";
            case Opt::MON_UPSCALER:             return "Upscaler";
            case Opt::MON_BLUR:                 return "Blur";
            case Opt::MON_BLUR_RADIUS:          return "Blur radius";
            case Opt::MON_BLOOM:                return "Bloom";
            case Opt::MON_BLOOM_RADIUS:         return "Bloom radius";
            case Opt::MON_BLOOM_BRIGHTNESS:     return "Bloom brightness";
            case Opt::MON_BLOOM_WEIGHT:         return "Bloom weight";
            case Opt::MON_DOTMASK:              return "Dotmask";
            case Opt::MON_DOTMASK_BRIGHTNESS:   return "Dotmask brightness";
            case Opt::MON_SCANLINES:            return "Scanlines";
            case Opt::MON_SCANLINE_BRIGHTNESS:  return "Scanline brightness";
            case Opt::MON_SCANLINE_WEIGHT:      return "Scanline weight";
            case Opt::MON_DISALIGNMENT:         return "Cathode rays disalignment";
            case Opt::MON_DISALIGNMENT_H:       return "Horizontal cathode ray shift";
            case Opt::MON_DISALIGNMENT_V:       return "Vertical cathode ray shift";

            case Opt::MEM_INIT_PATTERN:         return "Memory start-up pattern";
            case Opt::MEM_HEATMAP:              return "Memory heatmap";

            case Opt::PORT_DEVICE:              return "Connected device";
            case Opt::PORT_AUTO_DETECT:         return "Device auto detection";

            case Opt::AUTOFIRE:                 return "Autofire";
            case Opt::AUTOFIRE_BURSTS:          return "Burst mode";
            case Opt::AUTOFIRE_BULLETS:         return "Number of bullets per burst";
            case Opt::AUTOFIRE_DELAY:           return "Autofire delay in frames";

            case Opt::LA_CONNECT:              return "Connect the logic analyzer";
            case Opt::LA_PROBE0:               return "Probe 0";
            case Opt::LA_PROBE1:               return "Probe 1";
            case Opt::LA_PROBE2:               return "Probe 2";
            case Opt::LA_PROBE3:               return "Probe 3";
            case Opt::LA_ADDR0:                return "Address of probe 0";
            case Opt::LA_ADDR1:                return "Address of probe 1";
            case Opt::LA_ADDR2:                return "Address of probe 2";
            case Opt::LA_ADDR3:                return "Address of probe 3";

            case Opt::SRV_ENABLE:               return "Server enable status";
            case Opt::SRV_PORT:                 return "Server port";
            case Opt::SRV_TRANSPORT:            return "Server transport protocol";
            case Opt::SRV_VERBOSE:              return "Show received packets";

            case Opt::DBG_WATCHDOG:             return "Watchdog delay in CPU cycles";

            case Opt::COUNT:                    return "???";
        }
        return "???";
    }
};

/// An option value as defined by a preset.
struct OptionValue
{
    Opt option;     ///< The option to set
    i64 value;      ///< The option's value
    isize id = -1;  ///< The component to configure (-1 = all components)
};

/// A list of option values.
using OptionList = std::vector<OptionValue>;

}
