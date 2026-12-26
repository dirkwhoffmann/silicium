import QtQuick
import QtQuick.Layouts
import Sulfur

Rectangle {

    id: divider

    implicitWidth: Style.largeToolbar ? Style.toolbarSpacing : 1
    Layout.fillHeight: true
    Layout.topMargin: 5
    Layout.bottomMargin: 5
    color: "transparent" // Palette.tertiary // toolbarBorder
}