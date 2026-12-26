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
import Silicium.Assets
import Silicium.Preferences
import Sulfur

/* The bar below the title bar. Contains the toolbar and, unless it is native, the
 * menu bar. Depending on the preferences, the menu bar is shown in a row of its
 * own or shares a single row with the toolbar. In the latter case, a burger
 * button switches between both.
 */
ToolBar {

    id: root

    required property HubActions actions

    // If false, the menu is native and the bar has no menu
    readonly property bool customMenu: AppController.customMenu

    // If true, the toolbar and the menu share a single row
    readonly property bool compact: customMenu && Preferences.chromeLayout === 1

    // Selects what is shown in the shared row
    property bool menuSelected: false

    topPadding: Style.mediumSpacing
    bottomPadding: Style.mediumSpacing
    implicitHeight: contentColumn.implicitHeight + topPadding + bottomPadding

    background: Rectangle {

        color: Palette.toolbar

        Rectangle {

            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 1
            color: Palette.toolbarBorder
        }
    }

    contentItem: ColumnLayout {

        id: contentColumn
        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.smallSpacing

        //
        // Menu row
        //

        RowLayout {

            visible: root.customMenu && (!root.compact || root.menuSelected)
            spacing: Style.smallSpacing

            SuButton {

                visible: root.compact
                phosphor: "list"
                tooltip: qsTr("Show Toolbar")
                onClicked: root.menuSelected = false
            }

            Loader {

                active: root.customMenu
                Layout.fillWidth: true

                sourceComponent: HubMenu {

                    actions: root.actions
                }
            }
        }

        //
        // Toolbar row
        //

        RowLayout {

            visible: !root.compact || !root.menuSelected
            spacing: Style.smallSpacing

            SuButton {

                visible: root.compact
                phosphor: "list"
                tooltip: qsTr("Show Menu")
                onClicked: root.menuSelected = true
            }

            /*
            SuButton {

                action: actions.sidebar
                accentedUp: false
                phosphor: "sidebar-simple"
            }
            */

            SuButton {

                action: actions.open
                symbol: "folder"
                tooltip: "Open Virtual Machine"
            }

            SuButton {

                action: actions.onboardingToggle
                symbol: "add"
                checkable: true
                checked: HubController.panel == "assistant"
                tooltip: qsTr("New Virtual Machine")
            }

            HSpacer {
            }

            SuSegmentedControl {
            
                model: [
                    {
                        symbol: "info",
                        enabled: HubController.selected !== "",
                        tooltip: HubController.overlay === "info" ? qsTr("Hide Info") : qsTr("Show Info")
                    },
                    {
                        phosphor: "clipboard",
                        tooltip: HubController.overlay === "logger" ? qsTr("Close Logger") : qsTr("Open Logger")
                    },
                    {
                        phosphor: "chart-line",
                        enabled: HubController.selected !== "",
                        tooltip: HubController.overlay === "dashboard" ? qsTr("Close Dashboard") : qsTr("Open Dashboard")
                    }
                ]
                currentIndex: HubController.overlay === "info" ? 0
                    : HubController.overlay === "logger" ? 1
                    : HubController.overlay === "dashboard" ? 2 : -1
                onActivated: (index) => [actions.info, actions.logger, actions.dashboard][index].trigger()
            }

            HSpacer {
            }

            SuButton {

                action: actions.preferences
                symbol: "settings"
                tooltip: qsTr("Open Preferences")
            }
        }
    }
}
