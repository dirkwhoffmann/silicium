import QtQuick
import QtQuick.Controls
import Sulfur

ToolTip {

    id: root

    delay: 500
    timeout: 3000
    visible: parent.hovered && root.text !== ""
    topPadding: Style.mediumSpacing
    bottomPadding: Style.mediumSpacing
    leftPadding: Style.mediumSpacing
    rightPadding: Style.mediumSpacing

    // Longer texts are wrapped
    property real maxWidth: 400

    implicitWidth: Math.min(label.implicitWidth + leftPadding + rightPadding, maxWidth)

    property color primaryColor: Palette.primary
    property color backgroundColor: Palette.background
    property color backgroundBorderColor: Palette.backgroundBorder

    contentItem: SuText {

        id: label
        text: root.text
        wrapMode: Text.Wrap
        font.pixelSize: Style.small
        color: root.primaryColor
    }

    background: Rectangle {

        color: root.backgroundColor
        border.color: root.backgroundBorderColor
        radius: Style.radius
    }
}