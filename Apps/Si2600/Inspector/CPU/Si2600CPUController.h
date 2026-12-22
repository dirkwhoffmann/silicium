// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Inspector/Si2600InspectorController.h"
#include "Si2600InstructionModel.h"
#include "Si2600TraceModel.h"
#include "Tiara.h"
#include <QVariantList>

/* Controller of the CPU inspector. It provides a disassembly around the program
 * counter, the recorded instructions, and the lists of breakpoints and
 * watchpoints. The registers are provided by the info controller.
 */
class Si2600CPUController : public Si2600InspectorController {

    Q_OBJECT

    // Both models live as long as the controller. They are updated in place, so
    // the views keep their scroll positions.
    Si2600InstructionModel m_instructionModel;
    Si2600TraceModel m_traceModel;

    std::vector<tiara::GuardInfo> m_breakpoints;
    std::vector<tiara::GuardInfo> m_watchpoints;

    // Address of the first disassembled instruction and the row that holds the
    // program counter (-1 if it is outside of the listing)
    int m_instrBase = 0xF000;
    int m_pcRow = -1;

    // Value of the program counter at the latest refresh
    int m_lastPc0 = -1;

  public:

    explicit Si2600CPUController(Si2600Controller *parent = nullptr);

    Q_PROPERTY(QObject *instructions READ instructions CONSTANT)
    Q_PROPERTY(int pcRow READ pcRow NOTIFY cpuChanged)
    Q_PROPERTY(QObject *trace READ trace CONSTANT)
    Q_PROPERTY(QVariantList breakpoints READ breakpoints NOTIFY cpuChanged)
    Q_PROPERTY(QVariantList watchpoints READ watchpoints NOTIFY cpuChanged)

    // Lets the disassembly start at an address
    Q_INVOKABLE void jumpTo(int addr);

    // Sets a breakpoint. If there is one at this address, it is enabled or
    // disabled (cycleBreakpoint) or removed (toggleBreakpoint).
    Q_INVOKABLE void cycleBreakpoint(int addr);
    Q_INVOKABLE void toggleBreakpoint(int addr);

    Q_INVOKABLE void addBreakpoint(int addr);
    Q_INVOKABLE void toggleBreakpointNr(int nr);
    Q_INVOKABLE void removeBreakpointNr(int nr);
    Q_INVOKABLE void moveBreakpointNr(int nr, int addr);
    Q_INVOKABLE void addWatchpoint(int addr);
    Q_INVOKABLE void toggleWatchpointNr(int nr);
    Q_INVOKABLE void removeWatchpointNr(int nr);
    Q_INVOKABLE void moveWatchpointNr(int nr, int addr);

    // Forgets the recorded instructions
    Q_INVOKABLE void clearTrace();

  protected:

    void refreshData() override;

  private:

    QObject *instructions() { return &m_instructionModel; }
    int pcRow() const { return m_pcRow; }
    QObject *trace() { return &m_traceModel; }
    QVariantList breakpoints() const { return toList(m_breakpoints); }
    QVariantList watchpoints() const { return toList(m_watchpoints); }

    // Returns the number of the guard that observes an address (-1 if there is none)
    static int guardAt(const std::vector<tiara::GuardInfo> &guards, int addr);

    // Converts a list of guards for the view
    QVariantList toList(const std::vector<tiara::GuardInfo> &guards) const;

    QVector<Si2600InstructionModel::Row> disassembleWindow(int base, int pc0, int &pcRow) const;

    void rebuildInstructions(int pc0, bool allowReanchor);
    void rebuildTrace();
    void rebuildGuards();

  signals:

    void cpuChanged();
};
