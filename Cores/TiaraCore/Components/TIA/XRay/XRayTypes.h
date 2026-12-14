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

#include "TIATypes.h"

namespace tiara {

//
// Enumerations
//

/// X-Ray mode
enum class XRayMode : long
{
    NONE,       ///< X-Ray is switched off
    SIGNALS,    ///< Visualizes register writes and the state of the TIA
    LAYERS,     ///< Cuts out graphics objects
    CROSSHAIRS  ///< Marks the beam position
};

struct XRayModeEnum : utl::Reflectable<XRayModeEnum, XRayMode> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(XRayMode::CROSSHAIRS);

    static const char *_key(XRayMode value)
    {
        switch (value) {

            case XRayMode::NONE:        return "NONE";
            case XRayMode::SIGNALS:     return "SIGNALS";
            case XRayMode::LAYERS:      return "LAYERS";
            case XRayMode::CROSSHAIRS:  return "CROSSHAIRS";
        }
        return "???";
    }

    static const char *help(XRayMode value)
    {
        switch (value) {

            case XRayMode::NONE:        return "Off";
            case XRayMode::SIGNALS:     return "Signal inspector";
            case XRayMode::LAYERS:      return "Layer inspector";
            case XRayMode::CROSSHAIRS:  return "Crosshairs";
        }
        return "???";
    }
};

/// Who merges the X-Ray texture into the emulator texture
enum class XRayCompositor : long
{
    CPU,        ///< The emulator does it
    GPU         ///< The host does it (e.g., in its merge shader)
};

struct XRayCompositorEnum : utl::Reflectable<XRayCompositorEnum, XRayCompositor> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(XRayCompositor::GPU);

    static const char *_key(XRayCompositor value)
    {
        switch (value) {

            case XRayCompositor::CPU:   return "CPU";
            case XRayCompositor::GPU:   return "GPU";
        }
        return "???";
    }

    static const char *help(XRayCompositor value)
    {
        switch (value) {

            case XRayCompositor::CPU:   return "Composed by the emulator";
            case XRayCompositor::GPU:   return "Composed by the host";
        }
        return "???";
    }
};

/// How the X-Ray texture is merged into the emulator texture
enum class XRayDisplayMode : long
{
    FG_LAYER,           ///< Modulate the foreground layer
    BG_LAYER,           ///< Modulate the background layer
    ODD_EVEN_LAYERS     ///< Modulate both layers
};

struct XRayDisplayModeEnum : utl::Reflectable<XRayDisplayModeEnum, XRayDisplayMode> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(XRayDisplayMode::ODD_EVEN_LAYERS);

    static const char *_key(XRayDisplayMode value)
    {
        switch (value) {

            case XRayDisplayMode::FG_LAYER:         return "FG_LAYER";
            case XRayDisplayMode::BG_LAYER:         return "BG_LAYER";
            case XRayDisplayMode::ODD_EVEN_LAYERS:  return "ODD_EVEN_LAYERS";
        }
        return "???";
    }

    static const char *help(XRayDisplayMode value)
    {
        switch (value) {

            case XRayDisplayMode::FG_LAYER:         return "Foreground layer";
            case XRayDisplayMode::BG_LAYER:         return "Background layer";
            case XRayDisplayMode::ODD_EVEN_LAYERS:  return "Mixed layers";
        }
        return "???";
    }
};

/* Channels of XRayMode::SIGNALS. If several channels apply to a pixel, the one
 * with the lowest number is drawn.
 *
 * Writes to VSYNC, VBLANK, WSYNC, RSYNC, and CXCLR do not belong to a channel.
 * The effects of the first three are shown by WAIT and BLANK.
 */
/// Signals visualized by X-Ray
enum class XRayChannel : long
{
    PLAYFIELD,  ///< Register writes (playfield)
    PLAYERS,    ///< Register writes (players)
    MISSILES,   ///< Register writes (missiles and ball)
    COLORS,     ///< Register writes (colors)
    MOTION,     ///< Register writes (horizontal motion)
    SOUND,      ///< Register writes (sound)
    WAIT,       ///< The CPU waits for the next line
    HMOVE,      ///< The TIA carries out a HMOVE
    BLANK       ///< The beam is switched off
};

