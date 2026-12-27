import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// A zero-padded 32-bit value, e.g., a CPU register (see SuLabeledByteView)
SuLabeledNumberView {

    size: Size.small
    font.weight: 500
    controlWidth: 92
    bits: 32
    base: 16
    padded: true
}
