import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// A zero-padded 24-bit value, e.g., a DMA pointer (see SuLabeledByteView)
SuLabeledNumberView {

    size: Size.small
    font.weight: 500
    controlWidth: 68
    bits: 24
    base: 16
    padded: true
}
