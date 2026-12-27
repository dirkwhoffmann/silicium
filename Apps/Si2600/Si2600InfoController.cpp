// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600InfoController.h"
#include "Si2600Controller.h"

using namespace tiara;

Si2600InfoController::Si2600InfoController(Si2600Controller *parent)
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
    auto &core = Si2600Controller::core();

    m_lastUpdate = utl::Time::now();
    m_emuInfo = core.getInfo();
    {
        Si2600Controller::Suspended suspended;
        m_atariInfo = core.atari.getInfo();
        m_cpuInfo = core.cpu.getInfo();
    }
    m_revision = TIARevision(core.get(Opt::TIA_REVISION));
    for (long i = 0; i < 5; i++) m_switches[i] = core.getSwitch(PanelSwitch(i));
    m_srvInfo = core.remoteManager.getInfo();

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

int
Si2600InfoController::serverState() const
{
    // Red beats yellow beats green beats gray (see serverStateLed)
    auto rank = [](SrvState s) {

        switch (s) {

            case SrvState::STOPPING:
            case SrvState::INVALID:   return 3;
            case SrvState::STARTING:
            case SrvState::LISTENING: return 2;
            case SrvState::CONNECTED: return 1;
            default:                  return 0;
        }
    };

    auto worst = SrvState::OFF;

    for (auto s : { m_srvInfo.rshInfo.state, m_srvInfo.rpcInfo.state,
                    m_srvInfo.promInfo.state, m_srvInfo.mcpInfo.state }) {

        if (rank(s) > rank(worst)) worst = s;
    }

    return int(worst);
}

QUrl
Si2600InfoController::serverStateLed(int state) const
{
    switch (SrvState(state)) {

        case SrvState::CONNECTED:
            return QUrl("qrc:/images/led-round-green.png");

        case SrvState::STARTING:
        case SrvState::LISTENING:
            return QUrl("qrc:/images/led-round-yellow.png");

        case SrvState::STOPPING:
        case SrvState::INVALID:
            return QUrl("qrc:/images/led-round-red.png");

        default:
            return QUrl("qrc:/images/led-round-gray.png");
    }
}

QString
Si2600InfoController::serverStateIcon(int state) const
{
    switch (SrvState(state)) {

        case SrvState::CONNECTED:
            return "wifi-high";

        case SrvState::STARTING:
        case SrvState::LISTENING:
            return "wifi-medium";

        case SrvState::STOPPING:
        case SrvState::INVALID:
            return "wifi-x";

        default:
            return "wifi-slash";
    }
}

QString
Si2600InfoController::serverStateName(int state) const
{
    switch (SrvState(state)) {

        case SrvState::WAITING:   return "Waiting";
        case SrvState::STARTING:  return "Starting";
        case SrvState::LISTENING: return "Listening";
        case SrvState::CONNECTED: return "Connected";
        case SrvState::STOPPING:  return "Stopping";
        case SrvState::INVALID:   return "Halted";
        default:                  return "Off";
    }
}
