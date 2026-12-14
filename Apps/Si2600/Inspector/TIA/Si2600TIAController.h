// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Inspector/TIA/Si2600TIARegController.h"
#include <QVariantMap>

// Controller of the TIA inspector, which shows the registers, the
// graphics objects, the collisions, and the inputs
class Si2600TIAController : public Si2600TIARegController {

    Q_OBJECT

    QVariantList m_palette;

  public:

    using Si2600TIARegController::Si2600TIARegController;

    // Color registers (value and color)
    Q_PROPERTY(QVariantList colors READ colors NOTIFY tiaChanged)

    // Details of the graphics objects
    Q_PROPERTY(QVariantList players READ players NOTIFY tiaChanged)
    Q_PROPERTY(QVariantList missiles READ missiles NOTIFY tiaChanged)
    Q_PROPERTY(QVariantMap ball READ ball NOTIFY tiaChanged)
    Q_PROPERTY(QVariantMap playfield READ playfield NOTIFY tiaChanged)

    // Collisions and input lines (name and state)
    Q_PROPERTY(QVariantList collisions READ collisions NOTIFY tiaChanged)
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY tiaChanged)

    // Beam control
    Q_PROPERTY(bool vsync READ vsync NOTIFY tiaChanged)
    Q_PROPERTY(bool vblank READ vblank NOTIFY tiaChanged)

    // Collision latches (two bits per collision register, starting with CXM0P)
    Q_PROPERTY(int cx READ cx NOTIFY tiaChanged)

    // The 128 colors of the TV standard that is in use
    Q_PROPERTY(QVariantList palette READ palette NOTIFY paletteChanged)

    // Writes one of the 128 colors into a color register and locks the register
    Q_INVOKABLE void setColor(int nr, int color);

  protected:

    void refreshData() override;

  private:

    QVariantList colors() const;
    QVariantList players() const;
    QVariantList missiles() const;
    QVariantMap ball() const;
    QVariantMap playfield() const;
    QVariantList collisions() const;
    QVariantList inputs() const;
    bool vsync() const { return reg(tiara::TIA_VSYNC) & 0x02; }
    bool vblank() const { return reg(tiara::TIA_VBLANK) & 0x02; }
    int cx() const;
    QVariantList palette() const { return m_palette; }

  signals:

    void paletteChanged();
};
