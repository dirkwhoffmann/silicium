import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Silicium.Assets
import Silicium.Components
import Silicium.Controllers
import Silicium.Preferences

Rectangle {

    id: canvas

    property Si2600Controller controller: Si2600Controller

    anchors.fill: parent
    color: "black"

    Si2600Renderer {

        id: texture
        controller: canvas.controller
        anchors.fill: parent

        Component.onCompleted: {
            controller.renderer = texture
        }
    }
}