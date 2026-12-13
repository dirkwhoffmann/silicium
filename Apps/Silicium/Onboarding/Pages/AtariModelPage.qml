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
            title: "TV Standard"
            description: "The consoles sold in different regions produce different colors and frame rates. Automatic picks the one the game was made for."
        }

        VSpacer {}

        GridLayout {

            id: grid

            // Tiles shrink if the page is too narrow for four of them
            readonly property real tileSize: Math.min(136, (root.width - 40 - 3 * columnSpacing) / 4)

            Layout.alignment: Qt.AlignHCenter
            columns: 4
            columnSpacing: 20
            rowSpacing: 20

            Repeater {

                model: [
                    { model: "auto",  text: "Automatic" },
                    { model: "ntsc",  text: "NTSC" },
                    { model: "pal",   text: "PAL" },
                    { model: "secam", text: "SECAM" }
                ]

                delegate: OnboardingOption {

                    required property var modelData

                    Layout.preferredWidth: grid.tileSize
                    Layout.preferredHeight: grid.tileSize
                    icon.source: Assets.iconUrl(Assets.AtariMonitor)
                    text: modelData.text
                    checked: controller.modelAtari == modelData.model
                    onClicked: controller.modelAtari = modelData.model
                }
            }
        }

        VSpacer {}
    }
}