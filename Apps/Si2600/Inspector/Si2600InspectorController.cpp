// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600InspectorController.h"
#include "Si2600Controller.h"

Si2600InspectorController::Si2600InspectorController(Si2600Controller *parent)
    : Controller(parent), parent(parent)
{

}

void
Si2600InspectorController::setActive(bool value)
{
    if (m_active != value) {

        m_active = value;
        emit activeChanged();

        // Turn auto inspection on with the first panel and off with the last
        numActive += value ? 1 : -1;
        if (numActive == (value ? 1 : 0)) Si2600Controller::core().setAutoInspectionMaskAsync(value ? ~u64(0) : 0);

        // Show the latest data as soon as the window opens
        if (m_active) refresh();
    }
}

void
Si2600InspectorController::tick()
{
    if (m_active && utl::Time::now() - lastRefresh >= refreshInterval()) refresh();
}

void
Si2600InspectorController::refresh()
{
    lastRefresh = utl::Time::now();

    // If several inspectors are open, only the first one asks the core
    auto *infoController = parent->getInfoController();
    infoController->requestUpdate(0.2);
    auto &info = infoController->atariInfo();

    m_beamPosition = QString("%1:%2:%3")
        .arg(formatNumber(info.frame, 0))
        .arg(formatNumber(info.vpos, 3))
        .arg(formatNumber(info.hpos, 3));
    emit beamPositionChanged();

    refreshData();
}

QString
Si2600InspectorController::formatNumber(qint64 value, int digits) const
{
    bool hex = parent->isHex();
    int width = parent->isPadded() ? digits : 0;

    return hex ? QString("%1").arg(value, width, 16, QChar('0')).toUpper()
               : QString("%1").arg(value, width, 10, QChar('0'));
}
