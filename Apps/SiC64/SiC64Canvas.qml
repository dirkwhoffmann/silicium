import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Silicium.Assets
import Silicium.Components
import Silicium.Controllers
import Silicium.Preferences

Rectangle {

    id: canvas

    property SiC64Controller controller: SiC64Controller

    anchors.fill: parent
    color: "black"

    SiC64Renderer {

        id: texture
        controller: canvas.controller
        anchors.fill: parent

        Component.onCompleted: {
            controller.renderer = texture
        }
    }
}