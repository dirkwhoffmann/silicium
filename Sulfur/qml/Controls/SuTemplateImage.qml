import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import Sulfur

Item {
    id: root

    property url source
    property color color: Palette.primary
    property alias fillMode: image.fillMode

    implicitWidth: image.implicitWidth
    implicitHeight: image.implicitHeight

    Image {

        id: image
        source: root.source
        anchors.fill: parent
        visible: false

        fillMode: Image.PreserveAspectFit
    }

    MultiEffect {

        anchors.fill: parent

        visible: root.source
        source: image
        colorization: 1.0
        brightness: 1.0
        colorizationColor: root.color
    }
}
