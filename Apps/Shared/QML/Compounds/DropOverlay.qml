import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Silicium.Controllers
import Sulfur

Item {

    id: root

    // The drop targets shown in the sliding panel, left to right. Was
    // action1..action5 (a fixed five zones) until the Amiga port needed a
    // variable count -- four zones, whose four Actions themselves change
    // (df0..df3 vs. hd0..hd3) depending on what's being dragged -- see
    // SiAmDropOverlay.qml. A plain list covers both: SiC64DropOverlay binds
    // five Actions once, SiAmDropOverlay rebinds four whenever the dragged
    // file's extension changes.
    property list<Action> actions

    property string path: ""

    // The lowercase suffix of the dragged file. An archive or a folder provides
    // the suffixes of the files inside.
    property var extensions: []

    // Tells why the dragged archive or folder can't be used. Shown instead of the zones.
    property string error: ""

    // Checks if the dragged file, or a file inside the archive, has one of the suffixes
    function accepts(suffixes) { return extensions.some((ext) => suffixes.includes(ext)) }

    property bool initialized: false

    readonly property int zoneCount: Math.max(1, actions.length)
    readonly property int zoneWidth: Math.min((width - (zoneCount + 1) * Style.mediumSpacing) / zoneCount, 128)

    // property bool active: false
    property bool mouseInRect: false

    // Number of zones currently under a drag, tallied by each DropZone
    // delegate below (see zoneRepeater) since a dynamic Repeater has no
    // fixed zone1..zoneN ids to list here individually.
    property int zoneDragCount: 0

    readonly property bool active:
        windowDropArea.containsDrag ||
        overlayDragArea.containsDrag ||
        zoneDragCount > 0

    Component.onCompleted: {
        initialized = true;
    }

    //
    // Outer drop area (covers the entire window)
    //

    DropArea {

        id: windowDropArea
        anchors.fill: parent

        onEntered: function(drag) {

            if (drag.urls.length !== 0) {

                path = drag.urls[0].toString()
                extensions = AppController.mediaSuffixes(path)
                error = extensions.length > 0 ? "" : AppController.mediaError(path)
            }
        }

        // onExited: extensions = []
    }

    //
    // Overlay
    //

    Rectangle {

        id: slidingPanel
        height: zoneRow.implicitHeight
        width:  parent.width
        color: "transparent"
        layer.enabled: true

        // Default to the hidden position and visibility
        y: -height
        visible: false

        states: [

            State {
                name: "visibleState"
                when: active
                PropertyChanges { target: slidingPanel; y: Style.largeSpacing; opacity: 1.0; visible: true }
            },
            State {
                name: "hiddenState"
                when: !active
                PropertyChanges { target: slidingPanel; y: -height; opacity: 0.0; visible: false }
            }
        ]

        transitions: [

            Transition {
                from: "hiddenState"
                to: "visibleState"
                SequentialAnimation {
                    NumberAnimation { properties: "y,opacity"; duration: 350; easing.type: Easing.OutCubic }
                }
            },
            Transition {
                from: "visibleState"
                to: "hiddenState"
                SequentialAnimation {
                    NumberAnimation { properties: "y,opacity"; duration: 350; easing.type: Easing.InCubic }
                    PropertyAction { property: "visible" }
                }
            }
        ]

        //
        // Mid drop area (covers the overlay rect)
        //

        DropArea {

            DebugRect {}

            id: overlayDragArea
            anchors.fill: parent

            onEntered: {
                console.log("Rect entered")
                mouseInRect = true
            }
            onExited: {
                console.log("Rect exited")
                mouseInRect = false
            }
        }

        //
        // Drop zones
        //

        RowLayout {

            id: zoneRow

            width: parent.width
            spacing: Style.mediumSpacing
            visible: root.error === ""

            HSpacer {}

            Repeater {

                id: zoneRepeater
                model: root.actions

                delegate: DropZone {

                    id: zoneDelegate

                    required property Action modelData

                    action: modelData
                    enabled: modelData.enabled
                    zoneWidth: root.zoneWidth

                    onContainsDragChanged: root.zoneDragCount += containsDrag ? 1 : -1

                    // A reassigned actions list (SiAmDropOverlay swaps all
                    // four when the dragged file's extension changes)
                    // destroys and recreates every delegate -- if one was
                    // mid-drag when that happened, its contribution to
                    // zoneDragCount would otherwise never get subtracted
                    // back out.
                    Component.onDestruction: if (containsDrag) root.zoneDragCount -= 1
                }
            }

            HSpacer {}
        }

        Rectangle {

            anchors.centerIn: parent
            width: Math.min(parent.width - 2 * Style.largeSpacing, errorText.implicitWidth + 2 * Style.largeSpacing)
            height: errorText.height + 2 * Style.largeSpacing
            visible: root.error !== ""
            radius: Style.radius
            color: "#cc000000"

            SuText {

                id: errorText
                anchors.centerIn: parent
                width: parent.width - 2 * Style.largeSpacing
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: root.error
                color: "white"
            }
        }
    }
}
