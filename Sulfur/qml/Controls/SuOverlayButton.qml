import QtQuick
import QtQuick.Controls
import QtQuick.Effects

ToolButton {

    id: control
    property string symbol
    property string awesome
    property string phosphor
    property real pixelSize: 48
    property real scaleFactor: 1.05
    property alias color: content.color

    implicitWidth: pixelSize
    implicitHeight: pixelSize

    contentItem: SuText {

        id: content
        text: symbol ? symbol : phosphor ? phosphor + Fonts.phosphorSuffix : awesome
        color: control.enabled ? "#fff" : "#ccc"
        font.family: symbol ? Fonts.symbols : phosphor ? Fonts.phosphor : Fonts.awesome
        font.pixelSize: 0.8 * control.pixelSize
        scale: control.enabled && hovered ? scaleFactor : 1.0
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        Behavior on scale {
            NumberAnimation {
                duration: 120
            }
        }
    }

    background: Rectangle {

        anchors.fill: parent
        visible: true
        anchors.topMargin: 0
        anchors.bottomMargin: 2
        anchors.leftMargin: 0
        anchors.rightMargin: 0
        radius: 5
        color: control.enabled && hovered ? "#E0000000" : "#C0000000"
        border.color: control.down ? "#90ffffff" :  "#50ffffff"

        layer.enabled: true
        layer.effect: MultiEffect {

            shadowEnabled: true
            shadowColor: "#80000000"
            shadowBlur: 0.8
            shadowVerticalOffset: 4
        }
    }
}
