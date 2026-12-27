import QtQuick
import QtQuick.Controls
import Sulfur

TextField {

    id: control

    property int size: Size.regular

    font.family: Fonts.main
    font.pixelSize: Size.fontSize(size)
    color: control.enabled ? Palette.primary : Palette.tertiary

    background: SuInset { focused: control.activeFocus }
}
