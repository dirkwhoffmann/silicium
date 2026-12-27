// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiC64InspectorController.h"
#include "SiC64Controller.h"
// Internal core headers rely on the name lookup that vcconfig.h provides
#include "vcconfig.h"
#include "C64.h"

using namespace vc64;

SiC64InspectorController::SiC64InspectorController(SiC64Controller *parent)
    : Controller(parent), parent(parent)
{
    // Guards may be changed elsewhere, e.g., in RetroShell
    connect(parent, &SiC64Controller::guardsChanged, this, [this] {
        if (m_active) refreshBreakAt();
    });
}

void
SiC64InspectorController::setActive(bool value)
{
    if (m_active != value) {

        m_active = value;
        emit activeChanged();

        // Turn auto inspection on with the first panel and off with the last
        numActive += value ? 1 : -1;
        if (numActive == (value ? 1 : 0)) SiC64Controller::core().c64.setAutoInspectionMaskAsync(value ? ~u64(0) : 0);

        // Show up-to-date data the instant the window opens, rather than
        // waiting for the next throttled tick()
        if (m_active) refresh();
    }
}

void
SiC64InspectorController::tick()
{
    if (!m_active) return;

    auto now = utl::Time::now();

    if (now - lastRefresh < refreshInterval()) return;

    lastRefresh = now;
    refresh();
}

void
SiC64InspectorController::refresh()
{
    // The beam position comes from the shared C64Info; sample it through the
    // info controller so every open inspector coalesces onto one query.
    auto *infoController = parent->getInfoController();
    infoController->requestUpdate(SiC64InfoController::C64, 0.25);
    auto &info = infoController->c64Info();

    // Mirrors the old Swift-based emulator's InspectorToolbar "progress"
    // item (frame:vpos:hpos) -- frame is never zero-padded (digits: 0),
    // vpos/hpos pad to 3 digits when the toolbar's format combo box has
    // padding on.
    m_beamPosition = QString("%1:%2:%3")
        .arg(formatNumber(info.frame, 0))
        .arg(formatNumber(info.vpos, 3))
        .arg(formatNumber(info.hpos, 3));
    emit beamPositionChanged();

    refreshBreakAt();
    refreshData();
}

QString
SiC64InspectorController::formatNumber(qint64 value, int digits) const
{
    bool hex = parent->isHex();
    int width = parent->isPadded() ? digits : 0;

    return hex ? QString("%1").arg(value, width, 16, QChar('0')).toUpper()
               : QString("%1").arg(value, width, 10, QChar('0'));
}

vc64::DasmNumbers
SiC64InspectorController::dasmNumbers() const
{
    // The values match the values of SiC64Controller::format
    return vc64::DasmNumbers(parent->format());
}

void
SiC64InspectorController::refreshBreakAt()
{
    auto &traps = SiC64Controller::core().logicAnalyzer.beamtraps;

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
SiC64InspectorController::parsePosition(const QString &line, const QString &cycle) const
{
    int base = parent->isHex() ? 16 : 10;
    bool lineOk = false, cycleOk = false;

    auto v = line.toUInt(&lineOk, base);
    auto h = cycle.toUInt(&cycleOk, base);

    if (!lineOk || !cycleOk || v > 0xFFFF || h > 0xFFFF) return { };

    return u32(v << 16 | h);
}

void
SiC64InspectorController::enableBreakAt(bool value, const QString &line, const QString &cycle)
{
    auto &traps = SiC64Controller::core().logicAnalyzer.beamtraps;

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
SiC64InspectorController::moveBreakAt(const QString &line, const QString &cycle)
{
    auto &traps = SiC64Controller::core().logicAnalyzer.beamtraps;

    // The core rejects positions outside the frame and occupied positions
    try {

        if (auto addr = parsePosition(line, cycle); addr && traps.guardNr(0)) traps.moveTo(0, *addr);

    } catch (std::exception &) { }

    refreshBreakAt();
}
