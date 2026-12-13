// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600InfoController.h"
#include "AtariController.h"

using namespace tiara;

Si2600InfoController::Si2600InfoController(AtariController *parent)
    : Controller(parent), parent(parent)
{

}

void
Si2600InfoController::requestUpdate(double interval)
{
    if ((utl::Time::now() - m_lastUpdate).asSeconds() >= interval) refresh();
}

void
Si2600InfoController::refresh()
{
    auto &core = AtariController::core();

    m_lastUpdate = utl::Time::now();
    m_emuInfo = core.getInfo();
    m_atariInfo = core.getAtariInfo();
    m_cpuInfo = core.getCPUInfo();
    m_revision = TIARevision(core.get(Opt::TIA_REVISION));
    for (long i = 0; i < 5; i++) m_switches[i] = core.getSwitch(PanelSwitch(i));

    emit infoChanged();
}

void
Si2600InfoController::setMute(bool value)
{
    if (m_mute != value) {

        m_mute = value;
        emit infoChanged();
    }
}
