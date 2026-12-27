import QtQuick
import Sulfur

/* An icon from one of our icon fonts. For an icon that can be clicked, use
 * SuSymbolButton.
 */
Item {

    id: root

    // Name of the icon in one of the three fonts (first non-empty wins)
    property string symbol
    property string phosphor
    property string awesome

    // Control-size level (see Size)
    property int size: Size.regular

    property color color: Palette.primary
    property bool bold: false

    // Size of the icon in relation to the size of this element
    property real iconScale: 0.8

    implicitWidth: Size.iconSize(size)
    implicitHeight: Size.iconSize(size)

    SuText {

        anchors.fill: parent
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: Fonts.iconText(root.symbol, root.phosphor, root.awesome)
        font.family: Fonts.iconFamily(root.symbol, root.phosphor, root.awesome)
        font.bold: root.bold
        font.pixelSize: Math.round(Math.min(width, height) * root.iconScale)
        color: root.color
    }
}
