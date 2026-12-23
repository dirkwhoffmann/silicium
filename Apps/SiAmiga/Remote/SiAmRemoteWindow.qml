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
import Silicium.Controllers
import Sulfur

/* The remote control of the CDTV. The window floats above the machine's window
 * and never takes the keyboard focus, so the user can continue to type.
 */
SiWindow {

    id: root

    readonly property SiAmController controller: SiAmController
    readonly property var remote: controller.remoteController
    readonly property bool isCDTV: controller.configController.isCDTV

    readonly property int nativeWidth: panel.implicitWidth + 2 * Style.largeSpacing
    readonly property int nativeHeight: panel.implicitHeight + 2 * Style.largeSpacing + titleBarInset

    titleText: qsTr("Remote Control")
    flags: Qt.Tool | Qt.WindowDoesNotAcceptFocus | Qt.ExpandedClientAreaHint | Qt.NoTitleBarBackgroundHint
    visible: false
    width: nativeWidth
    height: nativeHeight
    minimumWidth: nativeWidth
    maximumWidth: nativeWidth
    minimumHeight: nativeHeight
    maximumHeight: nativeHeight

    // Don't leave a button pressed
    onVisibleChanged: if (!visible) remote.releaseNow()

    // The other models have no remote control
    onIsCDTVChanged: if (!isCDTV) close()

    // A button. The number tells what it does (see SiAmRemoteController).
    component Button: KeyCap {

        id: button

        property int number
        property string tooltip

        Layout.preferredWidth: 60
        Layout.preferredHeight: 32

        onPressedKey: root.remote.press(number)
        onReleasedKey: root.remote.release()

        HoverHandler { id: hover }

        SuToolTip {
            text: button.tooltip
            visible: hover.hovered && text !== ""
        }
    }

    ColumnLayout {

        id: panel

        anchors.centerIn: parent
        spacing: Style.largeSpacing

        SuSegmentedControl {

            Layout.alignment: Qt.AlignHCenter
            segmentWidth: 98
            model: [qsTr("Joystick"), qsTr("Mouse")]
            currentIndex: root.remote.mouseMode ? 1 : 0
            onActivated: (index) => root.remote.mouseMode = index === 1
        }

        // Direction pad
        GridLayout {

            columns: 3
            columnSpacing: Style.mediumSpacing
            rowSpacing: Style.mediumSpacing

            Button { Layout.row: 0; Layout.column: 1; number: SiAmRemoteController.Up; phosphor: "caret-up" }
            Button { Layout.row: 1; Layout.column: 0; number: SiAmRemoteController.Left; phosphor: "caret-left" }
            Button { Layout.row: 1; Layout.column: 2; number: SiAmRemoteController.Right; phosphor: "caret-right" }
            Button { Layout.row: 2; Layout.column: 0; number: SiAmRemoteController.A; label: "A" }
            Button { Layout.row: 2; Layout.column: 1; number: SiAmRemoteController.Down; phosphor: "caret-down" }
            Button { Layout.row: 2; Layout.column: 2; number: SiAmRemoteController.B; label: "B" }
        }

        // Digits
        GridLayout {

            columns: 3
            columnSpacing: Style.mediumSpacing
            rowSpacing: Style.mediumSpacing

            Button { number: 0x01; label: "1" }
            Button { number: 0x02; label: "2" }
            Button { number: 0x03; label: "3" }
            Button { number: 0x04; label: "4" }
            Button { number: 0x05; label: "5" }
            Button { number: 0x06; label: "6" }
            Button { number: 0x07; label: "7" }
            Button { number: 0x08; label: "8" }
            Button { number: 0x09; label: "9" }
            Button { number: 0x45; label: "Esc" }
            Button { number: 0x0A; label: "0" }
            Button { number: 0x44; label: "Enter" }
        }

        // Media keys
        GridLayout {

            columns: 3
            columnSpacing: Style.mediumSpacing
            rowSpacing: Style.mediumSpacing

            Button { number: 0x74; phosphor: "skip-back"; tooltip: qsTr("Previous Track") }
            Button { number: 0x73; phosphor: "play-pause"; tooltip: qsTr("Play/Pause") }
            Button { number: 0x75; phosphor: "skip-forward"; tooltip: qsTr("Next Track") }
            Button { number: 0x76; phosphor: "rewind"; tooltip: qsTr("Rewind") }
            Button { number: 0x72; phosphor: "stop"; tooltip: qsTr("Stop") }
            Button { number: 0x77; phosphor: "fast-forward"; tooltip: qsTr("Fast Forward") }
        }
    }
}
