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
    required property var openRVMDialog
    required property var cloneDialog
    required property var moveDialog
    required property var resetDialog

    property alias showAbout: showAboutAction
    property alias preferences: preferencesAction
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

        id: preferencesAction
        text: "Open Preferences"
        shortcut: StandardKey.Preferences
        onTriggered: {

            preferencesWindow.show()
            preferencesWindow.raise()
            preferencesWindow.requestActivate()
        }
    }

    Action {

        id: openAction
        text: "Open Virtual Machine"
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
        text: "New Virtual Machine"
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
        text: checked ? "Hide Toolbar" : "Show Toolbar"
    }

    Action {

        // Checked if the sidebar is visible
        id: sidebarAction
        checkable: true
        checked: true
        text: checked ? "Hide Sidebar" : "Show Sidebar"
    }

    Action {

        id: infoAction
        text: "Inspect Virtual Machine"
        onTriggered: {
            hc.overlay = hc.overlay === "info" ? "" : "info"
        }
    }

    Action {

        id: dashboardAction
        text: "Show Dashboard"
        onTriggered: {
            hc.overlay = hc.overlay === "dashboard" ? "" : "dashboard"
        }
    }

    Action {

        id: loggerAction
        text: "Show Application Log"
        onTriggered: {
            hc.overlay = hc.overlay === "logger" ? "" : "logger"
        }
    }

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

    // Empties a section of the sidebar. Asks first if files are affected.
    Action {

        id: resetAction
        text: "Reset Library"

        property string uuid: ""

        onTriggered: {
            const count = hc.numTrashedByReset(uuid)
            if (count === 0) {
                hc.resetLibrary(uuid)
                return
            }
            resetDialog.uuid = uuid
            resetDialog.count = count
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
        }
    }
}