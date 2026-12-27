import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

SuLabeled {

    id: root

    property alias text: control.text
    property int value: 0
    property alias placeholderText: control.placeholderText
    property int minValue: 0
    property int maxValue: 999999

    onValueChanged: root.sync()

    // Makes the field show 'value'
    function sync() { control.text = root.value.toString() }

    // Does the same after the caller had the chance to change 'value'
    function scheduleSync() { Qt.callLater(root.sync) }

    /* Emitted once the user has finished editing the field. Write the value
     * back to whatever 'value' is bound to from here.
     *
     * Do not assign 'value' itself: callers bind it to a config option or a
     * preference, and a QML assignment would destroy that binding. The field
     * would then stop following its source -- which is what used to break
     * "Restore factory defaults" for every text-input option. Writing to the
     * source instead lets the value travel back through the existing binding,
     * so a clamped or rejected value also shows up correctly: once editing
     * has finished, the field always returns to 'value'.
     */
    signal valueEdited(int value)

    signal editingFinished()

    control: [

        SuNumberInput {

            id: control
            size: root.size
            minValue: root.minValue
            maxValue: root.maxValue
            onValueEdited: (value) => { root.valueEdited(value); root.scheduleSync() }
            onEditingFinished: root.editingFinished()

            // If the text is not a valid number (e.g., because it is empty),
            // the field loses the focus without reporting an edit
            onActiveFocusChanged: if (!activeFocus) root.scheduleSync()

            // Shows the initial value
            Component.onCompleted: root.sync()

            Layout.fillWidth: true
            Layout.preferredHeight: Size.controlHeight(root.size)
        }
    ]
}