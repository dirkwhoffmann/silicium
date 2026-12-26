import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Silicium.Controllers
import Sulfur

Item {

    id: root

    required property HubController hc
    required property Window window

    // property alias error: errorDialog
    property alias openRVM: openRVMDialog
    property alias clone: cloneDialog
    property alias move: moveDialog
    property alias close: closeDialog
    property alias reset: resetDialog

    SuUserDialog {

        id: alert
        parent: window.contentItem
        sound: true
    }

    FileDialog {

        id: openRVMDialog
        title: "Select a Virtual Machine"

        nameFilters: ["Virtual Machines (*.rvm)"]

        onAccepted: {
            try {
                hc.addVM(selectedFile)
            } catch (e) {
                hc.showError(e.message)
            }
        }
    }

    FileDialog {

        id: cloneDialog

        property string uuid: ""

        title: "Save As"
        fileMode: FileDialog.SaveFile

        nameFilters: ["Virtual Machines (*.rvm)"]
        defaultSuffix: "rvm"

        function openWithUUID(uuid) {

            cloneDialog.uuid = uuid
            cloneDialog.open()
        }

        onAccepted: {
            console.log("User selected file: " + selectedFile, " UUID: ", uuid)
            hc.cloneVM(uuid, selectedFile)
        }
    }

    FileDialog {

        id: moveDialog

        property string uuid: ""

        title: "Move To"
        fileMode: FileDialog.SaveFile

        nameFilters: ["Virtual Machines (*.rvm)"]
        defaultSuffix: "rvm"

        onAccepted: hc.moveVM(uuid, selectedFile)
    }

    SuUserDialog {

        id: closeDialog
        parent: window.contentItem
        readonly property string machines: hc.numOpen == 1 ? "machine" : "machines"
        titleText: "Quit"
        badgeSource: Assets.iconUrl(Assets.Help)
        bodyText: "You have " + hc.numOpen + " active virtual " + machines + " running. Do you really want to quit?"
        buttons: Dialog.Cancel | Dialog.Ok
        okLabel: "Quit"

        onAccepted: {
            window.closeApproved = true
            window.close()
        }
    }

    SuUserDialog {

        id: resetDialog

        property string uuid: ""
        // The number of machines to remove and how many of them go to the trash
        property int count: 0
        property int trashed: 0

        function machines(n) { return n === 1 ? "One virtual machine" : n + " virtual machines" }

        parent: window.contentItem
        titleText: "Reset Library"
        badgeSource: Assets.iconUrl(Assets.Help)
        bodyText: machines(count) + " will be removed from the library."
            + (trashed === 0 ? " The files stay on disk."
               : trashed === count ? " The files will be moved to the Trash, including all snapshots and disks stored inside."
               : " " + machines(trashed) + " will also be moved to the Trash, including all snapshots and disks stored inside."
                 + " The files of all others stay on disk.")
        buttons: Dialog.Cancel | Dialog.Ok
        okLabel: trashed > 0 ? "Move to Trash" : "Remove"

        onAccepted: hc.resetLibrary(uuid)
    }

    Connections {

        target: hc

        function onShowError(title, text) {

            console.log("onShowError: " + title + ", " + text)

            alert.titleText = title
            alert.bodyText = text
            alert.buttons = Dialog.Ok
            alert.acceptedCallback = function () {
                console.log("Error acknowledged")
            }
            alert.open()
        }

        /*
        function onShowNotification(message) {

            const component = Qt.createComponent("components/Toast.qml");
            if (component.status === Component.Ready) {
                // Create the toast as a child of the root window
                component.createObject(root, {"text": message});
            }
        }

         */
    }
}