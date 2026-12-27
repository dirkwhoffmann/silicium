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

    topPadding: Style.toolbarPadding
    bottomPadding: Style.toolbarPadding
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
        anchors.margins: Style.toolbarPadding
        spacing: Style.toolbarSpacing

        //
        // Menu row
        //

        RowLayout {

            visible: root.customMenu && (!root.compact || root.menuSelected)
            spacing: Style.toolbarSpacing

            SuBarButton {

                visible: root.compact
                phosphor: "list"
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
            spacing: Style.toolbarSpacing

            SuBarButton {

                visible: root.compact
                phosphor: "list"
                tooltip: qsTr("Show Menu")
                onClicked: root.menuSelected = true
            }

            /*
            SuBarButton {

                action: actions.sidebar
                accentedUp: false
                phosphor: "sidebar-simple"
            }
            */

            SuBarButton {

                action: actions.open
                symbol: "folder"
                tooltip: "Open Virtual Machine"
            }

            SuBarButton {

                action: actions.onboardingToggle
                symbol: "add"
                checkable: true
                checked: HubController.panel == "assistant"
                tooltip: qsTr("New Virtual Machine")
            }

            HSpacer {
            }

            // The overlays
            SuBarGroup {

                SuBarButton {

                    action: actions.info
                    symbol: "info"
                    tooltip: checked ? qsTr("Hide Info") : qsTr("Show Info")
                }

                SuBarButton {

                    action: actions.logger
                    phosphor: "clipboard"
                    tooltip: checked ? qsTr("Close Logger") : qsTr("Open Logger")
                }

                SuBarButton {

                    action: actions.dashboard
                    phosphor: "chart-line"
                    tooltip: checked ? qsTr("Close Dashboard") : qsTr("Open Dashboard")
                }
            }

            HSpacer {
            }

            SuBarButton {

                action: actions.settings
                symbol: "settings"
                tooltip: qsTr("Settings")
            }
        }
    }
}
