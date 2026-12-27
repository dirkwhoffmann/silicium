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

std::optional<tiara::GuardInfo>
Si2600InspectorController::beamtrap()
{
    Si2600Controller::Suspended suspended;
    return Si2600Controller::core().logicAnalyzer.beamtraps.guardNr(0);
}

void
Si2600InspectorController::refreshBreakAt()
{
    auto trap = beamtrap();

    // The controls show the first trap. They keep their position without one
    m_breakAtEnabled = trap && trap->enabled;
    if (trap) {

        m_breakAtLine = int(trap->addr >> 16);
        m_breakAtCycle = int(trap->addr & 0xFFFF);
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
    auto trap = beamtrap();

    if (trap) {

        if (trap->enabled != value) Si2600Controller::core().logicAnalyzer.beamtraps.toggleAsync(0);

    } else if (auto addr = parsePosition(line, cycle); value && addr) {

        Si2600Controller::core().logicAnalyzer.beamtraps.setAtAsync(*addr);
    }
}

void
Si2600InspectorController::moveBreakAt(const QString &line, const QString &cycle)
{
    auto trap = beamtrap();

    if (auto addr = parsePosition(line, cycle); trap && addr && *addr != trap->addr) {

        Si2600Controller::core().logicAnalyzer.beamtraps.moveToAsync(0, *addr);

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

tiara::DasmNumbers
Si2600InspectorController::dasmNumbers() const
{
    // The values match the values of Si2600Controller::format
    return tiara::DasmNumbers(parent->format());
}
