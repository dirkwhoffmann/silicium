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

// Controller of the audio inspector, which shows both sound channels of the TIA
// and the audio buffer
class Si2600AudioController : public Si2600TIARegController {

    Q_OBJECT

    tiara::AudioPortMetrics m_metrics { };

  public:

    using Si2600TIARegController::Si2600TIARegController;

    // Shift registers of both sound channels (new bits enter at bit 0)
    Q_PROPERTY(QVariantList units READ units NOTIFY tiaChanged)

    // Statistics of the audio buffer
    Q_PROPERTY(int fillLevel READ fillLevel NOTIFY tiaChanged)
    Q_PROPERTY(int underflows READ underflows NOTIFY tiaChanged)
    Q_PROPERTY(int overflows READ overflows NOTIFY tiaChanged)

  protected:

    void refreshData() override;

  private:

    QVariantList units() const;
    int fillLevel() const { return int(100.0 * m_metrics.fillLevel); }
    int underflows() const { return int(m_metrics.bufferUnderflows); }
    int overflows() const { return int(m_metrics.bufferOverflows); }
};
