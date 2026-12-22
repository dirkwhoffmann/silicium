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
#include "Tiara.h"
#include <QStringList>

// Controller of the PIA inspector, which shows the ports, the timer, and the
// interrupt logic
class Si2600PIAController : public Si2600InspectorController {

    Q_OBJECT

    tiara::PIAInfo m_info { };

  public:

    explicit Si2600PIAController(Si2600Controller *parent = nullptr);

    Q_PROPERTY(int portAReg READ portAReg NOTIFY piaChanged)
    Q_PROPERTY(int portADir READ portADir NOTIFY piaChanged)
    Q_PROPERTY(int portAExt READ portAExt NOTIFY piaChanged)
    Q_PROPERTY(int portAPort READ portAPort NOTIFY piaChanged)
    Q_PROPERTY(QStringList portALabels READ portALabels CONSTANT)

    Q_PROPERTY(int portBReg READ portBReg NOTIFY piaChanged)
    Q_PROPERTY(int portBDir READ portBDir NOTIFY piaChanged)
    Q_PROPERTY(int portBExt READ portBExt NOTIFY piaChanged)
    Q_PROPERTY(int portBPort READ portBPort NOTIFY piaChanged)
    Q_PROPERTY(QStringList portBLabels READ portBLabels CONSTANT)

    Q_PROPERTY(int intim READ intim NOTIFY piaChanged)
    Q_PROPERTY(int counter READ counter NOTIFY piaChanged)
    Q_PROPERTY(int interval READ interval NOTIFY piaChanged)

    Q_PROPERTY(int intena READ intena NOTIFY piaChanged)
    Q_PROPERTY(int instat READ instat NOTIFY piaChanged)

    Q_PROPERTY(bool timerIrqEnabled READ timerIrqEnabled NOTIFY piaChanged)
    Q_PROPERTY(bool timerIrqPending READ timerIrqPending NOTIFY piaChanged)
    Q_PROPERTY(bool edgeIrqEnabled READ edgeIrqEnabled NOTIFY piaChanged)
    Q_PROPERTY(bool edgeIrqPending READ edgeIrqPending NOTIFY piaChanged)
    Q_PROPERTY(bool posEdgeDetect READ posEdgeDetect NOTIFY piaChanged)

  protected:

    void refreshData() override;

  private:

    int portAReg() const { return m_info.portA.reg; }
    int portADir() const { return m_info.portA.dir; }
    int portAExt() const { return m_info.portA.ext; }
    int portAPort() const { return m_info.portA.port; }
    QStringList portALabels() const;

    int portBReg() const { return m_info.portB.reg; }
    int portBDir() const { return m_info.portB.dir; }
    int portBExt() const { return m_info.portB.ext; }
    int portBPort() const { return m_info.portB.port; }
    QStringList portBLabels() const;

    int intim() const { return m_info.timer.intim; }
    // The core counts up to 1024 in all modes. Only the lower bits matter.
    int counter() const { return int(m_info.timer.counter & (m_info.timer.interval - 1)); }
    int interval() const { return int(m_info.timer.interval); }

    int intena() const { return m_info.irq.intena; }
    int instat() const { return m_info.irq.instat; }

    bool timerIrqEnabled() const { return m_info.irq.intena & 0x80; }
    bool timerIrqPending() const { return m_info.irq.instat & 0x80; }
    bool edgeIrqEnabled() const { return m_info.irq.intena & 0x40; }
    bool edgeIrqPending() const { return m_info.irq.instat & 0x40; }
    bool posEdgeDetect() const { return m_info.irq.posEdgeDetect; }

  signals:

    void piaChanged();
};
