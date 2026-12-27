// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600AudioController.h"
#include "Si2600Controller.h"

void
Si2600AudioController::refreshData()
{
    Si2600TIARegController::refreshData();
    m_metrics = Si2600Controller::core().audioPort.getMetrics();

    emit tiaChanged();
}

QVariantList
Si2600AudioController::units() const
{
    QVariantList result;
    for (int i = 0; i < 2; i++) {
        result.append(QVariantMap { { "poly4", m_info.poly4[i] }, { "poly5", m_info.poly5[i] } });
    }
    return result;
}
