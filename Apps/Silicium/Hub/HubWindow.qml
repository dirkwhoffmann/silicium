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
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick.Effects
import Silicium.Assets
import Silicium.Controllers
import Silicium.Preferences
import siliciumUI
import Sulfur

SiWindow {

    id: root

    readonly property string devTitle: (HubController.vInfo.uuid ?? "No UUID") + " | " + (HubController.sInfo.uuid ?? "No UUID")

    property bool closeApproved: false

    titleText: Preferences.developerMode ? devTitle : "Silicium Retro Emulator"
    visible: true
    width: 896
    height: 480 + titleBarInset + iconBar.implicitHeight
    // flags: Qt.Window | Qt.CustomizeWindowHint | Qt.WindowTitleHint

    Palette.appearance: Preferences.appearance
    Palette.theme: Preferences.colorTheme

    //
    // Lifetime
    //

    Component.onCompleted: {

        HubController.start()
    }

    Component.onDestruction: {

        HubController.stop()
    }

    onClosing: function(closeEvent) {

        if (HubController.numOpen === 0 || closeApproved) {

            Qt.quit()

        } else {

            closeEvent.accepted = false
            dialogs.close.open()
        }
    }

    //
    // Controllers
    //

    readonly property HubSidebarController sc: HubController.sidebarController

    OnboardingController {

        id: oc
    }

    //
    // Auxiliary windows
    //

    PrefWindow {

        id: preferences
    }

    SiAbout {

        id: about
        visible: false
        appName: "Silicium"
        iconSource: Assets.iconUrl(Assets.SiIcon)
        tagline: qsTr("C64, Amiga, and Atari 2600 Virtual Machines")
    }

    SiCredits {

        id: credits
    }

    //
    // Actions and Dialogs
    //

    HubDialogs {

        id: dialogs
        hc: HubController
        window: root
    }

    HubActions {

        id: actions
        hc: HubController
        sc: HubController.sidebarController
        oc: oc
        preferencesWindow: preferences
        aboutWindow: about
        creditsWindow: credits
        window: root
        openRVMDialog: dialogs.openRVM
        cloneDialog: dialogs.clone
        moveDialog: dialogs.move
        resetDialog: dialogs.reset
    }

    //
    // Native menu bar (see HubIconBar for the custom one)
    //

    Loader {

        active: !AppController.customMenu

        sourceComponent: HubMenu {

            actions: actions
        }
    }

    //
    // Toolbar and custom menu bar
    //

    showToolbar: actions.toolbar.checked

    titleBarContent: [

        SuSymbolButton {

            phosphor: "sidebar-simple"
            color: Palette.secondary
            onClicked: actions.sidebar.trigger()
        },

        SuSymbolButton {

            symbol: "page_header"
            color: Palette.secondary
            onClicked: actions.toolbar.trigger()
        }
    ]

    toolbar: HubIconBar {

        id: iconBar
        actions: actions
    }

    //
    // Main
    //

    SplitView {

        anchors.fill: parent
        spacing: 0

        // background: Rectangle { color: Palette.surface }

        handle: Item {

            implicitWidth: 2

            Row {
                anchors.centerIn: parent
                spacing: 0

                Rectangle {
                    width: 1
                    height: parent.parent.height
                    color: Palette.surface.lighter(1.15)
                }

                Rectangle {
                    width: 1
                    height: parent.parent.height
                    color: Palette.surface.darker(1.15)
                }
            }
        }

        HubSidebar {

            id: mySidebar
            sidebarController: sc
            actions: actions
            SplitView.preferredWidth: 256
            SplitView.minimumWidth: 200
            SplitView.fillHeight: true
            visible: actions.sidebar.checked
        }

        HubCanvas {

            id: canvas
            sidebarController: sc
            onboardingController: oc
            actions: actions
        }
    }

    //
    // Notifications
    //

    SuBanner {

        id: banner
        anchors.fill: parent
        anchors.leftMargin: mySidebar.visible ? mySidebar.width : 0
        duration: 5000
        z: 2
    }

    Connections {

        target: HubController

        function onShowNotification(title, message) { banner.show(message) }
    }

    //
    // Experimental
    //

}