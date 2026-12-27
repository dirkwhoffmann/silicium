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
import Silicium.Preferences

//
// Central definition of all SiC64 window actions
//

Item {

    id: root

    readonly property SiC64Controller c64: SiC64Controller
    required property var configWindowRef
    required property var keyboardSheetRef
    required property var keyboardWindowRef
    required property var eventsInspectorRef
    required property var ciaInspectorRef
    required property var xrayInspectorRef
    required property var logicAnalyzerRef
    required property var cpuInspectorRef
    required property var memoryInspectorRef
    required property var vicInspectorRef
    required property var sidInspectorRef
    required property var chromeRef
    required property var canvasOverlayRef
    required property var aboutWindowRef
    required property var windowRef
    required property var userDialogRef
    required property var insertDiskDialogRef
    required property var addDisksDialogRef
    required property var addTapesDialogRef
    required property var addCartridgesDialogRef
    required property var diskCreatorRef
    required property var diskExporterRef
    required property var insertTapeDialogRef
    required property var exportTapeDialogRef
    required property var attachCartridgeDialogRef
    required property var exportCartridgeDialogRef

    // Shortcuts of the View menu items
    readonly property string toolbarShortcut: "Ctrl+Alt+T"
    readonly property string statusBarShortcut: "Ctrl+Alt+B"
    readonly property var quitShortcut: StandardKey.Quit
    readonly property var saveShortcut: StandardKey.Save
    readonly property string saveAsShortcut: "Ctrl+Shift+S"

    property alias config: configAction
    property alias toggleCommandBar: toggleCommandBarAction
    property alias toggleStatusBar: toggleStatusBarAction
    property alias showAbout: showAboutAction
    property alias quit: quitAction
    property alias openEventsInspector: openEventsInspectorAction
    property alias openCIAInspector: openCIAInspectorAction
    property alias openXRayInspector: openXRayInspectorAction
    property alias openLogicAnalyzer: openLogicAnalyzerAction
    property alias openCPUInspector: openCPUInspectorAction
    property alias openMemoryInspector: openMemoryInspectorAction
    property alias openVICInspector: openVICInspectorAction
    property alias openSIDInspector: openSIDInspectorAction
    property alias retroShell: retroShellAction
    property alias logger: loggerAction
    property alias keyboard: keyboardAction
    property alias keyboardWindowAction: kbdWindowAction
    property alias saveWorkspace: saveWorkspaceAction
    property alias saveAs: saveAsAction
    property alias saveSnapshot: saveSnapshotAction
    property alias loadSnapshot: loadSnapshotAction
    property alias browseSnapshots: browseSnapshotsAction
    property alias pause: pauseAction
    property alias reset: resetAction
    property alias power: powerAction
    property alias debug: debugAction
    property alias captureOrReleaseMouse: captureOrReleaseMouseAction
    property alias hardReset: hardResetAction
    property alias softReset: softResetAction
    property alias brk: brkAction
    property alias stepOver: stepOverAction
    property alias stepInto: stepIntoAction
    property alias stepCycle: stepCycleAction
    property alias finishLine: finishLineAction
    property alias finishFrame: finishFrameAction
    property alias toggleWarp: toggleWarpAction
    property alias formatHex: formatHexAction
    property alias formatHexPadded: formatHexPaddedAction
    property alias formatDecimal: formatDecimalAction
    property alias formatDecimalPadded: formatDecimalPaddedAction

    Action {

        id: configAction
        text: qsTr("Open Configurator")
        shortcut: StandardKey.Preferences
        onTriggered: configWindowRef.showPage(configWindowRef.currentIndex)
    }

    // The toolbar's inspector button (SiC64Toolbar.qml) and the C64 menu's
    // "Inspector" item (SiC64Menu.qml) both show a small picker ("CIA...",
    // "Events...") rather than triggering one of these directly; each shows
    // or raises its window (there's exactly one of each -- see
    // SiC64Window.qml) when picked.
    Action {

        id: openEventsInspectorAction
        text: qsTr("Events...")
        onTriggered: {

            eventsInspectorRef.show()
            eventsInspectorRef.raise()
            eventsInspectorRef.requestActivate()
        }
    }

    Action {

        id: openCIAInspectorAction
        text: qsTr("CIA...")
        onTriggered: {

            ciaInspectorRef.show()
            ciaInspectorRef.raise()
            ciaInspectorRef.requestActivate()
        }
    }

    Action {

        id: openVICInspectorAction
        text: qsTr("VICII...")
        onTriggered: {

            vicInspectorRef.show()
            vicInspectorRef.raise()
            vicInspectorRef.requestActivate()
        }
    }

    Action {

        id: openSIDInspectorAction
        text: qsTr("SID...")
        onTriggered: {

            sidInspectorRef.show()
            sidInspectorRef.raise()
            sidInspectorRef.requestActivate()
        }
    }

    Action {

        id: openLogicAnalyzerAction
        text: qsTr("Logic Analyzer...")
        onTriggered: {

            logicAnalyzerRef.show()
            logicAnalyzerRef.raise()
            logicAnalyzerRef.requestActivate()
        }
    }

    Action {

        id: openXRayInspectorAction
        text: qsTr("XRay...")
        onTriggered: {

            xrayInspectorRef.show()
            xrayInspectorRef.raise()
            xrayInspectorRef.requestActivate()
        }
    }

    Action {

        id: openCPUInspectorAction
        text: qsTr("CPU...")
        onTriggered: {

            cpuInspectorRef.show()
            cpuInspectorRef.raise()
            cpuInspectorRef.requestActivate()
        }
    }

    Action {

        id: openMemoryInspectorAction
        text: qsTr("Memory...")
        onTriggered: {

            memoryInspectorRef.show()
            memoryInspectorRef.raise()
            memoryInspectorRef.requestActivate()
        }
    }

    // RetroShell and the Logger share a single overlay slot (see SiC64Window's
    // "Overlay" section), so opening one closes the other. Both actions'
    // "checked"/"isOpen" state is read by the toolbar buttons, which stay
    // pressed down for as long as their panel is the one showing.
    Action {

        id: retroShellAction
        text: c64.retroShell ? qsTr("Close RetroShell") : qsTr("Open RetroShell")
        onTriggered: {

            if (c64.retroShell) {
                c64.retroShell = false
            } else {
                canvasOverlayRef.loggerOpen = false
                c64.retroShell = true
            }
        }
    }

    Action {

        id: loggerAction

        property bool isOpen: canvasOverlayRef.loggerOpen

        text: canvasOverlayRef.loggerOpen ? qsTr("Close Logger") : qsTr("Open Logger")
        onTriggered: {

            if (canvasOverlayRef.loggerOpen) {
                canvasOverlayRef.loggerOpen = false
            } else {
                c64.retroShell = false
                canvasOverlayRef.loggerOpen = true
            }
        }
    }

    // Opens the keyboard as a sheet that slides down from the top of the
    // window. Triggered by the keyboard toolbar button.
    Action {

        id: keyboardAction

        property bool isOpen: keyboardSheetRef.shown

        text: qsTr("Open Keyboard")
        onTriggered: { keyboardSheetRef.shown = !keyboardSheetRef.shown }
    }

    // Opens the keyboard as a standalone window. Triggered by the "Show ..."
    // item in the Keyboard menu.
    Action {

        id: kbdWindowAction
        text: qsTr("Open Keyboard Window")
        onTriggered: {

            keyboardWindowRef.show()
            keyboardWindowRef.raise()
            keyboardWindowRef.requestActivate()
        }
    }

    Action {

        id: saveWorkspaceAction
        text: qsTr("Save Workspace")
        shortcut: root.saveShortcut
        enabled: !c64.readOnly
        onTriggered: c64.saveWorkspaceAsync()
    }

    Action {

        id: saveAsAction
        text: qsTr("Save As...")
        shortcut: root.saveAsShortcut
        onTriggered: windowRef.saveAs()
    }

    Action {

        id: saveSnapshotAction
        text: qsTr("Take Snapshot")
        onTriggered: c64.saveSnapshotAsync()
    }

    Action {

        id: loadSnapshotAction
        text: qsTr("Restore Latest Snapshot")
        onTriggered: c64.revertSnapshot()
    }

    Action {

        id: browseSnapshotsAction
        text: qsTr("Browse Snapshots")
        onTriggered: c64.browseSnapshots()
    }

    Action {

        id: quitAction
        text: qsTr("&Quit")
        shortcut: root.quitShortcut
        onTriggered: Qt.quit()
    }

    Action {

        id: pauseAction
        text: c64.isPaused ? qsTr("Run") : qsTr("Pause")
        onTriggered: c64.runOrPause()
    }

    Action {

        id: resetAction
        text: qsTr("Reset")
        shortcut: "Ctrl+R"
        onTriggered: c64.reset()
    }

    Action {

        id: powerAction
        text: c64.isPoweredOn ? qsTr("Power Off") : qsTr("Power On")
        onTriggered: c64.powerOnOrOff()
    }

    Action {

        id: debugAction
        text: qsTr("Debug Panel")
        onTriggered: {

            c64.toggleDebugPanel()
        }
    }

    // Edit menu commands (see SiC64Menu's Edit menu).
    Action {

        id: captureOrReleaseMouseAction
        text: c64.mouseCaptured ? qsTr("Release Mouse") : qsTr("Capture Mouse")
        shortcut: Preferences.mouseHotkey
        enabled: c64.mouseCaptured ? Preferences.releaseMouseByPressing
                                     : Preferences.retainMouseByPressing
        onTriggered: c64.captureOrReleaseMouse()
    }

    Action {

        id: hardResetAction
        text: qsTr("Hard Reset")
        shortcut: "Ctrl+Meta+R"
        onTriggered: c64.reset()
    }

    Action {

        id: softResetAction
        text: qsTr("Soft Reset")
        onTriggered: c64.softReset()
    }

    Action {

        id: brkAction
        text: qsTr("BRK")
        onTriggered: c64.brk()
    }

    Action {

        id: stepOverAction
        text: qsTr("Step Over")
        enabled: c64.isPaused
        onTriggered: c64.stepOver()
    }

    Action {

        id: stepIntoAction
        text: qsTr("Step Into")
        enabled: c64.isPaused
        onTriggered: c64.stepInto()
    }

    Action {

        id: stepCycleAction
        text: qsTr("Step Cycle")
        enabled: c64.isPaused
        onTriggered: c64.stepCycle()
    }

    Action {

        id: finishLineAction
        text: qsTr("Finish Line")
        enabled: c64.isPaused
        onTriggered: c64.finishLine()
    }

    Action {

        id: finishFrameAction
        text: qsTr("Finish Frame")
        enabled: c64.isPaused
        onTriggered: c64.finishFrame()
    }

    Action {

        id: toggleWarpAction
        text: qsTr("Toggle Warp Mode")
        shortcut: "Meta+Tab"
        onTriggered: c64.toggleWarp()
    }

    // Inspector number format (SiC64InspectorToolbar's format menu). Values
    // mirror SiC64Controller.format: 0 = hex, 1 = hex padded, 2 = decimal,
    // 3 = decimal padded.
    Action {

        id: formatHexAction
        text: qsTr("Hex")
        checkable: true
        checked: c64.format === 0
        onTriggered: c64.format = 0
    }

    Action {

        id: formatHexPaddedAction
        text: qsTr("Hex, zero padded")
        checkable: true
        checked: c64.format === 1
        onTriggered: c64.format = 1
    }

    Action {

        id: formatDecimalAction
        text: qsTr("Decimal")
        checkable: true
        checked: c64.format === 2
        onTriggered: c64.format = 2
    }

    Action {

        id: formatDecimalPaddedAction
        text: qsTr("Decimal, zero padded")
        checkable: true
        checked: c64.format === 3
        onTriggered: c64.format = 3
    }

    // View menu commands. The state they toggle belongs to the chrome.
    Action {

        id: toggleCommandBarAction
        text: qsTr("Toolbar")
        shortcut: root.toolbarShortcut
        checkable: true
        checked: chromeRef.showCommandBar
        onTriggered: chromeRef.showCommandBar = !chromeRef.showCommandBar
    }

    Action {

        id: toggleStatusBarAction
        text: qsTr("Status Bar")
        shortcut: root.statusBarShortcut
        checkable: true
        checked: chromeRef.showStatusBar
        onTriggered: chromeRef.showStatusBar = !chromeRef.showStatusBar
    }

    Action {

        id: showAboutAction
        text: qsTr("About")
        onTriggered: {

            aboutWindowRef.show()
            aboutWindowRef.raise()
            aboutWindowRef.requestActivate()
        }
    }

    //
    // Media files
    //
    // Functions rather than Actions: they take the drive they are about, and
    // an Action carries no argument. The dialogs they open are the window's.
    //

    // Runs 'proceed', after asking first if the disk in the drive holds
    // changes that have not been saved (unless the preferences say not to ask)
    function proceedWithUnsavedFloppyDisk(driveNr, proceed) {

        if (Preferences.ejectWithoutAsking || !c64.media.hasModifiedDisk(driveNr)) {
            proceed()
            return
        }

        const dialog = userDialogRef
        dialog.titleText = qsTr("Drive %1 contains an unsaved disk.").arg(driveNr)
        dialog.bodyText = qsTr("Your changes will be lost if you proceed.")
        dialog.buttons = Dialog.Cancel | Dialog.Ok
        dialog.okLabel = qsTr("Proceed")
        dialog.acceptedCallback = proceed
        dialog.open()
    }

    function insertDiskAction(driveNr) {

        proceedWithUnsavedFloppyDisk(driveNr, function () {
            insertDiskDialogRef.driveNr = driveNr
            insertDiskDialogRef.open()
        })
    }

    function newDiskAction(driveNr) {

        proceedWithUnsavedFloppyDisk(driveNr, function () {
            diskCreatorRef.driveNr = driveNr
            diskCreatorRef.open()
        })
    }

    function exportDiskAction(driveNr) {

        diskExporterRef.driveNr = driveNr
        diskExporterRef.open()
    }

    function ejectDiskAction(driveNr) {

        proceedWithUnsavedFloppyDisk(driveNr, function () {
            c64.media.ejectDisk(driveNr)
        })
    }

    function insertRecentDiskAction(driveNr, index) {

        windowRef.chooseMedium(c64.media.recentDisks[index], c64.media.diskSuffixes, function (url) {
            proceedWithUnsavedFloppyDisk(driveNr, function () {
                c64.media.insertDisk(driveNr, url)
            })
        })
    }

    // Inserts a disk that is kept in the virtual machine, and warns first where
    // changes are at stake
    function insertIncludedDiskAction(driveNr, url) {

        proceedWithUnsavedFloppyDisk(driveNr, function () {
            c64.media.insertDisk(driveNr, url)
        })
    }

    // Ask for media to keep in the virtual machine
    function addIncludedDisksAction() {
        addDisksDialogRef.open()
    }

    function addIncludedTapesAction() {
        addTapesDialogRef.open()
    }

    function addIncludedCartridgesAction() {
        addCartridgesDialogRef.open()
    }

    function insertTapeAction() {
        insertTapeDialogRef.open()
    }

    function insertRecentTapeAction(index) {

        windowRef.chooseMedium(c64.media.recentTapes[index], c64.media.tapeSuffixes, function (url) {
            c64.media.insertTape(url)
        })
    }

    function exportTapeAction() {
        exportTapeDialogRef.open()
    }

    function attachCartridgeAction() {
        attachCartridgeDialogRef.open()
    }

    function attachRecentCartridgeAction(index) {

        windowRef.chooseMedium(c64.media.recentCartridges[index], c64.media.cartridgeSuffixes, function (url) {
            c64.media.attachCartridge(url)
        })
    }

    function exportCartridgeAction() {
        exportCartridgeDialogRef.open()
    }
}
