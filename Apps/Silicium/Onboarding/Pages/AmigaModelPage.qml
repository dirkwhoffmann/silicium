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
            description: "Please select the Amiga model you want to emulate."
        }

        VSpacer {}

        // The model presets vAmiga offers in its settings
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
                    { model: "a500",  text: "Amiga 500"  },
                    { model: "a1000", text: "Amiga 1000" },
                    { model: "a2000", text: "Amiga 2000" },
                    { model: "a500+", text: "Amiga 500+" },
                    { model: "a600",  text: "Amiga 600"  },
                    { model: "a1200", text: "Amiga 1200" },
                    { model: "a3000", text: "Amiga 3000" },
                    { model: "a4000", text: "Amiga 4000" }
                ]

                delegate: OnboardingOption {

                    required property var modelData

                    Layout.preferredWidth: grid.tileSize
                    Layout.preferredHeight: grid.tileSize
                    icon.source: Assets.iconUrl(Assets.AmigaMonitor)
                    text: modelData.text
                    checked: controller.modelAmiga == modelData.model
                    onClicked: controller.modelAmiga = modelData.model
                }
            }
        }

        VSpacer {}
    }
}