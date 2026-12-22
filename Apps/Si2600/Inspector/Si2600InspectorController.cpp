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
#include "Tiara.h"

using tiara::GuardType;
using tiara::Texture;

Si2600InspectorController::Si2600InspectorController(Si2600Controller *parent)
    : Controller(parent), parent(parent)
{
    // Guards may be changed elsewhere, e.g., in RetroShell
    connect(parent, &Si2600Controller::guardsChanged, this, [this] {
        if (m_active) refreshBreakAt();
    });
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

    refreshBreakAt();
    refreshData();
}

void
Si2600InspectorController::refreshBreakAt()
{
    auto traps = Si2600Controller::core().getGuards(GuardType::BEAMTRAP);

    // The controls show the first trap. They keep their position without one
    m_breakAtEnabled = !traps.empty() && traps[0].enabled;
    if (!traps.empty()) {

        m_breakAtLine = int(traps[0].addr >> 16);
        m_breakAtCycle = int(traps[0].addr & 0xFFFF);
    }

    // Emitted even without a change to discard rejected input
    emit breakAtChanged();
}

std::optional<u32>
Si2600InspectorController::parsePosition(const QString &line, const QString &cycle) const
{
    int base = parent->isHex() ? 16 : 10;
    bool lineOk = false, cycleOk = false;

    auto v = line.toUInt(&lineOk, base);
    auto h = cycle.toUInt(&cycleOk, base);

    if (!lineOk || !cycleOk || v >= Texture::height || h >= Texture::width) return { };

    return u32(v << 16 | h);
}

void
Si2600InspectorController::enableBreakAt(bool value, const QString &line, const QString &cycle)
{
    auto traps = Si2600Controller::core().getGuards(GuardType::BEAMTRAP);

    if (!traps.empty()) {

        if (traps[0].enabled != value) Si2600Controller::core().toggleGuardAsync(GuardType::BEAMTRAP, 0);

    } else if (auto addr = parsePosition(line, cycle); value && addr) {

        Si2600Controller::core().setGuardAtAsync(GuardType::BEAMTRAP, *addr);
    }
}

void
Si2600InspectorController::moveBreakAt(const QString &line, const QString &cycle)
{
    auto traps = Si2600Controller::core().getGuards(GuardType::BEAMTRAP);

    if (auto addr = parsePosition(line, cycle); !traps.empty() && addr && *addr != traps[0].addr) {

        Si2600Controller::core().moveGuardAsync(GuardType::BEAMTRAP, 0, *addr);

    } else {

        refreshBreakAt();
    }
}

QString
Si2600InspectorController::formatNumber(qint64 value, int digits) const
{
    bool hex = parent->isHex();
    int width = parent->isPadded() ? digits : 0;

    return hex ? QString("%1").arg(value, width, 16, QChar('0')).toUpper()
               : QString("%1").arg(value, width, 10, QChar('0'));
}
