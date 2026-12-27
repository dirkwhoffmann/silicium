// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmInspectorController.h"
#include "SiAmController.h"
#include "Constants.h"

using namespace vamiga;

SiAmInspectorController::SiAmInspectorController(SiAmController *parent)
    : Controller(parent), parent(parent)
{
    // Guards may be changed elsewhere, e.g., in RetroShell
    connect(parent, &SiAmController::guardsChanged, this, [this] {
        if (m_active) refreshBreakAt();
    });
}

void
SiAmInspectorController::setActive(bool value)
{
    if (m_active != value) {

        m_active = value;
        emit activeChanged();

        // Turn auto inspection on with the first panel and off with the last
        numActive += value ? 1 : -1;
        if (numActive == (value ? 1 : 0)) SiAmController::core().amiga.setAutoInspectionMaskAsync(value ? ~u64(0) : 0);

        // Show up-to-date data the instant the window opens, rather than
        // waiting for the next throttled tick()
        if (m_active) refresh();
    }
}

void
SiAmInspectorController::tick()
{
    if (!m_active) return;

    auto now = utl::Time::now();

    if (now - lastRefresh < refreshInterval()) return;

    lastRefresh = now;
    refresh();
}

void
SiAmInspectorController::refresh()
{
    // The beam position comes from the shared AmigaInfo; sample it through
    // the info controller so every open inspector coalesces onto one query.
    auto *infoController = parent->getInfoController();
    infoController->requestUpdate(SiAmInfoController::AMIGA, 0.25);
    auto &info = infoController->amigaInfo();

    m_beamPosition = QString("%1:%2:%3")
        .arg(formatNumber(info.frame, 0))
        .arg(formatNumber(info.vpos, 3))
        .arg(formatNumber(info.hpos, 3));
    emit beamPositionChanged();

    refreshBreakAt();
    refreshData();
}

QString
SiAmInspectorController::formatNumber(qint64 value, int digits) const
{
    bool hex = parent->isHex();
    int width = parent->isPadded() ? digits : 0;

    return hex ? QString("%1").arg(value, width, 16, QChar('0')).toUpper()
               : QString("%1").arg(value, width, 10, QChar('0'));
}

vamiga::DasmNumbers
SiAmInspectorController::dasmNumbers() const
{
    return parent->isHex() ? vamiga::DasmNumbers::HEX : vamiga::DasmNumbers::DEC;
}

void
SiAmInspectorController::refreshBreakAt()
{
    auto &traps = SiAmController::core().agnus.beamtraps;

    // The controls show the first trap. They keep their position without one
    auto trap = traps.guardNr(0);
    m_breakAtEnabled = trap && trap->enabled;
    if (trap) {

        m_breakAtLine = int(trap->addr >> 16);
        m_breakAtCycle = int(trap->addr & 0xFFFF);
    }

    // Emitted even without a change to discard rejected input
    emit breakAtChanged();
}

std::optional<u32>
SiAmInspectorController::parsePosition(const QString &line, const QString &cycle) const
{
    int base = parent->isHex() ? 16 : 10;
    bool lineOk = false, cycleOk = false;

    auto v = line.toUInt(&lineOk, base);
    auto h = cycle.toUInt(&cycleOk, base);

    // The core accepts any position. Hence, the range is checked here
    if (!lineOk || !cycleOk || v >= PAL::VPOS_CNT || h >= PAL::HPOS_CNT) return { };

    return u32(v << 16 | h);
}

void
SiAmInspectorController::enableBreakAt(bool value, const QString &line, const QString &cycle)
{
    auto &traps = SiAmController::core().agnus.beamtraps;

    try {

        if (traps.guardNr(0)) {

            value ? traps.enable(0) : traps.disable(0);

        } else if (auto addr = parsePosition(line, cycle); value && addr) {

            traps.setAt(*addr);
        }

    } catch (std::exception &) { }

    refreshBreakAt();
}

void
SiAmInspectorController::moveBreakAt(const QString &line, const QString &cycle)
{
    auto &traps = SiAmController::core().agnus.beamtraps;

    // Errors leave the trap where it is
    try {

        if (auto addr = parsePosition(line, cycle); addr && traps.guardNr(0)) traps.moveTo(0, *addr);

    } catch (std::exception &) { }

    refreshBreakAt();
}
