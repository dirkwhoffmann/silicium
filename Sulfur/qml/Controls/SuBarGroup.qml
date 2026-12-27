import QtQuick
import QtQuick.Layouts
import Sulfur

/* Combines items in a bar:
 *
 *     SuBarGroup {
 *
 *         SuBarButton { action: ...; symbol: "info" }
 *         SuBarButton { action: ...; phosphor: "clipboard" }
 *     }
 *
 * Large items share a single frame (as in SuSegmentedControl). Small items are
 * placed side by side.
 */
SuBezel {

    id: root

    default property alias buttons: row.data

    // The visible items from left to right
    readonly property var items: Array.from(row.children).filter(c => c instanceof SuBarItem && c.visible)

    readonly property bool large: Style.largeToolbar

    raised: large
    color: large ? Palette.widget : "transparent"
    borderColor: large ? Palette.widgetBorder : "transparent"

    implicitWidth: row.implicitWidth
    implicitHeight: row.implicitHeight
    Layout.fillHeight: !large

    RowLayout {

        id: row

        // Lets the items find their group (see SuBarItem)
        readonly property Item barGroup: root

        anchors.fill: parent
        spacing: 0
    }
}
