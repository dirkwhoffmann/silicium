// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Controller.h"
#include "utl/common.h"
#include "utl/chrono/Time.h"

class Si2600Controller;

/* Measures the speed of the machine. update() is called once per rendered
 * frame by Si2600Renderer::tick().
 */
class Si2600ActivityController : public Controller {

    Q_OBJECT

    Si2600Controller *parent = nullptr;

    double m_atariMhz  = 0.0; // Emulator frequency
    double m_atariFps  = 0.0; // Emulator refresh rate
    double m_hostLoad  = 0.0; // Host CPU load
    double m_hostFps   = 0.0; // Host refresh rate
    double m_audioFill = 0.0; // Audio fill level

    // Latched values of the previous measurement
    i64 latchedCycle = 0;
    i64 latchedFrame = 0;
    utl::Time latchedTime = 0;

  public:

    explicit Si2600ActivityController(Si2600Controller *parent = nullptr);

    void update();

    Q_PROPERTY(double atariMhz READ atariMhz NOTIFY activityChanged)
    Q_PROPERTY(double atariFps READ atariFps NOTIFY activityChanged)
    Q_PROPERTY(double hostLoad READ hostLoad NOTIFY activityChanged)
    Q_PROPERTY(double hostFps READ hostFps NOTIFY activityChanged)
    Q_PROPERTY(double audioFill READ audioFill NOTIFY activityChanged)

    Q_PROPERTY(QString atariMhzString READ atariMhzString NOTIFY activityChanged)
    Q_PROPERTY(QString atariFpsString READ atariFpsString NOTIFY activityChanged)
    Q_PROPERTY(QString hostLoadString READ hostLoadString NOTIFY activityChanged)
    Q_PROPERTY(QString hostFpsString READ hostFpsString NOTIFY activityChanged)
    Q_PROPERTY(QString audioFillString READ audioFillString NOTIFY activityChanged)

  private:

    double atariMhz() const { return m_atariMhz; }
    double atariFps() const { return m_atariFps; }
    double hostLoad() const { return m_hostLoad; }
    double hostFps() const { return m_hostFps; }
    double audioFill() const { return m_audioFill; }

    QString atariMhzString() const;
    QString atariFpsString() const;
    QString hostLoadString() const;
    QString hostFpsString() const;
    QString audioFillString() const;

  signals:

    void activityChanged();
};
