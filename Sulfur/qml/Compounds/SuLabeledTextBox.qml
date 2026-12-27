import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

SuLabeled {

    id: root
    // property int controlWidth: 0

    property alias text: control.text
    property alias placeholderText: control.placeholderText

    signal accepted()
    signal editingFinished()

    // Let the combo box stretch by default
    // controlWidth: -1

    control: [

        SuTextField {

            id: control
            size: root.size
            Layout.fillWidth: true
            Layout.preferredHeight: Size.controlHeight(root.size)

            onAccepted: root.accepted()
            onEditingFinished: root.editingFinished()
        }
    ]
}
