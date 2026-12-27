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
import Silicium.Assets
import Sulfur

/* A toolbar button with a menu of all models the emulator can run as. Choosing
 * a model emits selected(). If a machine is switched on, the user is asked
 * first, because the machine is restarted.
 */
SuBarButton {

    id: root

    // Names of the models
    property var models: []

    // The model that fits the current configuration (-1 if none does)
    property int currentIndex: -1

    // Whether the machine is switched on
    property bool poweredOn: false

    // True while the menu is open
    readonly property bool menuOpen: menu.visible

    signal selected(int index)

    phosphor: "desktop-tower"
    text: qsTr("Power On As")
    tooltip: menuOpen ? "" : text
    highlighted: menuOpen

    onClicked: menu.open()

    SuMenu {

        id: menu
        y: root.height

        Repeater {

            model: root.models

            SuMenuItem {

                required property int index
                required property string modelData

                text: modelData
                checkable: true
                checked: root.currentIndex === index

                onTriggered: {

                    // The click has replaced the binding
                    checked = Qt.binding(() => root.currentIndex === index)

                    if (root.poweredOn) {
                        dialog.openFor(index)
                    } else {
                        root.selected(index)
                    }
                }
            }
        }
    }

    SuUserDialog {

        id: dialog

        property int index: 0

        function openFor(index) {

            dialog.index = index
            dialog.open()
        }

        parent: Overlay.overlay

        titleText: qsTr("Restart Virtual Machine")
        badgeSource: Assets.iconUrl(Assets.Help)
        bodyText: qsTr("The virtual machine is switched on. It will be set up as \"%1\" and restarted. " +
                       "Everything in its memory will be lost.").arg(root.models[index] ?? "")
                  + "\n\n" + qsTr("Do you want to continue?")

        buttons: Dialog.Cancel | Dialog.Ok
        okLabel: qsTr("Restart")

        onAccepted: root.selected(index)
    }
}
