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
import Silicium.Assets
import Silicium.Controllers
import Silicium.Preferences
import Sulfur

VMWindow {

    id: root

    property SiAmController amiga: SiAmController
    // The canvas is the screen of a TV (the zoom settings stretch the picture)
    property real aspectRatio: 4.0 / 3.0
    property alias actions: siActions

    topPadding: 0

    flags: Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint
    Palette.appearance: Preferences.appearance
    Palette.theme: Preferences.colorTheme

    // References from VMWindow
    chromeRef: chrome
    controllerRef: amiga
    actionsRef: siActions
    canvasRef: wrapper

    title: ""

    // The native menu bar (see SiAmChrome for the custom one)
    Component {

        id: nativeMenuComponent

        SiAmMenu {

            window: root
        }
    }

    menuBar: AppController.customMenu ? null : nativeMenuComponent.createObject(root)

    //
    // Main area
    //

    SiAmChrome {

        id: chrome
        window: root
        anchors.fill: parent
        z: 10
    }

    CanvasWrapper {

        id: wrapper
        anchors.fill: parent
        anchors.topMargin: chrome.canvasStart
        anchors.bottomMargin: parent.height - chrome.canvasEnd
        aspectRatio: root.aspectRatio
        resizeMode: Preferences.resizeMode
        fadeIn: true
        poweredBySource: Assets.iconUrl(Assets.PoweredByVA)

        onClicked: {

            if (Preferences.retainMouseByClicking && !canvasOverlay.visible) {
                if (root.amiga.isRunning) { root.amiga.captureMouse() }
            }
        }

        onDoubleClicked: {

            if (Preferences.retainMouseByDoubleClicking && !canvasOverlay.visible) {
                if (root.amiga.isRunning) { root.amiga.captureMouse() }
            }
        }

        SiAmCanvas {

            id: canvas
        }
    }

    Item {

        id: overlayArea

        anchors.fill: parent
        anchors.topMargin: chrome.overlayStart
        anchors.bottomMargin: parent.height - chrome.overlayEnd
    }

    //
    // Pause overlay
    //

    /*
    PauseOverlay {

        id: pauseOverlay

        anchors.top: overlayArea.top
        anchors.right: overlayArea.right
        anchors.topMargin: Style.largeSpacing
        anchors.rightMargin: Style.largeSpacing
        controller: root.amiga
    }
    */

    //
    // Drop area
    //

    SiAmDropOverlay {

        anchors.fill: overlayArea
        window: root
    }

    //
    // Consoles
    //

    SiAmCanvasOverlay {

        id: canvasOverlay
        anchors.fill: overlayArea
    }

    //
    // Debug panel
    //

    SiAmDevPanel {

        x: 20
        y: chrome.chromeHeight + Style.mediumSpacing
        visible: root.amiga.debugPanel && Preferences.developerMode
    }

    //
    // Busy box, shown while the machine has a status to report
    //

    SuBusyDialog {

        id: busyDialog
        active: root.amiga.status !== ""
        topInset: chrome.titleBarInset
    }

    //
    // Actions
    //

    SiAmActions {

        id: siActions
        windowRef: root
        aboutWindowRef: aboutWindow
        configWindowRef: configWindow
        keyboardSheetRef: keyboardSheet
        keyboardWindowRef: keyboardWindow
        remoteWindowRef: remoteWindow
        cpuInspectorRef: cpuInspectorWindow
        logicAnalyzerRef: logicAnalyzerWindow
        xrayInspectorRef: xrayInspectorWindow
        ciaInspectorRef: ciaInspectorWindow
        memoryInspectorRef: memoryInspectorWindow
        agnusInspectorRef: agnusInspectorWindow
        copperInspectorRef: copperInspectorWindow
        blitterInspectorRef: blitterInspectorWindow
        paulaInspectorRef: paulaInspectorWindow
        deniseInspectorRef: deniseInspectorWindow
        portInspectorRef: portInspectorWindow
        eventsInspectorRef: eventsInspectorWindow
        hardDiskCreatorRef: hardDiskCreatorDialog
        userDialogRef: userDialog
        diskCreatorRef: diskCreatorDialog
        insertDiskDialogRef: insertDiskDialog
        addDisksDialogRef: addDisksDialog
        exportDiskDialogRef: exportDiskDialog
        attachHdDialogRef: attachHdDialog
        exportHdDialogRef: exportHdDialog
        insertDiscDialogRef: insertDiscDialog
        addDiscsDialogRef: addDiscsDialog
        canvasOverlayRef: canvasOverlay
        chromeRef: chrome
    }

    //
    // File dialogs
    //

    FileDialog {

        id: insertDiskDialog
        title: qsTr("Insert Disk")
        nameFilters: [qsTr("Disk images (*.adf *.dms *.exe *.img *.st *.zip *.gz)"), qsTr("All files (*)")]

        property int driveNr: 0

        onAccepted: root.chooseMedium(selectedFile, root.amiga.media.diskSuffixes, (url) => root.amiga.media.insertDisk(driveNr, url))
    }

    FileDialog {

        id: addDisksDialog
        title: qsTr("Add Disks to the Virtual Machine")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Disk images (*.adf *.adz *.eadf *.dms *.exe *.img *.st *.zip)"), qsTr("All files (*)")]

        onAccepted: root.amiga.media.addIncludedDisks(selectedFiles)
    }

    FileDialog {

        id: exportDiskDialog
        title: qsTr("Export Disk")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Disk image (*.adf)")]
        defaultSuffix: "adf"

        property int driveNr: 0

        onAccepted: root.amiga.media.exportDisk(driveNr, selectedFile)
    }

    FileDialog {

        id: attachHdDialog
        title: qsTr("Attach Hard Drive")
        nameFilters: [qsTr("Hard drive images (*.hdf *.hdz *.zip)"), qsTr("All files (*)")]

        property int driveNr: 0

        onAccepted: root.chooseMedium(selectedFile, root.amiga.media.hdSuffixes, (url) => root.amiga.media.attachHdAsync(driveNr, url))
    }

    FileDialog {

        id: exportHdDialog
        title: qsTr("Export Hard Drive")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Hard drive image (*.hdf)")]
        defaultSuffix: "hdf"

        property int driveNr: 0

        onAccepted: root.amiga.media.exportHd(driveNr, selectedFile)
    }

    FileDialog {

        id: addDiscsDialog
        title: qsTr("Add Discs to the Virtual Machine")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Disc images (*.iso *.cue *.bin *.zip)"), qsTr("All files (*)")]

        onAccepted: root.amiga.media.addIncludedDiscs(selectedFiles)
    }

    FileDialog {

        id: insertDiscDialog
        title: qsTr("Insert Disc")
        nameFilters: [qsTr("Disc images (*.iso *.cue *.bin *.zip)"), qsTr("All files (*)")]

        onAccepted: root.chooseMedium(selectedFile, root.amiga.media.discSuffixes, (url) => root.amiga.media.insertDisc(url))
    }

    //
    // Auxiliary windows
    //

    SiAbout {

        id: aboutWindow
        visible: false
        appName: "SiAmiga"
        iconSource: Assets.iconUrl(Assets.AppVa)
        tagline: qsTr("Amiga Virtual Machine")
    }

    SiAmDiskCreator {

        id: diskCreatorDialog
    }

    SiAmHardDiskCreator {

        id: hardDiskCreatorDialog
    }

    SiAmConfigWindow {

        id: configWindow
    }

    KeyboardSheet {

        id: keyboardSheet
        anchors.horizontalCenter: parent.horizontalCenter
        slideTop: overlayArea.y
        z: 2

        SiAmKeyboardPanel {

            // A left click presses the key and dismisses the sheet. A right
            // click only toggles the key, so the sheet stays open.
            onKeyActivated: (button) => { if (button === Qt.LeftButton) keyboardSheet.shown = false }
        }
    }

    SiAmKeyboardWindow {

        id: keyboardWindow
    }

    SiAmRemoteWindow {

        id: remoteWindow
    }

    SiAmCPUPanel {

        id: cpuInspectorWindow
        actions: root.actions
    }

    SiAmLogicAnalyzerPanel {

        id: logicAnalyzerWindow
        actions: root.actions
    }

    SiAmXRayPanel {

        id: xrayInspectorWindow
        actions: root.actions
    }

    SiAmCIAPanel {

        id: ciaInspectorWindow
        actions: root.actions
    }

    SiAmMemoryPanel {

        id: memoryInspectorWindow
        actions: root.actions
    }

    SiAmAgnusPanel {

        id: agnusInspectorWindow
        actions: root.actions
    }

    SiAmCopperPanel {

        id: copperInspectorWindow
        actions: root.actions
    }

    SiAmBlitterPanel {

        id: blitterInspectorWindow
        actions: root.actions
    }

    SiAmPaulaPanel {

        id: paulaInspectorWindow
        actions: root.actions
    }

    SiAmDenisePanel {

        id: deniseInspectorWindow
        actions: root.actions
    }

    SiAmPortPanel {

        id: portInspectorWindow
        actions: root.actions
    }

    SiAmEventsPanel {

        id: eventsInspectorWindow
        actions: root.actions
    }
}
