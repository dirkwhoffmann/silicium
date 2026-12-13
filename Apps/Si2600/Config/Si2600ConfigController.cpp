// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600ConfigController.h"
#include "AtariController.h"
#include "tiaraconfig.h"

using namespace tiara;

Si2600ConfigController::Si2600ConfigController(AtariController *parent)
    : Controller(parent), parent(parent)
{

}

int
Si2600ConfigController::maxRunAhead() const
{
    return RUN_AHEAD_FRAMES;
}

int
Si2600ConfigController::maxRunBehind() const
{
    return RUN_BEHIND_FRAMES;
}

i64
Si2600ConfigController::get(Opt opt, isize id) const
{
    try { return AtariController::core().get(opt, id); } catch (...) { return 0; }
}

void
Si2600ConfigController::set(Opt opt, i64 value)
{
    /* A control that follows the machine also writes back what it was just
     * told, e.g., a combo box whose index is bound to the option. Such a write
     * changes nothing. Skip it.
     */
    if (get(opt) != value) AtariController::core().setAsync(opt, value);
}

void
Si2600ConfigController::set(Opt opt, i64 value, isize id)
{
    if (get(opt, id) != value) AtariController::core().setAsync(opt, value, id);
}

void
Si2600ConfigController::restoreDefaults(std::initializer_list<Opt> options)
{
    for (auto opt : options) AtariController::core().setAsync(opt, Tiara::getDefault(opt));
}

void
Si2600ConfigController::restoreHardwareDefaults()
{
    restoreDefaults({
        Opt::TIA_REVISION,
        Opt::TIA_AUTO_DETECT,
        Opt::MEM_INIT_PATTERN
    });
}

void
Si2600ConfigController::restoreControllersDefaults()
{
    restoreDefaults({
        Opt::PORT_DEVICE,
        Opt::PORT_AUTO_DETECT,
        Opt::AUTOFIRE,
        Opt::AUTOFIRE_BURSTS,
        Opt::AUTOFIRE_BULLETS,
        Opt::AUTOFIRE_DELAY
    });
}

void
Si2600ConfigController::restorePerformanceDefaults()
{
    restoreDefaults({
        Opt::ATARI_WARP_MODE,
        Opt::ATARI_VSYNC,
        Opt::ATARI_SPEED_BOOST,
        Opt::ATARI_RUN_AHEAD
    });
}

void
Si2600ConfigController::restoreAudioDefaults()
{
    restoreDefaults({
        Opt::AUD_VOL0,
        Opt::AUD_VOL1,
        Opt::AUD_PAN0,
        Opt::AUD_PAN1,
        Opt::AUD_VOL_L,
        Opt::AUD_VOL_R,
        Opt::AUD_ASR
    });
}

void
Si2600ConfigController::restoreVideoDefaults()
{
    restoreDefaults({
        Opt::MON_PALETTE,
        Opt::MON_BRIGHTNESS,
        Opt::MON_CONTRAST,
        Opt::MON_SATURATION,
        Opt::MON_HCENTER,
        Opt::MON_VCENTER,
        Opt::MON_HZOOM,
        Opt::MON_VZOOM,
        Opt::VID_WHITE_NOISE
    });
}
