import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

SuLabeled {

    id: root

    property alias value: control.value
    property alias base: control.base
    property alias padded: control.padded
    property alias bits: control.bits
    property alias font: control.font

    control: [

        SuNumberView {

            id: control
            size: root.size
            Layout.fillWidth: true
            Layout.preferredHeight: control.implicitHeight
        }
    ]
}
