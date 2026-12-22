// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600EventController.h"
#include "Si2600Controller.h"

using namespace tiara;

void
Si2600EventController::refreshData()
{
    // The base class has already asked the core for an update
    auto &info = parent->getInfoController()->atariInfo();

    m_cpuProgress = info.cpuProgress;
    m_tiaProgress = info.frame;

    QVector<Si2600EventTableModel::Row> rows;

    for (auto &slot : info.slotInfo) {

        Si2600EventTableModel::Row row;

        row.slot = EventSlotEnum::key(slot.slot);
        row.event = slot.eventName;
        row.pending = slot.trigger != NEVER;
        row.trigger = "none";

        if (row.pending) {

            row.due = slot.triggerRel <= 1;
            row.trigger = QString::number(slot.trigger);
            row.frame = slot.frameRel ? QString("current + %1").arg(slot.frameRel) : QString("current");
            row.vpos = formatNumber(slot.vpos, 3);
            row.hpos = formatNumber(slot.hpos, 3);
            row.remark = row.due ? QString("due in the next cycle") : QString("due in %1 cycles").arg(slot.triggerRel);
        }
        rows << row;
    }

    m_events.setRows(rows);
    emit eventsChanged();
}
