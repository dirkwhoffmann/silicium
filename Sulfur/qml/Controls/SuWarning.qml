import QtQuick
import QtQuick.Controls
import Sulfur

/* A warning symbol that explains the problem in a tooltip.
 *
 * It is meant to be placed to the right of a control, like a help button. It
 * keeps its place while it is hidden, so the control doesn't change its size
 * when a warning shows up.
 */
SuSymbol {

    id: root

    // The explanation
    property string text: ""

    // Set to true to show the warning
    property bool active: false

    opacity: active ? 1 : 0
    symbol: "warning"
    color: Palette.statusWarning

    SuToolTip {

        text: root.text
        timeout: -1
        visible: hover.hovered && root.active
    }

    HoverHandler {
        id: hover
    }
}
