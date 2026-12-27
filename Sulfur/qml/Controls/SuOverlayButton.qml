import QtQuick
import QtQuick.Controls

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
        text: Fonts.iconText(control.symbol, control.phosphor, control.awesome)
        color: control.enabled ? "#fff" : "#ccc"
        font.family: Fonts.iconFamily(control.symbol, control.phosphor, control.awesome)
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

    background: SuOverlay {

        anchors.fill: parent
        anchors.bottomMargin: 2
        radius: 5
        hovered: control.enabled && control.hovered
        down: control.down
    }
}
