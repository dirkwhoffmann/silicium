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

/* The actions of a single library item (a virtual machine, a snapshot, or a
 * section of the sidebar). They are shared by the menu bar, which operates on the
 * selected item, and the context menu, which operates on the clicked item.
 */
Item {

    id: root

    // The actions of the Hub. Not typed to avoid a cyclic dependency.
    required property var actions

    // The item
    property string uuid: ""
    property string name: ""
    property bool isVM: false
    property bool isSnapshot: false
    property bool readOnly: false

    /* Silicium's own folder is out of sight. Its files don't stay behind. Reads
     * the number of machines to get updated when the library changes.
     */
    readonly property bool isOwned: isVM && !readOnly && HubController.vCount >= 0 && HubController.ownsVM(uuid)

    property alias rename: renameAction
    property alias clone: cloneAction
    property alias move: moveAction
    property alias showInFinder: showInFinderAction
    property alias copyPath: copyPathAction
    property alias remove: removeAction
    property alias trash: trashAction
    property alias deleteSnapshot: deleteAction

    // Sent if the user wants to edit the name
    signal editName()

    Action {

        id: renameAction
        icon.name: "edit_square"
        text: "Rename"
        enabled: (root.isVM || root.isSnapshot) && !root.readOnly
        onTriggered: root.editName()
    }

    Action {

        id: cloneAction
        icon.name: "content_copy"
        text: "Clone..."
        enabled: root.isVM

        onTriggered: {

            root.actions.clone.uuid = root.uuid
            root.actions.clone.trigger()
        }
    }

    Action {

        id: moveAction
        icon.name: "drive_file_move"
        text: "Move..."
        enabled: root.isVM && !root.readOnly

        onTriggered: {

            root.actions.move.uuid = root.uuid
            root.actions.move.name = root.name
            root.actions.move.folder = HubController.folderOf(root.uuid)
            root.actions.move.trigger()
        }
    }

    Action {

        id: showInFinderAction
        icon.name: "folder_open"
        text: Qt.platform.os === "osx" ? "Show in Finder"
            : Qt.platform.os === "windows" ? "Show in Explorer" : "Show in File Manager"
        enabled: root.isVM && !root.readOnly
        onTriggered: HubController.showInFinder(root.uuid)
    }

    Action {

        id: copyPathAction
        icon.name: "content_paste"
        text: "Copy Path"
        enabled: root.isVM && !root.readOnly
        onTriggered: HubController.copyPath(root.uuid)
    }

    Action {

        id: removeAction
        icon.name: "ink_eraser"
        text: "Remove from Library"
        enabled: root.isVM && !root.readOnly && !root.isOwned
        onTriggered: HubController.removeVM(root.uuid)
    }

    Action {

        id: trashAction
        icon.name: "delete"
        text: "Move to Trash"
        enabled: root.isOwned

        // No need to ask. The file can be recovered from the trash.
        onTriggered: HubController.removeVM(root.uuid)
    }

    Action {

        id: deleteAction
        icon.name: "delete"
        text: "Delete"
        enabled: root.isSnapshot && !root.readOnly
        onTriggered: HubController.removeVM(root.uuid)
    }
}
