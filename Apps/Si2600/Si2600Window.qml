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

    property AtariController atari: AtariController
    property alias actions: siActions

    width: 782
    height: 652
    minimumWidth: 400
    minimumHeight: 200
    topPadding: 0

    flags: Qt.Window | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint
    Palette.appearance: Preferences.appearance
    Palette.theme: Preferences.colorTheme

    // References from VMWindow
    chromeRef: chrome
    controllerRef: atari
    actionsRef: siActions
    canvasRef: wrapper

    title: ""

    // The native menu bar (see Si2600Chrome for the custom one)
    Component {

        id: nativeMenuComponent

        Si2600Menu {

            window: root
        }
    }

    menuBar: AppController.customMenu ? null : nativeMenuComponent.createObject(root)

    //
    // Main area
    //

    Si2600Chrome {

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
        aspectRatio: root.atari.renderer ? root.atari.renderer.aspectRatio : 4.0 / 3.0
        resizeMode: Preferences.resizeMode
        fadeIn: true
        poweredBySource: Assets.iconUrl(Assets.PoweredByTiara)

        onClicked: {

            if (Preferences.retainMouseByClicking && !canvasOverlay.visible) {
                if (root.atari.isRunning) { root.atari.captureMouse() }
            }
        }

        onDoubleClicked: {
            if (Preferences.retainMouseByDoubleClicking && !canvasOverlay.visible) {
                if (root.atari.isRunning) { root.atari.captureMouse() }
            }
        }

        Si2600Canvas {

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

    Si2600DropOverlay {

        anchors.fill: overlayArea
    }

    //
    // Consoles
    //

    Si2600CanvasOverlay {

        id: canvasOverlay
        anchors.fill: overlayArea
    }

    //
    // Debug panel
    //

    Si2600DevPanel {

        x: 20
        y: chrome.chromeHeight + Style.mediumSpacing
        visible: root.atari.debugPanel && Preferences.developerMode
    }

    //
    // Actions
    //

    Si2600Actions {

        id: siActions
        configWindowRef: configWindow
        cpuInspectorRef: cpuInspectorWindow
        memoryInspectorRef: memoryInspectorWindow
        piaInspectorRef: piaInspectorWindow
        tiaInspectorRef: tiaInspectorWindow
        audioInspectorRef: audioInspectorWindow
        xrayInspectorRef: xrayInspectorWindow
        logicAnalyzerRef: logicAnalyzerWindow
        eventsInspectorRef: eventsInspectorWindow
        chromeRef: chrome
        canvasOverlayRef: canvasOverlay
        aboutWindowRef: aboutWindow
        attachCartridgeDialogRef: attachCartridgeDialog
        exportSnapshotDialogRef: exportSnapshotDialog
        importSnapshotDialogRef: importSnapshotDialog
        windowRef: root
    }

    //
    // Busy box, shown while the machine has a status to report
    //

    SuBusyDialog {

        id: busyDialog
        active: root.atari.status !== ""
        topInset: chrome.titleBarInset
    }

    //
    // File dialogs
    //

    FileDialog {

        id: attachCartridgeDialog
        title: qsTr("Attach Cartridge")
        nameFilters: [qsTr("Cartridge images (*.a26 *.bin)"), qsTr("All files (*)")]

        onAccepted: root.atari.media.attachCartridge(selectedFile)
    }

    FileDialog {

        id: exportSnapshotDialog
        title: qsTr("Export Snapshot")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Snapshots (*.tiasnap)")]
        defaultSuffix: "tiasnap"

        onAccepted: root.atari.media.saveSnapshot(selectedFile)
    }

    FileDialog {

        id: importSnapshotDialog
        title: qsTr("Open Snapshot File")
        nameFilters: [qsTr("Snapshots (*.tiasnap)")]

        onAccepted: root.atari.media.loadSnapshot(selectedFile)
    }

    //
    // Auxiliary windows
    //

    SiAbout {

        id: aboutWindow
        visible: false
        appName: "Si2600"
        iconSource: Assets.iconUrl(Assets.AppTiara)
        tagline: qsTr("Atari 2600 Virtual Machine")
    }

    Si2600ConfigWindow {

        id: configWindow
    }

    Si2600CPUPanel {

        id: cpuInspectorWindow
        actions: root.actions
    }

    Si2600MemoryPanel {

        id: memoryInspectorWindow
        actions: root.actions
    }

    Si2600PIAPanel {

        id: piaInspectorWindow
        actions: root.actions
    }

    Si2600TIAPanel {

        id: tiaInspectorWindow
        actions: root.actions
        height: 524
    }

    Si2600AudioPanel {

        id: audioInspectorWindow
        actions: root.actions
    }

    Si2600XRayPanel {

        id: xrayInspectorWindow
        actions: root.actions
        height: 640
    }

    Si2600LogicAnalyzerPanel {

        id: logicAnalyzerWindow
        actions: root.actions
    }

    Si2600EventsPanel {

        id: eventsInspectorWindow
        actions: root.actions
    }
}
