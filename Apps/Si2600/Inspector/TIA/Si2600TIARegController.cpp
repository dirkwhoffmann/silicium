// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600TIARegController.h"
#include "Si2600Controller.h"

using namespace tiara;

void
Si2600TIARegController::refreshData()
{
    {
        Si2600Controller::Suspended suspended;
        m_info = Si2600Controller::core().tia.getInfo();
    }
    m_lockMask = Si2600Controller::core().get(Opt::TIA_REG_LOCK);
    m_watchMask = Si2600Controller::core().get(Opt::TIA_REG_WATCH);
}

QVariantList
Si2600TIARegController::registers() const
{
    QVariantList result;
    for (int i = 0; i < registerCount(); i++) {

        result.append(QVariantMap {
            { "name", TIARegisterEnum::key(TIARegister(i)) },
            { "value", reg(i) },
            { "locked", bool(m_lockMask >> i & 1) },
            { "watched", bool(m_watchMask >> i & 1) }
        });
    }
    return result;
}

void
Si2600TIARegController::toggle(Opt opt, int nr)
{
    if (nr < 0 || nr >= registerCount()) return;

    // Ask the core, because another inspector may have changed the mask
    auto mask = Si2600Controller::core().get(opt) ^ (1LL << nr);
    Si2600Controller::core().set(opt, mask);
    refresh();
}
