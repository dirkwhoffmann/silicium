// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmCopperController.h"
#include "SiAmController.h"
#include <algorithm>

using namespace vamiga;

SiAmCopperController::SiAmCopperController(SiAmController *parent)
    : SiAmInspectorController(parent), m_list1Model(this), m_list2Model(this)
{
    // CopperDebugger only records a list's start/end (current1/current2 in
    // the core) while track mode is on -- see Copper::advance()/jumped(),
    // which gate debugger.jumped()/advanced() behind emulator.isTracking().
    // Without it, copList1Start/End etc. stay at their reset value (0) and
    // both tables render empty. Mirrors the Swift reference's Inspector
    // window, which calls emu.trackOn() in dialogWillShow() -- here keyed
    // to this panel's own active flag instead of a single shared window,
    // same as SiAmCPUController's own Trace-log tracking.
    connect(this, &SiAmInspectorController::activeChanged, this, [this]() {
        if (isActive()) SiAmController::core().trackOnAsync(SiAmInspectorController::trackSource);
        else SiAmController::core().trackOffAsync(SiAmInspectorController::trackSource);
    });
}

void
SiAmCopperController::setSymbolic1(bool value)
{
    if (m_symbolic1 != value) {

        m_symbolic1 = value;
        refresh();
    }
}

void
SiAmCopperController::setSymbolic2(bool value)
{
    if (m_symbolic2 != value) {

        m_symbolic2 = value;
        refresh();
    }
}

void
SiAmCopperController::setExtraRows1(int value)
{
    value = std::max(0, value);

    if (m_extraRows1 != value) {

        m_extraRows1 = value;
        refresh();
    }
}

void
SiAmCopperController::setExtraRows2(int value)
{
    value = std::max(0, value);

    if (m_extraRows2 != value) {

        m_extraRows2 = value;
        refresh();
    }
}

void
SiAmCopperController::rebuildList(quint32 start, quint32 end, bool symbolic, int extraRows, SiAmCopperListModel &model)
{
    auto &core = SiAmController::core();
    auto &breakpoints = core.agnus.copper.breakpoints;

    int nativeLength = std::min(int((end - start) / 4), 500);
    int actualLength = nativeLength + extraRows;

    QVector<SiAmCopperListModel::Row> rows;
    rows.reserve(actualLength);

    u32 addr = start;

    for (int i = 0; i < actualLength; i++) {

        SiAmCopperListModel::Row row;
        row.rawAddr = addr;
        row.addr = formatNumber(addr, 6);
        row.instr = QString::fromStdString(core.agnus.copper.disassemble(addr, symbolic, dasmNumbers()));
        row.illegal = core.agnus.copper.isIllegalInstr(addr);
        row.current = addr == m_coppc0;
        row.extra = i >= nativeLength;

        auto guard = breakpoints.guardAt(addr);
        row.breakState = !guard.has_value() ? 0 : (guard->enabled ? 1 : 2);

        rows.append(row);
        addr += 4;
    }

    model.setRows(rows);
}

void
SiAmCopperController::rebuildBreakpoints()
{
    auto &breakpoints = SiAmController::core().agnus.copper.breakpoints;

    m_breakpoints.clear();
    for (isize i = 0; i < breakpoints.elements(); i++) {

        auto guard = breakpoints.guardNr(i);
        if (!guard.has_value()) continue;

        m_breakpoints.append(QVariantMap {
            { "addr", formatNumber(guard->addr, 6) },
            { "enabled", guard->enabled }
        });
    }
}

void
SiAmCopperController::refreshData()
{
    // Read the Copper info from the shared info controller rather than
    // sampling the core directly; requestUpdate() coalesces the sampling
    // across all open inspectors.
    auto *infoController = parent->getInfoController();
    infoController->requestUpdate(SiAmInfoController::COPPER, 0.25);
    auto &info = infoController->copperInfo();

    m_cop1lc  = info.cop1lc;
    m_cop2lc  = info.cop2lc;
    m_coppc0  = info.coppc0;
    m_cop1ins = info.cop1ins;
    m_cop2ins = info.cop2ins;
    m_cdang   = info.cdang;

    rebuildList(info.copList1Start, info.copList1End, m_symbolic1, m_extraRows1, m_list1Model);
    rebuildList(info.copList2Start, info.copList2End, m_symbolic2, m_extraRows2, m_list2Model);
    rebuildBreakpoints();

    emit copperChanged();
}

void
SiAmCopperController::toggleBreakpoint1(int row)
{
    quint32 addr = m_list1Model.addrAt(row);
    auto &breakpoints = SiAmController::core().agnus.copper.breakpoints;
    auto guard = breakpoints.guardAt(addr);

    if (!guard.has_value()) breakpoints.setAtAsync(addr);
    else if (!guard->enabled) breakpoints.enableAtAsync(addr);
    else breakpoints.disableAtAsync(addr);

    refresh();
}

void
SiAmCopperController::toggleBreakpoint2(int row)
{
    quint32 addr = m_list2Model.addrAt(row);
    auto &breakpoints = SiAmController::core().agnus.copper.breakpoints;
    auto guard = breakpoints.guardAt(addr);

    if (!guard.has_value()) breakpoints.setAtAsync(addr);
    else if (!guard->enabled) breakpoints.enableAtAsync(addr);
    else breakpoints.disableAtAsync(addr);

    refresh();
}

void
SiAmCopperController::toggleGuardEnabled(int row)
{
    auto &breakpoints = SiAmController::core().agnus.copper.breakpoints;

    if (breakpoints.guardNr(row)) {
        breakpoints.toggleAsync(row);
        refresh();
    }
}

void
SiAmCopperController::removeGuard(int row)
{
    SiAmController::core().agnus.copper.breakpoints.removeAsync(row);
    refresh();
}

void
SiAmCopperController::moveGuard(int row, int addr)
{
    SiAmController::core().agnus.copper.breakpoints.moveToAsync(row, (u32)addr);
    refresh();
}

void
SiAmCopperController::addGuard(int addr)
{
    SiAmController::core().agnus.copper.breakpoints.setAtAsync((u32)addr);
    refresh();
}

void
SiAmCopperController::jumpToPC()
{
    auto &info = parent->getInfoController()->copperInfo();
    u32 pc = info.coppc0;

    if (pc >= info.copList1Start && pc < info.copList1End) {

        emit jumpRequested(1, int((pc - info.copList1Start) / 4));

    } else if (pc >= info.copList2Start && pc < info.copList2End) {

        emit jumpRequested(2, int((pc - info.copList2Start) / 4));
    }
}
