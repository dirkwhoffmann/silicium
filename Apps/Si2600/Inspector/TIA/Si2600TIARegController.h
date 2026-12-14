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
#include <QVariantList>

/* Base class of all inspector controllers dealing with the registers of the TIA.
 * Registers can be write-protected or watched.
 */
class Si2600TIARegController : public Si2600InspectorController {

    Q_OBJECT

    // Write-protected and watched registers (one bit per register)
    qint64 m_lockMask = 0;
    qint64 m_watchMask = 0;

  protected:

    tiara::TIAInfo m_info { };

  public:

    using Si2600InspectorController::Si2600InspectorController;

    // All writable registers (name, value, locked, watched)
    Q_PROPERTY(QVariantList registers READ registers NOTIFY tiaChanged)

    // Write-protects a register, or pauses the emulator when it is written
    Q_INVOKABLE void toggleLock(int nr) { toggle(tiara::Opt::TIA_REG_LOCK, nr); }
    Q_INVOKABLE void toggleWatch(int nr) { toggle(tiara::Opt::TIA_REG_WATCH, nr); }

  protected:

    // Subclasses call this function first and emit tiaChanged() at the end
    void refreshData() override;

    int reg(long nr) const { return m_info.regs[nr]; }

  private:

    QVariantList registers() const;
    int registerCount() const { return tiara::TIA_CXCLR + 1; }
    void toggle(tiara::Opt opt, int nr);

  signals:

    void tiaChanged();
};
