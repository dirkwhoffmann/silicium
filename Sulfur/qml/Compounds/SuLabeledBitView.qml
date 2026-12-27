import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

// A single read-only status or flag bit, shown as 0 or 1. For all bits of a
// byte, use SuLabeledBinaryView.
SuLabeledCheckBox {

    size: Size.small
    bitStyle: true
    readOnly: true
}
