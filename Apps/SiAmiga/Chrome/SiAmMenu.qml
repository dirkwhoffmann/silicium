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
import Silicium.Preferences
import Sulfur

SuMenuBar {

    id: root

    readonly property SiAmController amiga: SiAmController
    required property SiAmWindow window
    readonly property SiAmConfigController config: amiga.configController

    //
    // Machine menu
    //

    SuMenu {

        title: qsTr("Machine")

        SuMenuItem {
            action: window.actions.showAbout
        }

        SuMenuSeparator {
        }

        SuMenuItem {
            action: window.actions.config
        }

        SuMenuItem {
            action: window.actions.saveWorkspace
            text: qsTr("Save")
        }

        SuMenuItem {
            action: window.actions.saveAs
        }

        SuMenu {
            title: qsTr("Inspector")

            SuMenuItem {
                action: window.actions.openCPUInspector
            }
            SuMenuItem {
                action: window.actions.openCIAInspector
            }
            SuMenuItem {
                action: window.actions.openMemoryInspector
            }
            SuMenuItem {
                action: window.actions.openAgnusInspector
            }
            SuMenuItem {
                action: window.actions.openCopperInspector
            }
            SuMenuItem {
                action: window.actions.openBlitterInspector
            }
            SuMenuItem {
                action: window.actions.openPaulaInspector
            }
            SuMenuItem {
                action: window.actions.openDeniseInspector
            }
            SuMenuItem {
                action: window.actions.openPortInspector
            }
            SuMenuItem {
                action: window.actions.openEventsInspector
            }

            SuMenuSeparator {
            }

            SuMenuItem {
                action: window.actions.openLogicAnalyzer
            }
            SuMenuItem {
                action: window.actions.openXRayScanner
            }
        }

        SuMenuSeparator { }

        SuMenuItem {
            action: window.actions.retroShell
        }
        SuMenuItem {
            action: window.actions.logger
        }

        SuMenuSeparator { }

        SuMenuItem {
            action: window.actions.quit
        }
    }

    //
    // Edit Menu (unchanged from SiC64Menu, wired via window.actions)
    //

    SuMenu {
        title: qsTr("&Edit")

        SuMenuItem {
            action: window.actions.captureOrReleaseMouse
        }

        SuMenuSeparator { }

        SuMenuItem {
            action: window.actions.pause
        }
        SuMenuItem {
            action: window.actions.hardReset
        }
        SuMenuItem {
            action: window.actions.softReset
        }
        SuMenuItem {
            action: window.actions.power
        }

        SuMenuSeparator { }

        SuMenuItem {
            action: window.actions.stepOver
        }
        SuMenuItem {
            action: window.actions.stepInto
        }
        SuMenuItem {
            action: window.actions.finishLine
        }
        SuMenuItem {
            action: window.actions.finishFrame
        }

        SuMenuSeparator { }

        SuMenuItem {
            action: window.actions.toggleWarp
        }

        SuMenuSeparator { }

        SuMenuItem {
            action: window.actions.saveSnapshot
        }
        SuMenuItem {
            action: window.actions.loadSnapshot
        }
        SuMenuItem {
            action: window.actions.browseSnapshots
        }
    }

    //
    // View Menu (unchanged from SiC64Menu)
    //

    SuMenu {
        title: qsTr("&View")

        SuMenuItem {
            action: window.actions.toggleCommandBar
            onTriggered: window.showToolbarHint()
        }
        SuMenuItem {
            action: window.actions.toggleStatusBar
        }
        SuMenuSeparator { }
        SuMenuItem {
            text: qsTr("Adjust window size")
            enabled: window.visibility === Window.Windowed
            onTriggered: window.adjustWindowSize()
        }
    }

    //
    // Floppy Drive Menu (reusable inline component, instantiated for df0..df3)
    //

    component DriveMenu: SuMenu {

        id: driveMenu

        required property int driveNr
        required property bool connected

        // Taken from the info controller, as its properties follow the state of the drive
        readonly property bool hasDisk: amiga.info["hasDisk" + driveNr]
        readonly property bool writeProtected: amiga.info["hasProtectedDisk" + driveNr]

        SuMenuItem {
            text: qsTr("New...")
            visible: connected
            onTriggered: window.actions.newDiskAction(driveNr)
        }
        SuMenuItem {
            text: qsTr("Insert...")
            visible: connected
            onTriggered: window.actions.insertDiskAction(driveNr)
        }
        SuMenu {

            id: insertRecentMenu
            title: qsTr("Insert Recent")

            // Grayed out while the list is empty
            enabled: amiga.media.recentDisks.length > 0

            // One item per recently inserted disk. All drives share the list.
            Instantiator {
                model: amiga.media.recentDisks
                delegate: SuMenuItem {
                    required property string modelData
                    required property int index

                    text: decodeURIComponent(modelData.substring(modelData.lastIndexOf("/") + 1))
                    onTriggered: window.actions.insertRecentDiskAction(driveNr, index)
                }
                onObjectAdded: (index, object) => insertRecentMenu.insertDynamicItem(index, object)
                onObjectRemoved: (index, object) => insertRecentMenu.removeItem(object)
            }

            SuMenuSeparator { }
            SuMenuItem {
                text: qsTr("Clear Menu")
                onTriggered: amiga.media.clearRecentlyInsertedDisks()
            }
        }
        SuMenu {

            id: includedDisksMenu
            title: qsTr("Included Disks")

            // Write-protected machines without disks have nothing to offer here
            enabled: !amiga.readOnly || amiga.media.includedDisks.length > 0

            // One item per disk that is kept in the virtual machine
            Instantiator {
                model: amiga.media.includedDisks
                delegate: SuMenuItem {
                    required property string modelData

                    text: decodeURIComponent(modelData.substring(modelData.lastIndexOf("/") + 1))
                    onTriggered: window.actions.insertIncludedDiskAction(driveNr, modelData)
                }
                onObjectAdded: (index, object) => includedDisksMenu.insertDynamicItem(index, object)
                onObjectRemoved: (index, object) => includedDisksMenu.removeItem(object)
            }

            SuMenuSeparator { }
            SuMenuItem {
                text: qsTr("Add...")
                enabled: !amiga.readOnly
                onTriggered: window.actions.addIncludedDisksAction()
            }
            SuMenuItem {
                text: Qt.platform.os === "osx" ? qsTr("Show in Finder")
                    : Qt.platform.os === "windows" ? qsTr("Show in Explorer") : qsTr("Show in File Manager")
                onTriggered: amiga.media.browseIncludedDisks()
            }
        }
        SuMenuSeparator { visible: connected }
        SuMenuItem {
            text: qsTr("Eject")
            visible: connected
            enabled: hasDisk
            onTriggered: window.actions.ejectDiskAction(driveNr)
        }
        SuMenuItem {
            text: qsTr("Export...")
            visible: connected
            enabled: hasDisk
            onTriggered: window.actions.exportDiskAction(driveNr)
        }
        SuMenuSeparator { visible: connected }
        SuMenuItem {
            text: qsTr("Write Protected")
            checkable: true
            visible: connected
            enabled: hasDisk
            checked: writeProtected
            onTriggered: amiga.media.toggleWriteProtection(driveNr)
        }
    }

    //
    // Hard Drive Menu (reusable inline component, instantiated for hd0..hd3)
    //

    component HardDriveMenu: SuMenu {

        id: hdMenu

        required property int driveNr
        required property bool connected
        readonly property bool hasDisk: amiga.info["hdHasDisk" + driveNr]

        // Refreshed whenever the menu opens (the core may reject a change)
        property bool snapshot: amiga.media.hdSnapshot(driveNr)
        property bool writeThrough: amiga.media.hdWriteThrough(driveNr)
        property bool writeProtected: amiga.media.hdWriteProtected(driveNr)
        onAboutToShow: {
            snapshot = amiga.media.hdSnapshot(driveNr)
            writeThrough = amiga.media.hdWriteThrough(driveNr)
            writeProtected = amiga.media.hdWriteProtected(driveNr)
        }

        SuMenuItem {
            text: connected ? qsTr("Detach") : qsTr("Connect")
            onTriggered: connected ? amiga.media.detachHd(driveNr) : config.setHdConnected(driveNr, true)
        }

        SuMenuSeparator { visible: connected }

        SuMenuItem {
            text: qsTr("New...")
            visible: connected
            onTriggered: window.actions.newHardDiskAction(driveNr)
        }
        SuMenuItem {
            text: qsTr("Attach...")
            visible: connected
            onTriggered: window.actions.attachHdAction(driveNr)
        }
        SuMenuSeparator { visible: connected }
        SuMenuItem {
            text: qsTr("Export...")
            visible: connected
            enabled: hasDisk
            onTriggered: window.actions.exportHdAction(driveNr)
        }
        SuMenuSeparator { visible: connected }
        SuMenuItem {
            text: qsTr("Include in snapshots")
            checkable: true
            visible: connected
            checked: snapshot
            onTriggered: {
                amiga.media.setHdSnapshot(driveNr, checked)
                hdMenu.snapshot = amiga.media.hdSnapshot(driveNr)
            }
        }
        SuMenuItem {
            text: qsTr("Write through")
            checkable: true
            visible: connected
            checked: writeThrough
            onTriggered: {
                amiga.media.setHdWriteThrough(driveNr, checked)
                hdMenu.writeThrough = amiga.media.hdWriteThrough(driveNr)
            }
        }
        SuMenuItem {
            text: qsTr("Write protect")
            checkable: true
            visible: connected
            enabled: hasDisk
            checked: writeProtected
            onTriggered: {
                amiga.media.setHdWriteProtected(driveNr, checked)
                hdMenu.writeProtected = amiga.media.hdWriteProtected(driveNr)
            }
        }
    }

    //
    // CD-ROM Drive Menu
    //

    component DiscMenu: SuMenu {

        SuMenuItem {
            text: qsTr("Insert...")
            onTriggered: window.actions.insertDiscAction()
        }
        SuMenuItem {
            text: qsTr("Eject")
            enabled: amiga.info.cdHasDisc
            onTriggered: amiga.media.ejectDisc()
        }

        // The CDTV has media keys and a remote control
        SuMenuSeparator {
            visible: config.isCDTV
        }
        SuMenuItem {
            action: window.actions.mediaPlay
            visible: config.isCDTV
        }
        SuMenuItem {
            action: window.actions.mediaStop
            visible: config.isCDTV
        }
        SuMenuItem {
            action: window.actions.mediaPrev
            visible: config.isCDTV
        }
        SuMenuItem {
            action: window.actions.mediaNext
            visible: config.isCDTV
        }
        SuMenuSeparator {
            visible: config.isCDTV
        }
        SuMenuItem {
            action: window.actions.remoteControl
            visible: config.isCDTV
        }
    }

    // The drive/hard-drive menus are added to / removed from the bar
    // explicitly via insertMenu()/removeMenu(): MenuBar doesn't react to a
    // child Menu's own `visible` property (see SiC64Menu.qml, which hit the
    // same thing). df0..df3 and hd0..hd3 come and go with their
    // DRIVE_CONNECT/HDC_CONNECT config state (df0 is built into all models
    // except the CD32 and the CDTV), cd0 with the selected model.

    Component { id: df0Component; DriveMenu { title: qsTr("Df&0"); driveNr: 0; connected: config.DF0_CONNECTED } }
    Component { id: df1Component; DriveMenu { title: qsTr("Df&1"); driveNr: 1; connected: config.DF1_CONNECTED } }
    Component { id: df2Component; DriveMenu { title: qsTr("Df&2"); driveNr: 2; connected: config.DF2_CONNECTED } }
    Component { id: df3Component; DriveMenu { title: qsTr("Df&3"); driveNr: 3; connected: config.DF3_CONNECTED } }
    Component { id: hd0Component; HardDriveMenu { title: qsTr("Hd&0"); driveNr: 0; connected: config.HD0_CONNECTED } }
    Component { id: hd1Component; HardDriveMenu { title: qsTr("Hd&1"); driveNr: 1; connected: config.HD1_CONNECTED } }
    Component { id: hd2Component; HardDriveMenu { title: qsTr("Hd&2"); driveNr: 2; connected: config.HD2_CONNECTED } }
    Component { id: hd3Component; HardDriveMenu { title: qsTr("Hd&3"); driveNr: 3; connected: config.HD3_CONNECTED } }
    Component { id: cd0Component; DiscMenu { title: qsTr("&Cd0") } }

    property Menu df0MenuItem: null
    property Menu df1MenuItem: null
    property Menu df2MenuItem: null
    property Menu df3MenuItem: null
    property Menu hd0MenuItem: null
    property Menu hd1MenuItem: null
    property Menu hd2MenuItem: null
    property Menu hd3MenuItem: null
    property Menu cd0MenuItem: null

    // Amiga, Edit and View always precede these menus, so the peripheral
    // menus occupy consecutive slots starting here in the order Df0..Df3,
    // Hd0..Hd3, Cd0. insertMenu() shifts whatever's at/after an index up by one,
    // so inserting a missing menu at the running index keeps them ordered
    // without manual reindexing.
    readonly property int peripheralMenuBaseIndex: 3

    function updatePeripheralMenus() {

        let index = peripheralMenuBaseIndex

        // Df0..Df3 -- shown while connected
        const dfComponents = [df0Component, df1Component, df2Component, df3Component]
        for (let d = 0; d <= 3; d++) {

            const show = config.driveConnected(d)
            const key = "df" + d + "MenuItem"

            if (show && !root[key]) {
                root[key] = dfComponents[d].createObject(root)
                root.insertMenu(index, root[key])
            } else if (!show && root[key]) {
                root.removeMenu(root[key]); root[key].destroy(); root[key] = null
            }
            if (root[key]) index++
        }

        // Hd0..Hd3 -- shown while connected
        const hdComponents = [hd0Component, hd1Component, hd2Component, hd3Component]
        for (let h = 0; h <= 3; h++) {

            const show = config.hdConnected(h)
            const key = "hd" + h + "MenuItem"

            if (show && !root[key]) {
                root[key] = hdComponents[h].createObject(root)
                root.insertMenu(index, root[key])
            } else if (!show && root[key]) {
                root.removeMenu(root[key]); root[key].destroy(); root[key] = null
            }
            if (root[key]) index++
        }

        // Cd0 -- shown if the model has a CD-ROM drive
        if (cdConnected && !cd0MenuItem) {
            cd0MenuItem = cd0Component.createObject(root)
            root.insertMenu(index, cd0MenuItem)
        } else if (!cdConnected && cd0MenuItem) {
            root.removeMenu(cd0MenuItem); cd0MenuItem.destroy(); cd0MenuItem = null
        }
    }

    // Follows the info controller, which lags behind the config signal below
    readonly property bool cdConnected: amiga.info.cdConnected
    onCdConnectedChanged: updatePeripheralMenus()

    Component.onCompleted: updatePeripheralMenus()

    Connections {
        target: config
        function onConfigChanged() { updatePeripheralMenus() }
    }

    //
    // Keyboard Menu
    //

    SuMenu {
        title: qsTr("&Keyboard")

        SuMenuItem {
            action: window.actions.keyboardWindowAction
            text: qsTr("Show...")
        }

        SuMenuSeparator { }

        Action {
            text: qsTr("Control Warp Mode with Caps Lock Key")
            checkable: true
            checked: Preferences.capsLockAction === 1
            onTriggered: Preferences.capsLockAction = checked ? 1 : 0
        }

        SuMenuSeparator { }

        Action {
            text: qsTr("Reset Keyboard Handler")
            onTriggered: amiga.resetKeyboardMatrix()
        }
    }
}
