import QtQuick
import QtQuick.Controls
import Silicium.Controllers
import Silicium.Preferences

Item {

    id: root

    required property HubController hc
    required property HubSidebarController sc
    required property OnboardingController oc
    required property var preferencesWindow
    required property var aboutWindow
    required property var creditsWindow
    required property var window
    required property var openRVMDialog
    required property var cloneDialog
    required property var moveDialog
    required property var resetDialog

    property alias showAbout: showAboutAction
    property alias showCredits: showCreditsAction
    property alias website: websiteAction
    property alias reportIssue: reportIssueAction
    property alias settings: settingsAction
    property alias quit: quitAction
    property alias open: openAction
    property alias onboarding: onboardingAction
    property alias onboardingC64: onboardingC64Action
    property alias onboardingAmiga: onboardingAmigaAction
    property alias onboardingAtari: onboardingAtariAction
    property alias onboardingToggle: onboardingToggleAction
    property alias toolbar: toolbarAction
    property alias sidebar: sidebarAction
    property alias info: infoAction
    property alias logger: loggerAction
    property alias dashboard: dashboardAction
    property alias previous: previousAction
    property alias next: nextAction
    property alias fullScreen: fullScreenAction
    property alias start: startAction
    property alias restore: restoreAction
    property alias machine: machineActions
    property alias snapshot: snapshotActions
    property alias clone: cloneAction
    property alias move: moveAction
    property alias reset: resetAction
    property alias rename: renameAction

    Action {

        id: showAboutAction
        text: "About Silicium"
        onTriggered: {

            aboutWindow.show()
            aboutWindow.raise()
            aboutWindow.requestActivate()
        }
    }

    Action {

        id: settingsAction
        text: "Settings..."
        shortcut: StandardKey.Preferences
        onTriggered: {

            preferencesWindow.show()
            preferencesWindow.raise()
            preferencesWindow.requestActivate()
        }
    }

    Action {

        // Asks first if virtual machines are running (see HubWindow)
        id: quitAction
        text: "Quit Silicium"
        shortcut: StandardKey.Quit
        onTriggered: root.window.close()
    }

    Action {

        id: showCreditsAction
        text: "Credits"
        onTriggered: creditsWindow.open()
    }

    Action {

        id: websiteAction
        text: "Silicium Website"
        onTriggered: Qt.openUrlExternally("https://dirkwhoffmann.github.io/Silicium")
    }

    Action {

        id: reportIssueAction
        text: "Report an Issue"
        onTriggered: Qt.openUrlExternally("https://github.com/dirkwhoffmann/silicium/issues")
    }

    Action {

        id: openAction
        text: "Open..."
        shortcut: StandardKey.Open
        onTriggered: openRVMDialog.open()
    }

    /* Reveals the assistant on a given page.
     *
     * The platform must be assigned before the page: setting it rebuilds the
     * flow the assistant walks through (see OnboardingController::
     * buildPageList), so a page assigned first would momentarily not be part
     * of its own flow.
     */
    function startOnboarding(platform, page) {

        hc.panel = "assistant"
        oc.platform = platform
        oc.name = "" // Start over with the suggested name
        oc.page = page
    }

    Action {

        id: onboardingAction
        text: "New Virtual Machine..."
        shortcut: StandardKey.New
        onTriggered: root.startOnboarding("c64", "welcome")
    }

    Action {

        id: onboardingC64Action
        text: "New Virtual C64"
        onTriggered: root.startOnboarding("c64", "c64Model")
    }

    Action {

        id: onboardingAmigaAction
        text: "New Virtual Amiga"
        onTriggered: root.startOnboarding("amiga", "amigaModel")
    }

    Action {

        id: onboardingAtariAction
        text: "New Virtual Atari 2600"
        onTriggered: root.startOnboarding("atari", "atariModel")
    }

    Action {

        /* The icon bar's button, which closes the assistant when it is
         * already open. The per-platform actions above deliberately do not
         * toggle: hitting '+' on the Amiga row while the C64 assistant is
         * showing should switch to the Amiga flow, not dismiss the panel.
         */
        id: onboardingToggleAction
        text: "New Virtual Machine"
        onTriggered: {
            if (hc.panel === "assistant") {
                hc.selectionChanged()
            } else {
                root.startOnboarding("c64", "welcome")
            }
        }
    }

    Action {

        // Checked if the toolbar is visible
        id: toolbarAction
        checkable: true
        checked: true
        text: "Toolbar"
        shortcut: "Ctrl+Alt+T"
    }

    Action {

        // Checked if the sidebar is visible
        id: sidebarAction
        checkable: true
        checked: true
        text: "Sidebar"
        shortcut: "Ctrl+Alt+S"
    }

    // Shows or hides an overlay. Checked if the overlay is visible.
    component OverlayAction: Action {

        required property string overlay

        checkable: true
        checked: root.hc.overlay === overlay
        onTriggered: {

            root.hc.overlay = root.hc.overlay === overlay ? "" : overlay

            // Triggering the action has replaced the binding
            checked = Qt.binding(() => root.hc.overlay === overlay)
        }
    }

    OverlayAction {

        id: infoAction
        overlay: "info"
        text: "Info"
        shortcut: "Ctrl+1"
        enabled: root.hc.selected !== ""
    }

    OverlayAction {

        id: loggerAction
        overlay: "logger"
        text: "Logger"
        shortcut: "Ctrl+2"
    }

    OverlayAction {

        id: dashboardAction
        overlay: "dashboard"
        text: "Dashboard"
        shortcut: "Ctrl+3"
        enabled: root.hc.selected !== ""
    }

    // Select the previous or the next item (machines or snapshots)
    Action {

        id: previousAction

        function target() {
            return root.hc.sSelected ? root.sc.prevSnap(root.hc.selected) : root.sc.prevVM(root.hc.selected)
        }

        text: root.hc.sSelected ? "Previous Snapshot" : "Previous Machine"
        icon.name: "chevron_left"
        shortcut: "Ctrl+Up"
        enabled: root.hc.vCount >= 0 && target() !== ""
        onTriggered: {

            // Look it up again. The list may have changed.
            const uuid = target()
            if (uuid !== "") root.hc.selected = uuid
        }
    }

    Action {

        id: nextAction

        function target() {
            return root.hc.sSelected ? root.sc.nextSnap(root.hc.selected) : root.sc.nextVM(root.hc.selected)
        }

        text: root.hc.sSelected ? "Next Snapshot" : "Next Machine"
        icon.name: "chevron_right"
        shortcut: "Ctrl+Down"
        enabled: root.hc.vCount >= 0 && target() !== ""
        onTriggered: {

            // Look it up again. The list may have changed.
            const uuid = target()
            if (uuid !== "") root.hc.selected = uuid
        }
    }

    Action {

        id: fullScreenAction
        text: "Full Screen"
        shortcut: Qt.platform.os === "osx" ? "Ctrl+Meta+F" : "F11"
        checkable: true
        checked: root.window.visibility === Window.FullScreen
        onTriggered: {

            root.window.visibility === Window.FullScreen ? root.window.showNormal() : root.window.showFullScreen()

            // Triggering the action has replaced the binding
            checked = Qt.binding(() => root.window.visibility === Window.FullScreen)
        }
    }

    //
    // Actions for the selected machine or snapshot
    //

    // Sent if the user wants to edit the name of an item in the sidebar
    signal editName(string uuid)

    HubItemActions {

        id: machineActions
        actions: root
        isVM: root.hc.vSelected
        uuid: isVM ? root.hc.vInfo.uuid : ""
        name: root.hc.vInfo.name ?? ""
        readOnly: root.hc.vInfo.readonly ?? true
        onEditName: root.editName(uuid)
    }

    HubItemActions {

        id: snapshotActions
        actions: root
        isSnapshot: root.hc.sSelected
        uuid: isSnapshot ? root.hc.sInfo.uuid : ""
        name: root.hc.sInfo.name ?? ""
        onEditName: root.editName(uuid)
    }

    Action {

        // Shows the window of the machine if it is already running
        id: startAction
        text: "Start"
        icon.name: "power_settings_circle"
        shortcut: "Ctrl+R"
        enabled: root.hc.vSelected
        onTriggered: root.hc.open()
    }

    Action {

        id: restoreAction
        text: "Restore"
        icon.name: root.hc.numOpen >= 0 && root.hc.isOpen ? "refresh" : "play_circle"
        enabled: root.hc.sSelected
        onTriggered: root.hc.open()
    }

    //
    // Actions with a dialog
    //

    Action {

        id: cloneAction
        text: "Clone Virtual Machine"

        property string uuid: ""

        onTriggered: {
            console.log("HubWindow: cloneAction")
            cloneDialog.uuid = uuid
            cloneDialog.open()
        }
    }

    Action {

        id: moveAction
        text: "Move Virtual Machine"

        property string uuid: ""
        property string name: ""
        property url folder

        onTriggered: {
            moveDialog.uuid = uuid
            moveDialog.currentFolder = folder
            moveDialog.selectedFile = folder + "/" + name + ".rvm"
            moveDialog.open()
        }
    }

    // Empties a section of the sidebar. Asks first if there is something to remove.
    Action {

        id: resetAction
        text: "Reset Library"

        property string uuid: ""

        onTriggered: {
            const count = hc.numRemovedByReset(uuid)
            if (count === 0) {
                hc.resetLibrary(uuid)
                return
            }
            resetDialog.uuid = uuid
            resetDialog.count = count
            resetDialog.trashed = hc.numTrashedByReset(uuid)
            resetDialog.open()
        }
    }

    Action {

        id: renameAction
        text: "Rename Virtual Machine"

        property string uuid: ""
        property string newName: ""

        onTriggered: {
            console.log("HubWindow: renameAction")
            hc.renameVM(uuid, newName)

            // Update the information about the selected item
            if (hc.selected === uuid) hc.select(uuid)
        }
    }
}