import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// Read-only text display -- the text counterpart to SuNumberView. Shows
// 'text' in the same boxed, control-styled look used for numeric readouts.
Item {

    id: control

    property string text: ""

    property alias font: textElement.font
    property alias horizontalAlignment: textElement.horizontalAlignment
    property alias elide: textElement.elide

    // Control-size level (see Size)
    property int size: Size.regular

    implicitWidth: 48
    implicitHeight: Size.controlHeight(size)
    Layout.preferredWidth: implicitWidth
    Layout.preferredHeight: implicitHeight
    Layout.fillWidth: true
    Layout.fillHeight: false

    SuInset { anchors.fill: parent }

    SuText {

        id: textElement
        anchors.fill: parent
        leftPadding: Size.hPadding(control.size)
        rightPadding: Size.hPadding(control.size)
        text: control.text
        font.pixelSize: Size.fontSize(control.size)
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        color: control.enabled ? Palette.primary : Palette.tertiary
    }
}
