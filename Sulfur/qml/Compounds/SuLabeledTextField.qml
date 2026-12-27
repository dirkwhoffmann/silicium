import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

SuLabeled {

    id: root

    property alias text: control.text
    property alias placeholderText: control.placeholderText

    signal accepted()
    signal editingFinished()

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
