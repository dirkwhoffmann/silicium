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

/* A submenu listing the media that are kept in the virtual machine (see
 * MediaFolder).
 */
SuMenu {

    id: root

    // The URLs of the media
    property var files: []

    // Indicates if the machine is write-protected
    property bool readOnly: false

    // The user wants to insert a medium, to add files, or to see the folder
    signal selected(string url)
    signal add()
    signal browse()

    // Write-protected machines without media have nothing to offer here
    enabled: !readOnly || files.length > 0

    // One item per medium
    Instantiator {
        model: root.files
        delegate: SuMenuItem {
            required property string modelData

            text: decodeURIComponent(modelData.substring(modelData.lastIndexOf("/") + 1))
            onTriggered: root.selected(modelData)
        }
        onObjectAdded: (index, object) => root.insertDynamicItem(index, object)
        onObjectRemoved: (index, object) => root.removeItem(object)
    }

    SuMenuSeparator { }
    SuMenuItem {
        text: qsTr("Add...")
        enabled: !root.readOnly
        onTriggered: root.add()
    }
    SuMenuItem {
        text: Qt.platform.os === "osx" ? qsTr("Show in Finder")
            : Qt.platform.os === "windows" ? qsTr("Show in Explorer") : qsTr("Show in File Manager")
        onTriggered: root.browse()
    }
}