struct XRayChannelEnum : utl::Reflectable<XRayChannelEnum, XRayChannel> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(XRayChannel::BLANK);

    static const char *_key(XRayChannel value)
    {
        switch (value) {

            case XRayChannel::PLAYFIELD:    return "PLAYFIELD";
            case XRayChannel::PLAYERS:      return "PLAYERS";
            case XRayChannel::MISSILES:     return "MISSILES";
            case XRayChannel::COLORS:       return "COLORS";
            case XRayChannel::MOTION:       return "MOTION";
            case XRayChannel::SOUND:        return "SOUND";
            case XRayChannel::WAIT:         return "WAIT";
            case XRayChannel::HMOVE:        return "HMOVE";
            case XRayChannel::BLANK:        return "BLANK";
        }
        return "???";
    }

    static const char *help(XRayChannel value)
    {
        switch (value) {

            case XRayChannel::PLAYFIELD:    return "Playfield writes";
            case XRayChannel::PLAYERS:      return "Player writes";
            case XRayChannel::MISSILES:     return "Missile and ball writes";
            case XRayChannel::COLORS:       return "Color writes";
            case XRayChannel::MOTION:       return "Motion writes";
            case XRayChannel::SOUND:        return "Sound writes";
            case XRayChannel::WAIT:         return "CPU wait cycles";
            case XRayChannel::HMOVE:        return "HMOVE activity";
            case XRayChannel::BLANK:        return "Blanking areas";
        }
        return "???";
    }
};

/// Layers that can be cut out in XRayMode::LAYERS (same order as TIAObject)
enum class XRayLayer : long
{
    PLAYFIELD,  ///< Playfield
    BALL,       ///< Ball
    MISSILE0,   ///< First missile
    MISSILE1,   ///< Second missile
    PLAYER0,    ///< First player
    PLAYER1,    ///< Second player
    BACKGROUND  ///< Background
};

struct XRayLayerEnum : utl::Reflectable<XRayLayerEnum, XRayLayer> {

    static constexpr long minVal = 0;
    static constexpr long maxVal = long(XRayLayer::BACKGROUND);

    static const char *_key(XRayLayer value)
    {
        switch (value) {

            case XRayLayer::PLAYFIELD:  return "PLAYFIELD";
            case XRayLayer::BALL:       return "BALL";
            case XRayLayer::MISSILE0:   return "MISSILE0";
            case XRayLayer::MISSILE1:   return "MISSILE1";
            case XRayLayer::PLAYER0:    return "PLAYER0";
            case XRayLayer::PLAYER1:    return "PLAYER1";
            case XRayLayer::BACKGROUND: return "BACKGROUND";
        }
        return "???";
    }

    static const char *help(XRayLayer value)
    {
        return "";
    }
};

constexpr isize XRAY_CHANNEL_COUNT = isize(XRayChannel::BLANK) + 1;
constexpr isize XRAY_LAYER_COUNT = isize(XRayLayer::BACKGROUND) + 1;

/// Number of colors. The channels and the layers share the same palette
constexpr isize XRAY_COLOR_COUNT = XRAY_CHANNEL_COUNT;

/// Bits in RecordedSignals::flags (a set bit means that the signal is active)
enum XRaySignal : u8
{
    XRAY_PHI1   = 1 << 0,   ///< Phase 1 of the horizontal counter
    XRAY_PHI2   = 1 << 1,   ///< Phase 2 of the horizontal counter
    XRAY_RDY    = 1 << 2,   ///< The CPU is running
    XRAY_SEC    = 1 << 3,   ///< Start signal of a HMOVE
    XRAY_SECL   = 1 << 4,   ///< Latched start signal (extends the blank area)
    XRAY_VSYNC  = 1 << 5,   ///< Vertical sync
    XRAY_VBLANK = 1 << 6,   ///< Vertical blank
    XRAY_HBLANK = 1 << 7    ///< Horizontal blank
};


//
// Structures
//

/// State of the machine in a single color clock cycle
struct RecordedSignals
{
    u16 addrBus = 0;                        ///< Address bus
    u8 dataBus = 0;                         ///< Data bus
    u8 reg = TIA_VOID;                      ///< The TIA register the CPU writes to
    u8 objects = TIA_COLOR_BK << 6;         ///< Bits 0 - 5: active objects (TIAObject), 6 - 7: drawn color (TIAColor)
    u8 hmc = 0;                             ///< Horizontal motion counter
    u8 intim = 0;                           ///< Interval timer
    u8 flags = XRAY_RDY;                    ///< Signals (XRaySignal)

    bool is(XRaySignal signal) const { return flags & signal; }
    TIAColor color() const { return TIAColor(objects >> 6); }
};

/// Configuration of the X-Ray visualizer
typedef struct
{
    XRayMode mode;                          ///< X-Ray mode
    bool overlay;                           ///< Merge the X-Ray texture into the picture
    XRayCompositor compositor;              ///< Who merges the textures
    XRayDisplayMode displayMode;            ///< How the textures are merged
    u8 opacity;                             ///< Opacity of the overlay
    bool channel[XRAY_CHANNEL_COUNT];       ///< Enabled channels in XRayMode::SIGNALS
    u8 cutLayers;                           ///< Layers cut out in XRayMode::LAYERS (one bit per XRayLayer)
    u32 color[XRAY_COLOR_COUNT];            ///< Colors of the channels and layers (ABGR)
}
XRayConfig;

}
