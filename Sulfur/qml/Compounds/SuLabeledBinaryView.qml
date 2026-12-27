import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// An 8-bit value shown as a bit pattern with all 8 digits. For a single bit,
// use SuLabeledBitView.
SuLabeledNumberView {

    size: Size.small
    font.weight: 500
    controlWidth: 66
    bits: 8
    base: 2
    padded: true
}
