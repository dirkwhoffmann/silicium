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
    QVector<Si2600InstructionModel::Row> rows;
    pcRow = -1;

    for (auto &line : Si2600Controller::core().disassemble(u16(base), 256)) {

        Si2600InstructionModel::Row row;
        row.addrValue = int(line.addr);
        row.addr = QString::fromStdString(line.addrText);
        row.bytes = QString::fromStdString(line.bytes);
        row.instr = QString::fromStdString(line.instr);
        row.isPC = row.addrValue == pc0;

        // 0 = no breakpoint, 1 = enabled breakpoint, 2 = disabled breakpoint
        if (auto nr = guardAt(m_breakpoints, row.addrValue); nr >= 0) {
            row.breakpoint = m_breakpoints[nr].enabled ? 1 : 2;
        }

        if (row.isPC) pcRow = int(rows.size());
        rows.append(row);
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
    QVector<Si2600TraceModel::Row> rows;

    for (auto &line : Si2600Controller::core().getTrace()) {

        rows.append({
            .addrValue = int(line.addr),
            .addr = QString::fromStdString(line.addrText),
            .flags = QString::fromStdString(line.flags),
            .instr = QString::fromStdString(line.instr)
        });
    }

    m_traceModel.setRows(rows);
}

void
Si2600CPUController::rebuildGuards()
{
    m_breakpoints = Si2600Controller::core().getGuards(GuardType::BREAKPOINT);
    m_watchpoints = Si2600Controller::core().getGuards(GuardType::WATCHPOINT);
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
            { "nr", int(i) },
            { "addrValue", int(guards[i].addr) },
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
    Si2600Controller::core().setGuardAtAsync(GuardType::BREAKPOINT, u16(addr));
    refresh();
}

void
Si2600CPUController::toggleBreakpointNr(int nr)
{
    Si2600Controller::core().toggleGuardAsync(GuardType::BREAKPOINT, nr);
    refresh();
}

void
Si2600CPUController::removeBreakpointNr(int nr)
{
    Si2600Controller::core().removeGuardAsync(GuardType::BREAKPOINT, nr);
    refresh();
}

void
Si2600CPUController::moveBreakpointNr(int nr, int addr)
{
    Si2600Controller::core().moveGuardAsync(GuardType::BREAKPOINT, nr, u16(addr));
    refresh();
}

void
Si2600CPUController::addWatchpoint(int addr)
{
    Si2600Controller::core().setGuardAtAsync(GuardType::WATCHPOINT, u16(addr));
    refresh();
}

void
Si2600CPUController::toggleWatchpointNr(int nr)
{
    Si2600Controller::core().toggleGuardAsync(GuardType::WATCHPOINT, nr);
    refresh();
}

void
Si2600CPUController::removeWatchpointNr(int nr)
{
    Si2600Controller::core().removeGuardAsync(GuardType::WATCHPOINT, nr);
    refresh();
}

void
Si2600CPUController::moveWatchpointNr(int nr, int addr)
{
    Si2600Controller::core().moveGuardAsync(GuardType::WATCHPOINT, nr, u16(addr));
    refresh();
}

void
Si2600CPUController::clearTrace()
{
    Si2600Controller::core().clearTrace();
    refresh();
}
