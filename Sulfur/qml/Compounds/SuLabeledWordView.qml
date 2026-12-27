import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// A zero-padded 16-bit value (see SuLabeledByteView)
SuLabeledNumberView {

    size: Size.small
    font.weight: 500
    controlWidth: 48
    bits: 16
    base: 16
    padded: true
}
