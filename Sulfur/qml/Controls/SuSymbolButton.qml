import QtQuick
import QtQuick.Controls
import Sulfur

// An icon that can be clicked
AbstractButton {

    id: root

    // Name of the icon in one of the three fonts (first non-empty wins)
    property string symbol
    property string phosphor
    property string awesome

    // Control-size level (see Size)
    property int size: Size.regular

    property color color: Palette.primary
    property color checkedColor: Palette.accent

    // Size of the icon in relation to the size of the button
    property real iconScale: 0.8

    implicitWidth: Size.iconSize(size)
    implicitHeight: Size.iconSize(size)

    contentItem: SuSymbol {

        symbol: root.symbol
        phosphor: root.phosphor
        awesome: root.awesome
        bold: root.font.bold
        iconScale: root.iconScale
        color: !root.enabled ? Palette.disabled : root.checked ? root.checkedColor : root.color
    }
}
