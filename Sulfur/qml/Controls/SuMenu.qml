import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

Menu {

    id: root

    topPadding: Style.mediumSpacing
    bottomPadding: Style.mediumSpacing
    leftPadding: Style.mediumSpacing
    rightPadding: Style.mediumSpacing

    delegate: SuMenuItem {
    }

    // True if at least one item in this menu currently shows a checkmark.
    // Consulted by SuMenuItem to decide whether the checkmark gutter should
    // be reserved for every row (so labels line up) or dropped entirely
    // (so a menu with no checkable items isn't needlessly indented).
    readonly property bool hasCheckmark: {

        for (let i = 0; i < count; i++) {

            const item = itemAt(i)
            if (item && item.checkable && item.checked) return true
        }
        return false
    }

    /* Inserts an item into a menu that already exists (e.g., one created by an
     * Instantiator). Native macOS menus show such an item without its text until
     * one of its properties changes (seen with Qt 6.12).
     */
    function insertDynamicItem(index, item) {

        insertItem(index, item)

        // Don't use 'enabled' here. It reads false while the menu is disabled.
        const checkable = item.checkable
        item.checkable = !checkable
        item.checkable = checkable
    }

    // Does the same for a submenu, which would show up without its title
    function insertDynamicMenu(index, menu) {

        insertMenu(index, menu)

        const title = menu.title
        menu.title = ""
        menu.title = title
    }

    readonly property real maxItemWidth: {

        let w = 0
        for (let i = 0; i < count; i++) {

            const item = itemAt(i)
            if (item) w = Math.max(w, item.implicitWidth)
        }
        return w
    }

    implicitWidth: Math.max(maxItemWidth + leftPadding + rightPadding, 160)

    background: Rectangle {

        color: Qt.alpha(Palette.background, 0.96)
        radius: Style.radius
        border.color: Palette.surfaceBorder
        border.width: 1
    }
}
