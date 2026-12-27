import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

SuLabeled {

    id: root

    // 'value' is the gated model input (see SuSlider.boundValue): it drives the
    // slider except while the user is dragging. User-driven changes are
    // reported via moved(value) -- use that for write-back so a rounded value
    // can't snap the handle back under the user.
    property alias value: control.boundValue
    property alias from: control.from
    property alias to: control.to
    property alias stepSize: control.stepSize
    property alias snapMode: control.snapMode
    property alias unicolor: control.unicolor

    signal moved(real value)

    control: [

        SuSlider {

            id: control
            enabled: root.enabled

            Layout.fillWidth: true
            Layout.preferredHeight: Size.controlHeight(root.size)

            from: 0
            to: 100
            stepSize: 1

            onMoved: root.moved(control.value)
        }
    ]
}