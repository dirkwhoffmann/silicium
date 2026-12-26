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
import QtQuick.Effects
import Silicium.Assets
import Silicium.Controllers
import Sulfur

Pane {

    id: root

    required property HubSidebarController sidebarController
    required property HubActions actions
    readonly property var vInfo: HubController.vInfo
    readonly property var sInfo: HubController.sInfo

    // Selection state
    readonly property bool vSelected: HubController.vSelected
    readonly property bool sSelected: HubController.sSelected
    readonly property bool selected: HubController.selected

    // Virtual machine properties
    readonly property string vUUID: vInfo.uuid ?? ""
    readonly property string vName: vInfo.name ?? ""
    readonly property string vAuthor: vInfo.author ?? ""
    readonly property string vDescription: vInfo.description ?? ""
    readonly property string vEngine: vInfo.engine ?? ""
    readonly property string vPlatform: vInfo.platform ?? ""
    readonly property string vScreenshot: vInfo.screenshotUrl ?? ""
    readonly property string vCreated: vInfo.created ?? ""
    readonly property bool vReadOnly: vInfo.readonly ?? true

    // Snapshot properties
    readonly property string sUUID: sInfo.uuid ?? ""
    readonly property string sName: sInfo.name ?? ""
    readonly property string sScreenshot: sInfo.screenshotUrl ?? ""
    readonly property string sCreated:sInfo.created ?? ""

    padding: 0

    background: Rectangle {
        color: "transparent"
    }

    opacity: vUUID ? 1 : 0
    visible: opacity > 0

    //
    // Background (screenshot)
    //

    HubPreviewImage {

        id: bgImage
        anchors.fill: parent
        visible: (vSelected && vScreenshot) || sSelected
        source: vSelected ? vScreenshot : sScreenshot
        title: vName
        author: vAuthor
        description: vDescription
    }

    //
    // Foreground overlay
    //

    ColumnLayout {

        anchors.fill: parent

        VSpacer {
        }

        //
        // Engine info
        //

        Image {

            visible: vSelected && vScreenshot === ""
            source: vEngine
            Layout.preferredWidth: 0.65 * parent.width
            Layout.alignment: Qt.AlignHCenter
            fillMode: Image.PreserveAspectFit

            NumberAnimation on opacity {

                id: engineFadeIn
                duration: 800
                easing.type: Easing.OutCubic
                from: 0
                to: 1
            }

            Connections {

                target: HubController

                function onSelectionChanged() {
                    engineFadeIn.restart()
                }
            }
        }

        VSpacer {
        }

        //
        // Info overlay
        //

        HubPreviewInfo {

            id: infoPanel
            sidebarController: root.sidebarController
            width: parent.width * 0.85
            height: 80
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: Style.largeSpacing
            leftAction: vSelected ? root.actions.start : root.actions.restore
            rightAction: null
            prevAction: root.actions.previous
            nextAction: root.actions.next
            title: (vSelected ? vInfo.name : sSelected ? sInfo.name : "") ?? ""
            created: (vSelected ? vInfo.created : sSelected ? sInfo.created : "") ?? ""
            modified: (vSelected ? vInfo.modified : sSelected ? sInfo.modified : "") ?? ""
        }
    }
}
