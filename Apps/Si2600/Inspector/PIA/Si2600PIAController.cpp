// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600PIAController.h"
#include "Si2600Controller.h"

Si2600PIAController::Si2600PIAController(Si2600Controller *parent)
    : Si2600InspectorController(parent)
{

}

void
Si2600PIAController::refreshData()
{
    {
        Si2600Controller::Suspended suspended;
        m_info = Si2600Controller::core().pia.getInfo();
    }
    emit piaChanged();
}

QStringList
Si2600PIAController::portALabels() const
{
    return {
        "Up", "Down", "Left", "Right",
        "Up", "Down", "Left", "Right"
    };
}

QStringList
Si2600PIAController::portBLabels() const
{
    return {
        "Reset Button", "Select Button", "Unused", "Color Switch",
        "Unused", "Unused", "P0 Difficulty", "P1 Difficulty"
    };
}
