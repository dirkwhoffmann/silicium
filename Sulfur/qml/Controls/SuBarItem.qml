import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

/* The base of the items in a bar (toolbar, ...). Defines the common style:
 * a small flat icon that turns into a rounded accent-colored button on hover
 * and press, or a large button that looks like SuButton (Style.largeToolbar).
 * Large items in a SuBarGroup share the frame of the group.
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

    // The group the item belongs to and its position in there
    readonly property Item group: control.parent?.barGroup ?? null
    readonly property int groupIndex: group ? group.items.indexOf(control) : -1

    Layout.preferredWidth: 32
    Layout.preferredHeight: large ? Size.controlHeight(Size.regular) : Style.barItemHeight
    Layout.fillHeight: !large

    padding: 0

    contentItem: SuSymbol {

        symbol: control.symbol
        awesome: control.awesome
        phosphor: control.phosphor
        iconScale: control.large ? 0.8 : 0.7
        opacity: control.large ? 1.0 : 0.8

        color: !control.enabled ? Palette.disabled
            : control.large ? (control.accented ? Palette.accentText : Palette.primary)
                : control.active ? Palette.accentText
                    : control.color
    }

    background: Loader {

        sourceComponent: !control.large ? smallBackground : control.group ? groupBackground : largeBackground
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

    Component {

        id: groupBackground

        SuSegment {

            selected: control.accented
            down: control.down
            showPressed: true
            first: control.groupIndex === 0
            last: control.groupIndex === control.group.items.length - 1
            nextSelected: control.group.items[control.groupIndex + 1]?.accented ?? false
        }
    }
}
