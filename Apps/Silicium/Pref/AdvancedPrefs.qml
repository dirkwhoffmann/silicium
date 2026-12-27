// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Silicium.Controllers
import Silicium.Preferences
import Sulfur

PrefPage {

    id: root
    readonly property int labelWidth: 100

    //
    // Toolbar
    //

    toolbar: PrefToolbar {

        backdrop: root.backgroundItem

        heading: "Advanced Settings"
        menuContent: [
            SuMenuItem {
                text: "Restore factory defaults..."
                onTriggered: Preferences.resetDeveloperSettings()
            }
        ]

        HSpacer { }
    }

    //
    // Main
    //

    PrefSection {

        header: "DEBUGGING"

        SuLabeledCheckBox {

            indent: root.labelWidth
            suffix: "Developer Mode"
            checked: Preferences.developerMode
            onCheckedChanged: Preferences.developerMode = checked
        }

        SuLabeledCheckBox {

            indent: root.labelWidth
            suffix: "Qt Layout Hints"
            checked: Preferences.qtDebug
            onCheckedChanged: Preferences.qtDebug = checked
        }
    }

    PrefSection {

        header: "LOGGING"

        SuLabeledCheckBox {

            indent: root.labelWidth
            suffix: "Include debug messages"
            checked: Preferences.logVerbosity === 2
            onCheckedChanged: Preferences.logVerbosity = checked ? 2 : 1
        }
    }
}
