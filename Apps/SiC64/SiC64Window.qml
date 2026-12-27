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

    property SiC64Controller c64: SiC64Controller
    // The canvas is the screen of a TV (the zoom settings stretch the picture)
    property real aspectRatio: 4.0 / 3.0
    property alias actions: siActions

    topPadding: 0

    flags: Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint
    Palette.appearance: Preferences.appearance
    Palette.theme: Preferences.colorTheme

    // References from VMWindow
    chromeRef: chrome
    controllerRef: c64
    actionsRef: siActions
    canvasRef: wrapper

    title: ""

    // The native menu bar (see SiC64Chrome for the custom one)
    Component {

        id: nativeMenuComponent

        SiC64Menu {

            window: root
        }
    }

    menuBar: AppController.customMenu ? null : nativeMenuComponent.createObject(root)

    //
    // Main area
    //

    SiC64Chrome {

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
        poweredBySource: Assets.iconUrl(Assets.PoweredByVC)

        onClicked: {

            if (Preferences.retainMouseByClicking && !canvasOverlay.visible) {
                if (root.c64.isRunning) { root.c64.captureMouse() }
            }
        }

        onDoubleClicked: {
            if (Preferences.retainMouseByDoubleClicking && !canvasOverlay.visible) {
                if (root.c64.isRunning) { root.c64.captureMouse() }
            }
        }

        SiC64Canvas {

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
    // Drop area
    //

    SiC64DropOverlay {

        anchors.fill: overlayArea
        window: root
    }

    //
    // Consoles
    //

    SiC64CanvasOverlay {

        id: canvasOverlay
        anchors.fill: overlayArea
    }

    //
    // Debug panel
    //

    SiC64DevPanel {

        x: 20
        y: chrome.chromeHeight + Style.mediumSpacing
        visible: root.c64.debugPanel && Preferences.developerMode
    }

    //
    // Actions
    //

    SiC64Actions {

        id: siActions
        windowRef: root
        configWindowRef: configWindow
        keyboardSheetRef: keyboardSheet
        keyboardWindowRef: keyboardWindow
        eventsInspectorRef: eventsInspectorWindow
        ciaInspectorRef: ciaInspectorWindow
        xrayInspectorRef: xrayInspectorWindow
        logicAnalyzerRef: logicAnalyzerWindow
        cpuInspectorRef: cpuInspectorWindow
        memoryInspectorRef: memoryInspectorWindow
        vicInspectorRef: vicInspectorWindow
        sidInspectorRef: sidInspectorWindow
        chromeRef: chrome
        canvasOverlayRef: canvasOverlay
        aboutWindowRef: aboutWindow
        userDialogRef: userDialog
        insertDiskDialogRef: insertDiskDialog
        addDisksDialogRef: addDisksDialog
        addTapesDialogRef: addTapesDialog
        addCartridgesDialogRef: addCartridgesDialog
        diskCreatorRef: diskCreatorDialog
        diskExporterRef: diskExporterDialog
        insertTapeDialogRef: insertTapeDialog
        exportTapeDialogRef: exportTapeDialog
        attachCartridgeDialogRef: attachCartridgeDialog
        exportCartridgeDialogRef: exportCartridgeDialog
    }

    //
    // Busy box, shown while the machine has a status to report
    //

    SuBusyDialog {

        id: busyDialog
        active: root.c64.status !== ""
        topInset: chrome.titleBarInset
    }

    //
    // File dialogs
    //

    FileDialog {

        id: insertDiskDialog
        title: qsTr("Insert Disk")
        nameFilters: [qsTr("Disk images (*.d64 *.g64 *.t64 *.prg *.p00 *.zip *.gz)"), qsTr("All files (*)")]

        property int driveNr: 8

        onAccepted: root.chooseMedium(selectedFile, root.c64.media.diskSuffixes, (url) => root.c64.media.insertDisk(driveNr, url))
    }

    FileDialog {

        id: insertTapeDialog
        title: qsTr("Insert Tape")
        nameFilters: [qsTr("Tape images (*.tap *.zip *.gz)"), qsTr("All files (*)")]

        onAccepted: root.chooseMedium(selectedFile, root.c64.media.tapeSuffixes, (url) => root.c64.media.insertTape(url))
    }

    FileDialog {

        id: addDisksDialog
        title: qsTr("Add Disks to the Virtual Machine")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Disk images (*.d64 *.g64 *.t64 *.prg *.p00 *.zip)"), qsTr("All files (*)")]

        onAccepted: root.c64.media.addIncludedDisks(selectedFiles)
    }

    FileDialog {

        id: addTapesDialog
        title: qsTr("Add Tapes to the Virtual Machine")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Tape images (*.tap *.zip)"), qsTr("All files (*)")]

        onAccepted: root.c64.media.addIncludedTapes(selectedFiles)
    }

    FileDialog {

        id: addCartridgesDialog
        title: qsTr("Add Cartridges to the Virtual Machine")
        fileMode: FileDialog.OpenFiles
        nameFilters: [qsTr("Cartridge images (*.crt *.zip)"), qsTr("All files (*)")]

        onAccepted: root.c64.media.addIncludedCartridges(selectedFiles)
    }

    FileDialog {

        id: exportTapeDialog
        title: qsTr("Export Tape")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Tape image (*.tap)")]
        defaultSuffix: "tap"

        onAccepted: root.c64.media.exportTape(selectedFile)
    }

    FileDialog {

        id: attachCartridgeDialog
        title: qsTr("Attach Cartridge")
        nameFilters: [qsTr("Cartridge images (*.crt *.zip *.gz)"), qsTr("All files (*)")]

        onAccepted: root.chooseMedium(selectedFile, root.c64.media.cartridgeSuffixes, (url) => root.c64.media.attachCartridge(url))
    }

    FileDialog {

        id: exportCartridgeDialog
        title: qsTr("Export Cartridge")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Cartridge image (*.crt)")]
        defaultSuffix: "crt"

        onAccepted: root.c64.media.exportCartridge(selectedFile)
    }

    //
    // Auxiliary windows
    //

    SiAbout {

        id: aboutWindow
        visible: false
        appName: "SiC64"
        iconSource: Assets.iconUrl(Assets.AppVc)
        tagline: qsTr("C64 Virtual Machine")
    }

    SiC64DiskCreator {

        id: diskCreatorDialog
    }

    SiC64DiskExporter {

        id: diskExporterDialog
    }

    SiC64ConfigWindow {

        id: configWindow
    }

    KeyboardSheet {

        id: keyboardSheet
        anchors.horizontalCenter: parent.horizontalCenter
        slideTop: overlayArea.y
        z: 2

        SiC64KeyboardPanel {

            // A left click presses the key and dismisses the sheet. A right
            // click only toggles the key, so the sheet stays open.
            onKeyActivated: (button) => { if (button === Qt.LeftButton) keyboardSheet.shown = false }
        }
    }

    SiC64KeyboardWindow {

        id: keyboardWindow
    }

    SiC64EventsPanel {

        id: eventsInspectorWindow
        actions: root.actions
    }

    SiC64CIAPanel {

        id: ciaInspectorWindow
        actions: root.actions
    }

    SiC64VICPanel {

        id: vicInspectorWindow
        actions: root.actions
    }

    SiC64SIDPanel {

        id: sidInspectorWindow
        actions: root.actions
    }

    SiC64XRayPanel {

        id: xrayInspectorWindow
        actions: root.actions
    }

    SiC64LogicAnalyzerPanel {

        id: logicAnalyzerWindow
        actions: root.actions
    }

    SiC64CPUPanel {

        id: cpuInspectorWindow
        actions: root.actions
    }

    SiC64MemoryPanel {

        id: memoryInspectorWindow
        actions: root.actions
    }
}
