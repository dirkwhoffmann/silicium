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
        controller.scanRoms()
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
            title: "ROMs"
            description: "For legal reasons, VirtualC64 does not include original Commodore ROMs. Choose to start with the M.E.G.A. Open ROMs, and add your own ROMs later in Settings. Once Basic, Kernal, Character and VC1541 ROM have been added, the original ROMs can be chosen here, too."
        }

        VSpacer {}

        RowLayout {

            Layout.alignment: Qt.AlignHCenter
            spacing: 20

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.RomMega)
                text: "OpenROMs"
                checked: controller.romC64 == "mega"
                onClicked: controller.romC64 = "mega"
            }

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.RomCommodore)
                text: "Original ROMs"
                enabled: controller.hasNativeRomsC64
                checked: controller.romC64 == "native"
                onClicked: controller.romC64 = "native"
            }
        }

        VSpacer {}
    }
}