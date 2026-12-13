import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Silicium.Controllers
import Sulfur

Item {

    id: root
    required property OnboardingController controller

    Component.onCompleted: {

        Palette.appearance = Palette.Appearance.Dark
    }

    ColumnLayout {

        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 20

        VSpacer {}

        OnboardingHeader {
            Layout.fillWidth: true
            image: controller.platformIcon
            title: "Model"
            description: "Please select the C64 model you want to emulate."
        }

        VSpacer {}

        GridLayout {

            id: grid

            // Tiles shrink if the page is too narrow for three of them
            readonly property real tileSize: Math.min(136, (root.width - 40 - 2 * columnSpacing) / 3)

            Layout.alignment: Qt.AlignHCenter
            columns: 3
            columnSpacing: 20
            rowSpacing: 20

            Repeater {

                model: [
                    { model: "early", text: "Early C64" },
                    { model: "c64",   text: "C64" },
                    { model: "c64ii", text: "C64 II" }
                ]

                delegate: OnboardingOption {

                    required property var modelData

                    Layout.preferredWidth: grid.tileSize
                    Layout.preferredHeight: grid.tileSize
                    icon.source: Assets.iconUrl(Assets.C64Monitor)
                    text: modelData.text
                    checked: controller.modelC64 == modelData.model
                    onClicked: controller.modelC64 = modelData.model
                }
            }
        }

        VSpacer {}
    }
}