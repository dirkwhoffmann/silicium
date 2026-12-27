import QtQuick
import QtQuick.Effects
import Sulfur

/* A dark translucent box with a shadow, which floats above other content.
 */
Rectangle {

    id: root

    // Set by the user of the box
    property bool hovered: false
    property bool down: false

    radius: Style.radius
    color: root.hovered ? "#E0000000" : "#C0000000"
    border.color: root.down ? "#90ffffff" : "#50ffffff"

    layer.enabled: true
    layer.effect: MultiEffect {

        shadowEnabled: true
        shadowColor: "#80000000"
        shadowBlur: 0.8
        shadowVerticalOffset: 4
    }
}
