import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects // For MultiEffect
import Sulfur

RoundButton {
    id: root

    implicitWidth: 136
    implicitHeight: 136
    radius: 8 // Style.radius
    checkable: true

    // The size of the label
    property real labelSize: Style.large

    // If set, a monitor with the logo of this platform is shown in place of the icon
    property string platform: ""

    // Grayed out if the option is unavailable
    opacity: enabled ? 1.0 : 0.3

    // Smooth transition between checked/unchecked states
    Behavior on opacity { NumberAnimation { duration: 200 } }

    contentItem: ColumnLayout {
        spacing: 8
        anchors.margins: 12

        SiMonitor {
            visible: root.platform !== ""
            Layout.fillWidth: true
            Layout.fillHeight: true
            platform: root.platform
            opacity: root.checked ? 1.0 : 0.6
        }

        Image {
            id: iconImage
            visible: root.platform === ""
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.fillHeight: true
            source: icon.source
            fillMode: Image.PreserveAspectFit
            // Desaturate slightly if not checked to focus on the active one
            opacity: root.checked ? 1.0 : 0.6
        }

        SuText {
            Layout.alignment: Qt.AlignHCenter
            text: root.text
            font.pixelSize: root.labelSize
            font.bold: root.checked
            // Use a distinct color for the active state
            color: root.checked ? Palette.primary : Palette.secondary
            horizontalAlignment: Text.AlignHCenter
        }
    }

    background: Item {

        Rectangle {
            id: rect
            anchors.fill: parent
            color:root.checked ? "#44ffffff" : "#11ffffff"
            radius: root.radius
            border.color: root.checked ? "white" : "#44ffffff"
            border.width: root.checked ? 3 : 1
        }
    }
}
