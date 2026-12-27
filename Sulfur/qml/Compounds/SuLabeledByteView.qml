import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// A zero-padded 8-bit value. It is shown in hex by default. A panel whose
// fields follow the user's hex/decimal toggle binds 'base' and 'padded'. See
// SuLabeledWordView, SuLabeledWord24View and SuLabeledWord32View for wider
// values, and SuLabeledBinaryView for bit patterns.
SuLabeledNumberView {

    size: Size.small
    font.weight: 500
    controlWidth: 32
    bits: 8
    base: 16
    padded: true
}
