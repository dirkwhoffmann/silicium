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

        RowLayout {

            Layout.alignment: Qt.AlignHCenter
            spacing: 20

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.AtariMonitor)
                text: "Automatic"
                checked: controller.modelAtari == "auto"
                onClicked: controller.modelAtari = "auto"
            }

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.AtariMonitor)
                text: "NTSC"
                checked: controller.modelAtari == "ntsc"
                onClicked: controller.modelAtari = "ntsc"
            }

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.AtariMonitor)
                text: "PAL"
                checked: controller.modelAtari == "pal"
                onClicked: controller.modelAtari = "pal"
            }

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.AtariMonitor)
                text: "SECAM"
                checked: controller.modelAtari == "secam"
                onClicked: controller.modelAtari = "secam"
            }
        }

        VSpacer {}
    }
}