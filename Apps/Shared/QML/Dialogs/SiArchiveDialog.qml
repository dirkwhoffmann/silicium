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
import Silicium.Assets
import Silicium.Controllers
import Sulfur

/* Finds the medium to insert. Call choose() with a file the user has dropped or
 * selected. Files other than archives and folders are passed on as they are. If an archive
 * contains more than one suitable file, the dialog asks which one to use. If it
 * contains none, the dialog tells why.
 */
SuUserDialog {

    id: root

    // The suitable files in the archive (objects with a name and a url)
    property var files: []

    // Called with the URL of the medium
    property var proceed: null

    function choose(url, suffixes, proceed) {

        if (!AppController.isArchive(url)) { proceed(url); return }

        const result = AppController.findMedia(url, suffixes)
        if (result.files.length === 1) { proceed(result.files[0].url); return }

        const found = result.files.length > 0
        root.files = result.files
        root.proceed = found ? proceed : null
        root.titleText = found ? qsTr("Choose a File") : qsTr("Failed to open \"%1\".").arg(result.archive)
        root.bodyText = found ? qsTr("\"%1\" contains several files. Which one do you want to use?").arg(result.archive)
                              : result.error
        root.buttons = found ? Dialog.Cancel | Dialog.Ok : Dialog.Ok
        root.sound = !found
        fileBox.currentIndex = 0
        root.open()
    }

    badgeSource: files.length > 0 ? Assets.iconUrl(Assets.Help) : SulfurSettings.dialogBadge

    SuComboBox {

        id: fileBox
        Layout.fillWidth: true
        visible: root.files.length > 0
        model: root.files
        textRole: "name"
    }

    onAccepted: if (proceed) proceed(files[fileBox.currentIndex].url)
}
