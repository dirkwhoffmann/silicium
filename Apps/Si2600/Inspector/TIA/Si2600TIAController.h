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
#include <QVariantMap>

// Controller of the TIA inspector, which shows the graphics objects, the
// collisions, the inputs, the sound channels, and the audio buffer
class Si2600TIAController : public Si2600InspectorController {

    Q_OBJECT

    tiara::TIAInfo m_info { };
    tiara::AudioPortMetrics m_audio { };

  public:

    explicit Si2600TIAController(AtariController *parent = nullptr);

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

    // Sound channels and statistics of the audio buffer
    Q_PROPERTY(QVariantList channels READ channels NOTIFY tiaChanged)
    Q_PROPERTY(int audioFill READ audioFill NOTIFY tiaChanged)
    Q_PROPERTY(int underflows READ underflows NOTIFY tiaChanged)
    Q_PROPERTY(int overflows READ overflows NOTIFY tiaChanged)

  protected:

    void refreshData() override;

  private:

    int reg(long nr) const { return m_info.regs[nr]; }

    QVariantList colors() const;
    QVariantList players() const;
    QVariantList missiles() const;
    QVariantMap ball() const;
    QVariantMap playfield() const;
    QVariantList collisions() const;
    QVariantList inputs() const;
    bool vsync() const { return reg(tiara::TIA_VSYNC) & 0x02; }
    bool vblank() const { return reg(tiara::TIA_VBLANK) & 0x02; }
    QVariantList channels() const;
    int audioFill() const { return int(100.0 * m_audio.fillLevel); }
    int underflows() const { return int(m_audio.bufferUnderflows); }
    int overflows() const { return int(m_audio.bufferOverflows); }

  signals:

    void tiaChanged();
};
