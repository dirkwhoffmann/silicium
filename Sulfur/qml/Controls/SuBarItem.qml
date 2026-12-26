import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

/* The base of the items in a bar (toolbar, ...). Defines the common style:
 * a small flat icon that turns into a rounded accent-colored button on hover
 * and press, or a large button that looks like SuButton (Style.largeToolbar).
 */

AbstractButton {

    id: control

    property string symbol: ""
    property string awesome: ""
    property string phosphor: ""

    // Color of the icon while the item is neither disabled nor highlighted
    property color color: Palette.secondary

    // Draws the item highlighted, e.g., while a menu of the item is open
    property bool highlighted: false

    // Look of the item
    readonly property bool large: Style.largeToolbar
    readonly property bool accented: control.checked || control.highlighted

    // Flat items also react to the mouse
    readonly property bool active: control.checked || control.pressed || control.hovered || control.highlighted

    Layout.preferredWidth: 32
    Layout.preferredHeight: large ? Size.controlHeight(Size.regular) : Style.barItemHeight
    Layout.fillHeight: !large

    padding: 0

    contentItem: SuSymbol {

        symbol: control.symbol
        awesome: control.awesome
        phosphor: control.phosphor
        scale: control.large ? 0.8 : 0.7
        opacity: control.large ? 1.0 : 0.8

        color: !control.enabled ? Palette.disabled
            : control.large ? (control.accented ? Palette.accentText : Palette.primary)
                : control.active ? Palette.accentText
                    : control.color
    }

    background: Loader {

        sourceComponent: control.large ? largeBackground : smallBackground
    }

    Component {

        id: smallBackground

        Rectangle {

            radius: Style.radius
            color: control.enabled && control.active ? Palette.accent : "transparent"
        }
    }

    Component {

        id: largeBackground

        SuBezel {

            color: control.accented ? (control.down ? Palette.accentElevated : Palette.accent)
                : (control.down ? Palette.widgetElevated : Palette.widget)
            borderColor: control.accented ? (control.down ? Palette.accent : Palette.accentElevated)
                : Palette.widgetBorder
        }
    }
}
