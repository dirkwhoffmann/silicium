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
#include "XRay.h"
#include "Emulator.h"
#include "PIA.h"

namespace tiara {

//
// Recording
//

const RecordedSignals *
XRay::getSignals(isize line) const
{
    assert(line >= 0 && line < Texture::height);
    return stable.data() + line * Texture::width;
}

RecordedSignals
XRay::capture(isize objects, TIAColor color) const
{
    static_assert(sizeof(RecordedSignals) == 8);

    auto flag = [](bool value, XRaySignal signal) { return value ? signal : 0; };

    return RecordedSignals {

        .addrBus    = atari.addrBus,
        .dataBus    = atari.dataBus,
        .reg        = u8(reg),
        .objects    = u8(color << 6 | objects),
        .hmc        = u8(tia.hmc),
        .intim      = pia.spyReg(PIA_INTIM),
        .flags      = u8(flag(tia.hc.phi1(), XRAY_PHI1) |
                         flag(tia.hc.phi2(), XRAY_PHI2) |
                         flag(tia.rdy, XRAY_RDY) |
                         flag(tia.sec.get(), XRAY_SEC) |
                         flag(tia.secl, XRAY_SECL) |
                         flag(tia.vsync, XRAY_VSYNC) |
                         flag(tia.vblank & 0x02, XRAY_VBLANK) |
                         flag(!tia.hb.get(), XRAY_HBLANK))
    };
}

void
XRay::record(const RecordedSignals &signals)
{
    working[tia.y * Texture::width + tia.x] = signals;
}

void
XRay::clear()
{
    std::fill(working.begin(), working.end(), RecordedSignals { });
    std::fill(stable.begin(), stable.end(), RecordedSignals { });
}

void
XRay::_didReset(bool hard)
{
    if (hard) clear();
}

void
XRay::_didLoad()
{
    // The recorded signals belong to another state
    clear();
}

void
XRay::_pause()
{
    // Show the position the emulator has stopped at
    if (config.mode == XRayMode::CROSSHAIRS) refresh();
}


//
// Visualizing
//

std::optional<XRayChannel>
XRay::channelOf(TIARegister reg)
{
    switch (reg) {

        case TIA_CTRLPF: case TIA_PF0: case TIA_PF1: case TIA_PF2:

            return XRayChannel::PLAYFIELD;

        case TIA_NUSIZ0: case TIA_NUSIZ1: case TIA_REFP0: case TIA_REFP1:
        case TIA_RESP0: case TIA_RESP1: case TIA_GRP0: case TIA_GRP1:
        case TIA_VDELP0: case TIA_VDELP1:

            return XRayChannel::PLAYERS;

        case TIA_RESM0: case TIA_RESM1: case TIA_RESBL: case TIA_ENAM0:
        case TIA_ENAM1: case TIA_ENABL: case TIA_VDELBL: case TIA_RESMP0:
        case TIA_RESMP1:

            return XRayChannel::MISSILES;

        case TIA_COLUP0: case TIA_COLUP1: case TIA_COLUPF: case TIA_COLUBK:

            return XRayChannel::COLORS;

        case TIA_HMP0: case TIA_HMP1: case TIA_HMM0: case TIA_HMM1:
        case TIA_HMBL: case TIA_HMOVE: case TIA_HMCLR:

            return XRayChannel::MOTION;

        case TIA_AUDC0: case TIA_AUDC1: case TIA_AUDF0: case TIA_AUDF1:
        case TIA_AUDV0: case TIA_AUDV1:

            return XRayChannel::SOUND;

        default:
            return { };
    }
}

XRayLayer
XRay::layerOf(const RecordedSignals &signals)
{
    auto has = [&](TIAObject obj) { return signals.objects & (1 << obj); };

    /* The TIA only selects a color. If several objects share this color, it is
     * undefined which one is seen. In score mode, the playfield is drawn in the
     * colors of the players.
     */
    switch (signals.color()) {

        case TIA_COLOR_P0:

            return has(TIA_P0) ? XRayLayer::PLAYER0 : has(TIA_M0) ? XRayLayer::MISSILE0 : XRayLayer::PLAYFIELD;

        case TIA_COLOR_P1:

            return has(TIA_P1) ? XRayLayer::PLAYER1 : has(TIA_M1) ? XRayLayer::MISSILE1 : XRayLayer::PLAYFIELD;

        case TIA_COLOR_PF:

            return has(TIA_PF) ? XRayLayer::PLAYFIELD : XRayLayer::BALL;

        default:
            return XRayLayer::BACKGROUND;
    }
}

void
XRay::endFrame(u32 *emuTexture, u32 *xrayTexture)
{
    // Start a new recording. Lines that are not drawn by the game stay empty
    std::swap(working, stable);
    std::fill(working.begin(), working.end(), RecordedSignals { });

    // A frame can end inside a line. This line becomes the first one
    auto line = stable.begin() + tia.y * Texture::width;
    std::copy(line, line + std::min(tia.x, isize(Texture::width)), working.begin());

    draw(xrayTexture);

    if (config.overlay && config.compositor == XRayCompositor::CPU) {
        computeOverlay(emuTexture, xrayTexture);
    }
}

void
XRay::refresh()
{
    if (!isActive()) return;

    emulator.lockTexture();
    draw(tia.xrayTex[(tia.activeBuffer - 1 + TIA::NUM_TEXTURES) % TIA::NUM_TEXTURES].pixels.ptr);
    emulator.unlockTexture();
}

void
XRay::draw(u32 *xrayTexture) const
{
    switch (config.mode) {

        case XRayMode::SIGNALS:     drawSignals(xrayTexture); return;
        case XRayMode::LAYERS:      drawLayers(xrayTexture); return;
        case XRayMode::CROSSHAIRS:  drawCrosshairs(xrayTexture); return;

        default:
            std::fill_n(xrayTexture, Texture::texels, Texture::black);
    }
}

void
XRay::drawSignals(u32 *xrayTexture) const
{
    // Disabled channels are transparent
    std::optional<u32> color[XRAY_CHANNEL_COUNT];
    for (isize i = 0; i < XRAY_CHANNEL_COUNT; i++) {
        if (config.channel[i]) color[i] = texel(rgb(i));
    }

    auto wait = color[isize(XRayChannel::WAIT)];
    auto hmove = color[isize(XRayChannel::HMOVE)];
    auto blank = color[isize(XRayChannel::BLANK)];

    for (isize i = 0; i < Texture::texels; i++) {

        auto &signals = stable[i];
        auto channel = channelOf(TIARegister(signals.reg));

        xrayTexture[i] =
        channel && color[isize(*channel)] ? *color[isize(*channel)] :
        wait && !signals.is(XRAY_RDY) ? *wait :
        hmove && (signals.is(XRAY_SEC) || signals.hmc) ? *hmove :
        blank && signals.flags & (XRAY_VSYNC | XRAY_VBLANK | XRAY_HBLANK) ? *blank :
        Texture::black;
    }
}

void
XRay::drawLayers(u32 *xrayTexture) const
{
    // Layers that have been cut out are replaced by a checkerboard
    u32 color[2][XRAY_LAYER_COUNT];
    for (isize i = 0; i < XRAY_LAYER_COUNT; i++) {

        color[0][i] = texel(rgb(i).shade(0.3));
        color[1][i] = texel(rgb(i).shade(0.1));
    }

    for (isize y = 0, i = 0; y < Texture::height; y++) {
        for (isize x = 0; x < Texture::width; x++, i++) {

            auto &signals = stable[i];
            auto layer = isize(layerOf(signals));

            bool visible = !(signals.flags & (XRAY_VBLANK | XRAY_HBLANK));
            bool cut = visible && GET_BIT(config.cutLayers, layer);

            // A pixel of the TIA is almost twice as wide as high
            xrayTexture[i] = cut ? color[(x / 2 ^ y / 4) & 1][layer] : Texture::black;
        }
    }
}

void
XRay::drawCrosshairs(u32 *xrayTexture) const
{
    std::fill_n(xrayTexture, Texture::texels, Texture::black);

    auto x = std::min(tia.x, isize(Texture::width - 1));
    auto y = std::min(tia.y, isize(Texture::height - 1));
    auto color = texel(RgbColor(u8(0xFF), u8(0x40), u8(0x40)));

    for (isize i = 0; i < Texture::width; i++) xrayTexture[y * Texture::width + i] = color;
    for (isize i = 0; i < Texture::height; i++) xrayTexture[i * Texture::width + x] = color;
}

void
XRay::computeOverlay(u32 *emuTexture, const u32 *xrayTexture) const
{
    switch (static_cast<TexelFormat>(host.getConfig().texFormat)) {

        case TexelFormat::ABGR: computeOverlay<TexelFormat::ABGR>(emuTexture, xrayTexture); return;
        case TexelFormat::ARGB: computeOverlay<TexelFormat::ARGB>(emuTexture, xrayTexture); return;

        default: // RGBA
            computeOverlay<TexelFormat::RGBA>(emuTexture, xrayTexture); return;
    }
}

template <TexelFormat F>
void
XRay::computeOverlay(u32 *emuTexture, const u32 *xrayTexture) const
{
    /* A colored X-Ray texel is mixed with the picture. A black one dims the
     * picture. The weights are the same in all cores.
     */
    double opacity = config.opacity / 255.0;
    double bgWeight = 0.0;
    double fgWeight = 0.0;

    switch (config.displayMode) {

        case XRayDisplayMode::FG_LAYER:

            fgWeight = 1.0 - opacity;
            break;

        case XRayDisplayMode::BG_LAYER:

            bgWeight = 1.0 - opacity;
            break;

        case XRayDisplayMode::ODD_EVEN_LAYERS:

            bgWeight = opacity;
            fgWeight = 1.0 - opacity;
            break;

        default:
            fatalError;
    }

    for (isize i = 0; i < Texture::texels; i++) {

        if (xrayTexture[i] != Texture::black) {

            GpuColor<F> xrayColor(xrayTexture[i]);
            GpuColor<F> emuColor(emuTexture[i]);
            emuTexture[i] = xrayColor.mix(emuColor, fgWeight).rawValue;

        } else if (bgWeight != 0.0) {

            GpuColor<F> emuColor(emuTexture[i]);
            emuTexture[i] = emuColor.shade(bgWeight).rawValue;
        }
    }
}

u32
XRay::texel(const RgbColor &color) const
{
    switch (static_cast<TexelFormat>(host.getConfig().texFormat)) {

        case TexelFormat::ABGR: return GpuColor<TexelFormat::ABGR>(color).rawValue;
        case TexelFormat::ARGB: return GpuColor<TexelFormat::ARGB>(color).rawValue;

        default: // RGBA
            return GpuColor<TexelFormat::RGBA>(color).rawValue;
    }
}

RgbColor
XRay::rgb(isize nr) const
{
    return RgbColor(GpuColor<TexelFormat::ABGR>(config.color[nr]));
}

}
