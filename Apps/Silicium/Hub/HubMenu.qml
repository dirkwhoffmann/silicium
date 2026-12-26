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
import Sulfur

/* The menu bar of the Hub. It is either native (see HubWindow) or a part of the
 * icon bar (see HubIconBar).
 */
SuMenuBar {

    id: root

    required property HubActions actions

    // As tall as the buttons of the toolbar
    delegate: SuMenuBarItem { implicitHeight: Size.controlHeight(Size.regular) }

    //
    // Hub menu
    //

    SuMenu {

        title: qsTr("Hub")

        SuMenuItem { action: root.actions.showAbout }
    }
}
