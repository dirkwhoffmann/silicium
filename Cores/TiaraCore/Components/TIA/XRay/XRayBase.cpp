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
#include "Atari.h"

namespace tiara {

void
XRay::_dump(Category category, std::ostream &os) const
{
    if (category == Category::Config) {

        dumpConfig(os);
    }
}

i64
XRay::getOption(Opt opt) const
{
    switch (opt) {

        case Opt::XRAY_MODE:            return (i64)config.mode;
        case Opt::XRAY_OVERLAY:         return (i64)config.overlay;
        case Opt::XRAY_OVERLAY_STYLE:   return (i64)config.displayMode;
        case Opt::XRAY_OVERLAY_OPACITY: return (i64)config.opacity;
        case Opt::XRAY_CUT_LAYERS:      return (i64)config.cutLayers;
        case Opt::XRAY_COMPOSITOR:      return (i64)config.compositor;

        case Opt::XRAY_CHANNEL0:
        case Opt::XRAY_CHANNEL1:
        case Opt::XRAY_CHANNEL2:
        case Opt::XRAY_CHANNEL3:
        case Opt::XRAY_CHANNEL4:
        case Opt::XRAY_CHANNEL5:
        case Opt::XRAY_CHANNEL6:
        case Opt::XRAY_CHANNEL7:
        case Opt::XRAY_CHANNEL8:

            return (i64)config.channel[long(opt) - long(Opt::XRAY_CHANNEL0)];

        case Opt::XRAY_COLOR0:
        case Opt::XRAY_COLOR1:
        case Opt::XRAY_COLOR2:
        case Opt::XRAY_COLOR3:
        case Opt::XRAY_COLOR4:
        case Opt::XRAY_COLOR5:
        case Opt::XRAY_COLOR6:
        case Opt::XRAY_COLOR7:
        case Opt::XRAY_COLOR8:

            return (i64)config.color[long(opt) - long(Opt::XRAY_COLOR0)];

        default:
            fatalError;
    }
}

void
XRay::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::XRAY_MODE:

            if (!XRayModeEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, XRayModeEnum::keyList());
            }
            return;

        case Opt::XRAY_OVERLAY_STYLE:

            if (!XRayDisplayModeEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, XRayDisplayModeEnum::keyList());
            }
            return;

        case Opt::XRAY_COMPOSITOR:

            if (!XRayCompositorEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, XRayCompositorEnum::keyList());
            }
            return;

        case Opt::XRAY_OVERLAY_OPACITY:

            if (value < 0 || value > 255) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...255");
            }
            return;

        case Opt::XRAY_CUT_LAYERS:

            if (value < 0 || value >= 1 << XRAY_LAYER_COUNT) {
                throw CoreError(CoreError::OPT_INV_ARG, "0x00...0x7F");
            }
            return;

        case Opt::XRAY_OVERLAY:
        case Opt::XRAY_CHANNEL0:
        case Opt::XRAY_CHANNEL1:
        case Opt::XRAY_CHANNEL2:
        case Opt::XRAY_CHANNEL3:
        case Opt::XRAY_CHANNEL4:
        case Opt::XRAY_CHANNEL5:
        case Opt::XRAY_CHANNEL6:
        case Opt::XRAY_CHANNEL7:
        case Opt::XRAY_CHANNEL8:
        case Opt::XRAY_COLOR0:
        case Opt::XRAY_COLOR1:
        case Opt::XRAY_COLOR2:
        case Opt::XRAY_COLOR3:
        case Opt::XRAY_COLOR4:
        case Opt::XRAY_COLOR5:
        case Opt::XRAY_COLOR6:
        case Opt::XRAY_COLOR7:
        case Opt::XRAY_COLOR8:

            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
XRay::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    switch (opt) {

        case Opt::XRAY_MODE:
        {
            auto wasActive = isActive();
            config.mode = XRayMode(value);

            // Don't show an old recording when X-Ray is turned on again
            if (wasActive && !isActive()) { clear(); tia.clearXRayTextures(); }
            break;
        }
        case Opt::XRAY_OVERLAY:         config.overlay = bool(value); return;
        case Opt::XRAY_OVERLAY_STYLE:   config.displayMode = XRayDisplayMode(value); return;
        case Opt::XRAY_OVERLAY_OPACITY: config.opacity = u8(value); return;
        case Opt::XRAY_COMPOSITOR:      config.compositor = XRayCompositor(value); return;
        case Opt::XRAY_CUT_LAYERS:      config.cutLayers = u8(value); break;

        case Opt::XRAY_CHANNEL0:
        case Opt::XRAY_CHANNEL1:
        case Opt::XRAY_CHANNEL2:
        case Opt::XRAY_CHANNEL3:
        case Opt::XRAY_CHANNEL4:
        case Opt::XRAY_CHANNEL5:
        case Opt::XRAY_CHANNEL6:
        case Opt::XRAY_CHANNEL7:
        case Opt::XRAY_CHANNEL8:

            config.channel[long(opt) - long(Opt::XRAY_CHANNEL0)] = bool(value);
            break;

        case Opt::XRAY_COLOR0:
        case Opt::XRAY_COLOR1:
        case Opt::XRAY_COLOR2:
        case Opt::XRAY_COLOR3:
        case Opt::XRAY_COLOR4:
        case Opt::XRAY_COLOR5:
        case Opt::XRAY_COLOR6:
        case Opt::XRAY_COLOR7:
        case Opt::XRAY_COLOR8:

            config.color[long(opt) - long(Opt::XRAY_COLOR0)] = u32(value);
            break;

        default:
            fatalError;
    }

    // Update the texture. This matters if the emulator is paused
    refresh();
}

}
