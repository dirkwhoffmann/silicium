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

/* Controller of the X-Ray inspector. It only serves the window (toolbar and
 * beam position). The settings are options of the core, which the panel
 * accesses via Si2600ConfigController.
 */
class Si2600XRayController : public Si2600InspectorController {

    Q_OBJECT

  public:

    using Si2600InspectorController::Si2600InspectorController;
};
