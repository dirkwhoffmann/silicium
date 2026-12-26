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
import Silicium.Controllers
import Sulfur

/* The menu bar of the Hub. It is either native (see HubWindow) or a part of the
 * icon bar (see HubIconBar).
 */
SuMenuBar {

    id: root

    required property HubActions actions

    // As tall as the buttons of the toolbar
    delegate: SuMenuBarItem { implicitHeight: Size.controlHeight(Size.regular) }

    // The icons are meant for the context menus
    component Item: SuMenuItem { showIcon: false }

    // Resets a section of the sidebar
    component ResetItem: Item {

        required property string section

        onTriggered: {

            root.actions.reset.uuid = section
            root.actions.reset.trigger()
        }
    }

    //
    // Hub menu
    //

    SuMenu {

        title: qsTr("Hub")

        Item { action: root.actions.showAbout }
        SuMenuSeparator { }
        Item { action: root.actions.settings }
        SuMenuSeparator { }
        Item { action: root.actions.quit }
    }

    //
    // File menu
    //

    SuMenu {

        title: qsTr("File")

        Item { action: root.actions.onboarding }

        SuMenu {

            title: qsTr("New for")

            // Native menus show the text of an action, even if it is overridden
            Item { text: qsTr("C64..."); onTriggered: root.actions.onboardingC64.trigger() }
            Item { text: qsTr("Amiga..."); onTriggered: root.actions.onboardingAmiga.trigger() }
            Item { text: qsTr("Atari 2600..."); onTriggered: root.actions.onboardingAtari.trigger() }
        }

        Item { action: root.actions.open }
        SuMenuSeparator { }

        SuMenu {

            title: qsTr("Reset Library")

            ResetItem { text: qsTr("C64"); section: root.actions.sc.CATEGORY_C64 }
            ResetItem { text: qsTr("Amiga"); section: root.actions.sc.CATEGORY_AMIGA }
            ResetItem { text: qsTr("Atari 2600"); section: root.actions.sc.CATEGORY_ATARI }
        }
    }

    //
    // Machine menu
    //

    SuMenu {

        title: qsTr("Machine")

        Item { action: root.actions.start }
        SuMenuSeparator { }
        Item { action: root.actions.machine.rename }
        Item { action: root.actions.machine.clone }
        Item { action: root.actions.machine.move }
        SuMenuSeparator { }
        Item { action: root.actions.machine.showInFinder }
        Item { action: root.actions.machine.copyPath }
        SuMenuSeparator { }

        SuMenu {

            title: qsTr("Snapshot")

            Item { action: root.actions.restore }
            Item { action: root.actions.snapshot.rename }
            Item { action: root.actions.snapshot.deleteSnapshot }
        }

        SuMenuSeparator { }
        Item { action: root.actions.machine.remove }
        Item { action: root.actions.machine.trash }
    }

    //
    // View menu
    //

    SuMenu {

        title: qsTr("View")

        Item { action: root.actions.toolbar }
        Item { action: root.actions.sidebar }
        SuMenuSeparator { }
        Item { action: root.actions.info }
        Item { action: root.actions.logger }
        Item { action: root.actions.dashboard }
        SuMenuSeparator { }
        Item { action: root.actions.previous }
        Item { action: root.actions.next }
        SuMenuSeparator { }
        Item { action: root.actions.fullScreen }
    }

    //
    // Help menu
    //

    SuMenu {

        title: qsTr("Help")

        Item { action: root.actions.website }
        Item { action: root.actions.reportIssue }
        SuMenuSeparator { }
        Item { action: root.actions.showCredits }
    }
}
