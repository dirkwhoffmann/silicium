// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600CPUController.h"
#include "Si2600Controller.h"

using namespace tiara;

Si2600CPUController::Si2600CPUController(Si2600Controller *parent)
    : Si2600InspectorController(parent)
{
    // Executed instructions are only recorded while the inspector is open
    connect(this, &Si2600InspectorController::activeChanged, this, [this]() {

        if (isActive()) {
            Si2600Controller::core().trackOnAsync(trackSource);
        } else {
            Si2600Controller::core().trackOffAsync(trackSource);
        }
    });
}

void
Si2600CPUController::refreshData()
{
    int pc0 = parent->getInfoController()->cpuInfo().pc0;

    rebuildGuards();
    rebuildInstructions(pc0, pc0 != m_lastPc0);
    rebuildTrace();
    m_lastPc0 = pc0;

    emit cpuChanged();
}

QVector<Si2600InstructionModel::Row>
Si2600CPUController::disassembleWindow(int base, int pc0, int &pcRow) const
{
    Si2600Controller::Suspended suspended;
    auto &debugger = Si2600Controller::core().cpu.debugger;
    auto numbers = dasmNumbers();

    QVector<Si2600InstructionModel::Row> rows;
    rows.reserve(256);
    pcRow = -1;
    u16 addr = u16(base);

    for (int i = 0; i < 256; i++) {

        isize len = 0;

        Si2600InstructionModel::Row row;
        row.addrValue = int(addr);
        row.addr = QString::fromStdString(debugger.disassemble(addr, "%p", numbers));
        row.bytes = QString::fromStdString(debugger.disassemble(addr, "%b", numbers));
        row.instr = QString::fromStdString(debugger.disassemble(addr, "%i", numbers, &len));
        row.isPC = row.addrValue == pc0;

        // 0 = no breakpoint, 1 = enabled breakpoint, 2 = disabled breakpoint
        if (auto nr = guardAt(m_breakpoints, row.addrValue); nr >= 0) {
            row.breakpoint = m_breakpoints[nr].enabled ? 1 : 2;
        }

        if (row.isPC) pcRow = i;
        rows.append(row);

        addr += len > 0 ? u16(len) : 1;
    }

    return rows;
}

void
Si2600CPUController::rebuildInstructions(int pc0, bool allowReanchor)
{
    int pcRow = -1;
    auto rows = disassembleWindow(m_instrBase, pc0, pcRow);

    // Follow the program counter if it has left the listing. If it has not
    // moved, the user has scrolled to another address on purpose.
    if (pcRow < 0 && allowReanchor) {

        m_instrBase = pc0;
        rows = disassembleWindow(m_instrBase, pc0, pcRow);
    }

    m_instructionModel.setRows(rows);
    m_pcRow = pcRow;
}

void
Si2600CPUController::rebuildTrace()
{
    Si2600Controller::Suspended suspended;
    auto &debugger = Si2600Controller::core().cpu.debugger;
    auto numbers = dasmNumbers();

    QVector<Si2600TraceModel::Row> rows;
    isize count = debugger.loggedInstructions();
    rows.reserve(int(count));

    for (isize i = 0; i < count; i++) {

        rows.append({
            .addrValue = int(debugger.logEntry(i).pc),
            .addr = QString::fromStdString(debugger.disassembleRecorded(i, "%p", numbers)),
            .flags = QString::fromStdString(debugger.disassembleRecorded(i, "%f", numbers)),
            .instr = QString::fromStdString(debugger.disassembleRecorded(i, "%i", numbers))
        });
    }

    m_traceModel.setRows(rows);
}

void
Si2600CPUController::rebuildGuards()
{
    Si2600Controller::Suspended suspended;

    auto collect = [](const GuardsAPI &guards) {

        std::vector<GuardInfo> result;
        for (isize i = 0; i < guards.elements(); i++) {
            if (auto guard = guards.guardNr(i)) result.push_back(*guard);
        }
        return result;
    };

    m_breakpoints = collect(Si2600Controller::core().cpu.breakpoints);
    m_watchpoints = collect(Si2600Controller::core().cpu.watchpoints);
}

int
Si2600CPUController::guardAt(const std::vector<GuardInfo> &guards, int addr)
{
    for (size_t i = 0; i < guards.size(); i++) {
        if (int(guards[i].addr) == addr) return int(i);
    }
    return -1;
}

QVariantList
Si2600CPUController::toList(const std::vector<GuardInfo> &guards) const
{
    QVariantList result;

    for (size_t i = 0; i < guards.size(); i++) {

        result.append(QVariantMap {
            { "addr", formatNumber(guards[i].addr, 4) },
            { "enabled", guards[i].enabled }
        });
    }
    return result;
}

void
Si2600CPUController::jumpTo(int addr)
{
    m_instrBase = addr & 0xFFFF;
    rebuildInstructions(parent->getInfoController()->cpuInfo().pc0, false);
    emit cpuChanged();
}

void
Si2600CPUController::cycleBreakpoint(int addr)
{
    if (auto nr = guardAt(m_breakpoints, addr); nr >= 0) {
        toggleBreakpointNr(nr);
    } else {
        addBreakpoint(addr);
    }
}

void
Si2600CPUController::toggleBreakpoint(int addr)
{
    if (auto nr = guardAt(m_breakpoints, addr); nr >= 0) {
        removeBreakpointNr(nr);
    } else {
        addBreakpoint(addr);
    }
}

void
Si2600CPUController::addBreakpoint(int addr)
{
    Si2600Controller::core().cpu.breakpoints.setAtAsync(u16(addr));
    refresh();
}

void
Si2600CPUController::toggleBreakpointNr(int nr)
{
    Si2600Controller::core().cpu.breakpoints.toggleAsync(nr);
    refresh();
}

void
Si2600CPUController::removeBreakpointNr(int nr)
{
    Si2600Controller::core().cpu.breakpoints.removeAsync(nr);
    refresh();
}

void
Si2600CPUController::moveBreakpointNr(int nr, int addr)
{
    Si2600Controller::core().cpu.breakpoints.moveToAsync(nr, u16(addr));
    refresh();
}

void
Si2600CPUController::addWatchpoint(int addr)
{
    Si2600Controller::core().cpu.watchpoints.setAtAsync(u16(addr));
    refresh();
}

void
Si2600CPUController::toggleWatchpointNr(int nr)
{
    Si2600Controller::core().cpu.watchpoints.toggleAsync(nr);
    refresh();
}

void
Si2600CPUController::removeWatchpointNr(int nr)
{
    Si2600Controller::core().cpu.watchpoints.removeAsync(nr);
    refresh();
}

void
Si2600CPUController::moveWatchpointNr(int nr, int addr)
{
    Si2600Controller::core().cpu.watchpoints.moveToAsync(nr, u16(addr));
    refresh();
}

void
Si2600CPUController::clearTrace()
{
    {
        Si2600Controller::Suspended suspended;
        Si2600Controller::core().cpu.debugger.clearLog();
    }
    refresh();
}
