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
// Central definition of all Si2600 window actions
//

Item {

    id: root

    readonly property Si2600Controller atari: Si2600Controller
    required property var configWindowRef
    required property var piaInspectorRef
    required property var cpuInspectorRef
    required property var memoryInspectorRef
    required property var tiaInspectorRef
    required property var audioInspectorRef
    required property var xrayInspectorRef
    required property var logicAnalyzerRef
    required property var eventsInspectorRef
    required property var chromeRef
    required property var canvasOverlayRef
    required property var aboutWindowRef
    required property var attachCartridgeDialogRef
    required property var exportSnapshotDialogRef
    required property var importSnapshotDialogRef
    required property var windowRef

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
    property alias openPIAInspector: openPIAInspectorAction
    property alias openCPUInspector: openCPUInspectorAction
    property alias openMemoryInspector: openMemoryInspectorAction
    property alias openTIAInspector: openTIAInspectorAction
    property alias openAudioInspector: openAudioInspectorAction
    property alias openXRayInspector: openXRayInspectorAction
    property alias openLogicAnalyzer: openLogicAnalyzerAction
    property alias openEventsInspector: openEventsInspectorAction
    property alias retroShell: retroShellAction
    property alias logger: loggerAction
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
    property alias pressSelect: pressSelectAction
    property alias pressReset: pressResetAction
    property alias toggleColor: toggleColorAction
    property alias toggleDifficultyA: toggleDifficultyAAction
    property alias toggleDifficultyB: toggleDifficultyBAction
    property alias attachCartridge: attachCartridgeAction
    property alias detachCartridge: detachCartridgeAction
    property alias saveWorkspace: saveWorkspaceAction
    property alias saveAs: saveAsAction
    property alias saveSnapshot: saveSnapshotAction
    property alias loadSnapshot: loadSnapshotAction
    property alias browseSnapshots: browseSnapshotsAction
    property alias exportSnapshot: exportSnapshotAction
    property alias importSnapshot: importSnapshotAction

    Action {

        id: configAction
        text: qsTr("Open Configurator")
        shortcut: StandardKey.Preferences
        onTriggered: configWindowRef.showPage(configWindowRef.currentIndex)
    }

    Action {

        id: openPIAInspectorAction
        text: qsTr("PIA...")
        onTriggered: {

            piaInspectorRef.show()
            piaInspectorRef.raise()
            piaInspectorRef.requestActivate()
        }
    }

    Action {

        id: openTIAInspectorAction
        text: qsTr("TIA...")
        onTriggered: {

            tiaInspectorRef.show()
            tiaInspectorRef.raise()
            tiaInspectorRef.requestActivate()
        }
    }

    Action {

        id: openAudioInspectorAction
        text: qsTr("Audio...")
        onTriggered: {

            audioInspectorRef.show()
            audioInspectorRef.raise()
            audioInspectorRef.requestActivate()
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

        id: openLogicAnalyzerAction
        text: qsTr("Logic Analyzer...")
        onTriggered: {

            logicAnalyzerRef.show()
            logicAnalyzerRef.raise()
            logicAnalyzerRef.requestActivate()
        }
    }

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

    // RetroShell and the Logger share a single overlay slot (see Si2600Window's
    // "Overlay" section), so opening one closes the other. Both actions'
    // "checked"/"isOpen" state is read by the toolbar buttons, which stay
    // pressed down for as long as their panel is the one showing.
    Action {

        id: retroShellAction
        text: atari.retroShell ? qsTr("Close RetroShell") : qsTr("Open RetroShell")
        onTriggered: {

            if (atari.retroShell) {
                atari.retroShell = false
            } else {
                canvasOverlayRef.loggerOpen = false
                atari.retroShell = true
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
                atari.retroShell = false
                canvasOverlayRef.loggerOpen = true
            }
        }
    }

    Action {

        id: quitAction
        text: qsTr("&Quit")
        shortcut: root.quitShortcut
        onTriggered: Qt.quit()
    }

    Action {

        id: pauseAction
        text: atari.isPaused ? qsTr("Run") : qsTr("Pause")
        onTriggered: atari.runOrPause()
    }

    Action {

        id: resetAction
        text: qsTr("Reset")
        shortcut: "Ctrl+R"
        onTriggered: atari.reset()
    }

    Action {

        id: powerAction
        text: atari.isPoweredOn ? qsTr("Power Off") : qsTr("Power On")
        onTriggered: atari.powerOnOrOff()
    }

    Action {

        id: debugAction
        text: qsTr("Debug Panel")
        onTriggered: {

            atari.toggleDebugPanel()
        }
    }

    // Edit menu commands (see Si2600Menu's Edit menu).
    Action {

        id: captureOrReleaseMouseAction
        text: atari.mouseCaptured ? qsTr("Release Mouse") : qsTr("Capture Mouse")
        shortcut: Preferences.mouseHotkey
        enabled: atari.mouseCaptured ? Preferences.releaseMouseByPressing
                                     : Preferences.retainMouseByPressing
        onTriggered: atari.captureOrReleaseMouse()
    }

    Action {

        id: hardResetAction
        text: qsTr("Hard Reset")
        shortcut: "Ctrl+Meta+R"
        onTriggered: atari.reset()
    }

    Action {

        id: softResetAction
        text: qsTr("Soft Reset")
        onTriggered: atari.softReset()
    }

    Action {

        id: brkAction
        text: qsTr("BRK")
        onTriggered: atari.brk()
    }

    Action {

        id: stepOverAction
        text: qsTr("Step Over")
        enabled: atari.isPaused
        onTriggered: atari.stepOver()
    }

    Action {

        id: stepIntoAction
        text: qsTr("Step Into")
        enabled: atari.isPaused
        onTriggered: atari.stepInto()
    }

    Action {

        id: stepCycleAction
        text: qsTr("Step Cycle")
        enabled: atari.isPaused
        onTriggered: atari.stepCycle()
    }

    Action {

        id: finishLineAction
        text: qsTr("Finish Line")
        enabled: atari.isPaused
        onTriggered: atari.finishLine()
    }

    Action {

        id: finishFrameAction
        text: qsTr("Finish Frame")
        enabled: atari.isPaused
        onTriggered: atari.finishFrame()
    }

    Action {

        id: toggleWarpAction
        text: qsTr("Toggle Warp Mode")
        shortcut: "Meta+Tab"
        onTriggered: atari.toggleWarp()
    }

    // Inspector number format (Si2600InspectorToolbar's format menu). Values
    // mirror Si2600Controller.format: 0 = hex, 1 = hex padded, 2 = decimal,
    // 3 = decimal padded.
    Action {

        id: formatHexAction
        text: qsTr("Hex")
        checkable: true
        checked: atari.format === 0
        onTriggered: atari.format = 0
    }

    Action {

        id: formatHexPaddedAction
        text: qsTr("Hex, zero padded")
        checkable: true
        checked: atari.format === 1
        onTriggered: atari.format = 1
    }

    Action {

        id: formatDecimalAction
        text: qsTr("Decimal")
        checkable: true
        checked: atari.format === 2
        onTriggered: atari.format = 2
    }

    Action {

        id: formatDecimalPaddedAction
        text: qsTr("Decimal, zero padded")
        checkable: true
        checked: atari.format === 3
        onTriggered: atari.format = 3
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
    // Console
    //

    Action {

        id: pressSelectAction
        text: qsTr("Press Game Select")
        onTriggered: atari.pressSelect()
    }

    Action {

        id: pressResetAction
        text: qsTr("Press Game Reset")
        onTriggered: atari.pressReset()
    }

    Action {

        id: toggleColorAction
        text: qsTr("Black and White")
        checkable: true
        checked: atari.info.blackWhite
        onTriggered: atari.toggleColor()
    }

    Action {

        id: toggleDifficultyAAction
        text: qsTr("Left Player: Easy (B)")
        checkable: true
        checked: atari.info.easyA
        onTriggered: atari.toggleDifficultyA()
    }

    Action {

        id: toggleDifficultyBAction
        text: qsTr("Right Player: Easy (B)")
        checkable: true
        checked: atari.info.easyB
        onTriggered: atari.toggleDifficultyB()
    }

    //
    // Files
    //

    Action {

        id: attachCartridgeAction
        text: qsTr("Attach Cartridge...")
        shortcut: StandardKey.Open
        onTriggered: attachCartridgeDialogRef.open()
    }

    Action {

        id: detachCartridgeAction
        text: qsTr("Detach Cartridge")
        enabled: atari.media.cartridgeAttached
        onTriggered: atari.media.detachCartridge()
    }

    // A machine that has been launched without an RVM needs a name first
    Action {

        id: saveWorkspaceAction
        text: qsTr("Save Workspace")
        shortcut: root.saveShortcut
        enabled: !atari.hasRVM || !atari.readOnly
        onTriggered: atari.hasRVM ? atari.saveWorkspaceAsync() : windowRef.saveAs()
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
        enabled: !atari.readOnly && atari.isPoweredOn
        onTriggered: atari.saveSnapshotAsync()
    }

    Action {

        id: loadSnapshotAction
        text: qsTr("Restore Latest Snapshot")
        enabled: atari.hasRVM
        onTriggered: atari.revertSnapshot()
    }

    Action {

        id: browseSnapshotsAction
        text: qsTr("Browse Snapshots")
        enabled: atari.hasRVM
        onTriggered: atari.browseSnapshots()
    }

    Action {

        id: exportSnapshotAction
        text: qsTr("Export Snapshot...")
        enabled: atari.isPoweredOn
        onTriggered: exportSnapshotDialogRef.open()
    }

    Action {

        id: importSnapshotAction
        text: qsTr("Open Snapshot File...")
        onTriggered: importSnapshotDialogRef.open()
    }
}
