// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600ActivityController.h"
#include "Si2600Controller.h"

Si2600ActivityController::Si2600ActivityController(Si2600Controller *parent)
    : Controller(parent), parent(parent)
{

}

void
Si2600ActivityController::update()
{
    auto now = utl::Time::now();
    auto elapsed = (now - latchedTime).asSeconds();
    if (elapsed < 0.5) return;

    auto &core = Si2600Controller::core();
    auto metrics = core.getMetrics();

    // The info controller holds the latest values after this call
    auto *infoController = parent->getInfoController();
    infoController->requestUpdate(0.0);
    auto cycle = infoController->cpuInfo().cycle;
    auto frame = infoController->atariInfo().frame;

    // The counters run backwards if the machine has been switched on again
    if (latchedTime != utl::Time(0) && cycle >= latchedCycle && frame >= latchedFrame) {

        m_machineMhz = 0.5 * (double(cycle - latchedCycle) / elapsed / 1000000.0 + m_machineMhz);
        m_machineFps = 0.5 * (double(frame - latchedFrame) / elapsed + m_machineFps);
    }

    m_hostFps = metrics.fps;
    m_hostLoad = metrics.cpuLoad;
    m_audioFill = core.audioPort.getMetrics().fillLevel;

    latchedTime = now;
    latchedCycle = cycle;
    latchedFrame = frame;

    emit activityChanged();
}

QString
Si2600ActivityController::machineMhzString() const
{
    return QString("%1 MHz").arg(m_machineMhz, 0, 'f', 2);
}

QString
Si2600ActivityController::machineFpsString() const
{
    return QString("%1 Hz").arg(qRound(m_machineFps));
}

QString
Si2600ActivityController::hostLoadString() const
{
    return QString("%1% CPU").arg(qRound(m_hostLoad * 100.0));
}

QString
Si2600ActivityController::hostFpsString() const
{
    return QString("%1 FPS").arg(qRound(m_hostFps));
}

QString
Si2600ActivityController::audioFillString() const
{
    return QString("Fill level %1%").arg(qRound(m_audioFill * 100.0));
}
