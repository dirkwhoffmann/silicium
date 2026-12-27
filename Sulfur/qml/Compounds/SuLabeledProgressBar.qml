import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

SuLabeled {

    id: root

    property alias value: control.value
    property alias from: control.from
    property alias to: control.to
    property alias indeterminate: control.indeterminate

    control: [

        SuProgressBar {

            id: control
            size: root.size
            Layout.fillWidth: true
            Layout.preferredHeight: control.implicitHeight
        }
    ]
}
