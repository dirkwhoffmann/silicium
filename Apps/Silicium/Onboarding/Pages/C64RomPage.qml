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
            description: "For legal reasons, VirtualC64 does not include original Commodore ROMs. Once you have added the original Basic, Kernal, Character and VC1541 ROMs in Settings, they are used by default. Until then, start with the M.E.G.A. Open ROMs."
        }

        VSpacer {}

        RowLayout {

            Layout.alignment: Qt.AlignHCenter
            spacing: 20

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.RomCommodore)
                text: "Original ROMs"
                enabled: controller.hasNativeRomsC64
                checked: controller.romC64 == "native"
                onClicked: controller.romC64 = "native"
            }

            OnboardingOption {
                icon.source: Assets.iconUrl(Assets.RomMega)
                text: "OpenROMs"
                checked: controller.romC64 == "mega"
                onClicked: controller.romC64 = "mega"
            }
        }

        VSpacer {}
    }
}