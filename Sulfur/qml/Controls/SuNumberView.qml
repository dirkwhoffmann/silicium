import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// Read-only numeric display -- the view counterpart to SuNumberInput. Shows
// 'value' formatted in 'base' (2 = binary, 10 = decimal, 16 = hex), zero
// padded to the natural width of a 'bits'-wide value when 'padded' is set.
SuTextView {

    id: control

    property int value: 0

    // Display format
    property int base: 16
    property bool padded: false

    // Width (in bits) of the displayed value -- used to derive the zero-pad
    // width for the current base (e.g. an 8-bit value is 2 hex digits, 8
    // binary digits or 3 decimal digits).
    property int bits: 8

    readonly property int padWidth: base === 16 ? Math.ceil(bits / 4)
                                  : base === 2  ? bits
                                  : Math.floor(bits * Math.log10(2)) + 1

    readonly property string display: {
        var s = (value >>> 0).toString(base)
        if (base === 16) s = s.toUpperCase()
        if (padded) while (s.length < padWidth) s = "0" + s
        return s
    }

    text: control.display
    font.family: Fonts.data
    horizontalAlignment: Text.AlignRight
    elide: Text.ElideNone
}
