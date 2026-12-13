// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600PIAController.h"
#include "AtariController.h"

Si2600PIAController::Si2600PIAController(AtariController *parent)
    : Si2600InspectorController(parent)
{

}

void
Si2600PIAController::refreshData()
{
    m_info = AtariController::core().getPIAInfo();
    emit piaChanged();
}

QStringList
Si2600PIAController::portALabels() const
{
    return {
        "PA0: Up (2)", "PA1: Down (2)", "PA2: Left (2)", "PA3: Right (2)",
        "PA4: Up (1)", "PA5: Down (1)", "PA6: Left (1)", "PA7: Right (1)"
    };
}

QStringList
Si2600PIAController::portBLabels() const
{
    return {
        "PB0: Reset", "PB1: Select", "PB2", "PB3: Color",
        "PB4", "PB5", "PB6: Difficulty (1)", "PB7: Difficulty (2)"
    };
}
