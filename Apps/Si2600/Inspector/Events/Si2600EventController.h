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
#include "Si2600EventTableModel.h"

/* Controller of the Events inspector, which shows the slots of the event
 * scheduler.
 */
class Si2600EventController : public Si2600InspectorController {

    Q_OBJECT

    qint64 m_cpuProgress = 0;
    qint64 m_tiaProgress = 0;
    Si2600EventTableModel m_events { this };

  public:

    using Si2600InspectorController::Si2600InspectorController;

    Q_PROPERTY(qint64 cpuProgress MEMBER m_cpuProgress NOTIFY eventsChanged)
    Q_PROPERTY(qint64 tiaProgress MEMBER m_tiaProgress NOTIFY eventsChanged)
    Q_PROPERTY(QObject *events READ events CONSTANT)

    QObject *events() { return &m_events; }

  protected:

    void refreshData() override;

  signals:

    void eventsChanged();
};
