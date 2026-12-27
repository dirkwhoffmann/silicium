import QtQuick
import Sulfur

/* The recessed area of a field, which either takes input or shows a value (text
 * fields, number views, combo boxes, ...).
 */
Rectangle {

    id: root

    // Whether the field has the keyboard focus
    property bool focused: false

    // Flat fields have no inner shadow and don't change when they are disabled
    property bool flat: false

    radius: Style.radius
    color: !root.enabled && !root.flat ? Palette.disabled
        : root.focused ? Palette.insetFocused : Palette.inset

    border.color: root.focused ? Palette.insetBorderFocused : Palette.insetBorder
    border.width: 1

    // Inner shadow
    Rectangle {

        visible: !root.flat
        anchors.fill: parent
        anchors.margins: 1
        radius: root.radius
        color: "transparent"
        border.color: "#15000000"
    }
}
