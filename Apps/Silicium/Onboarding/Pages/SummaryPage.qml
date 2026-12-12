import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Silicium.Controllers
import Silicium.Preferences
import Sulfur

Item {

    id: root
    required property OnboardingController controller

    Component.onCompleted: {

        Palette.appearance = Palette.Appearance.Dark
    }

    // Creates the machine, adds it to the library and starts it
    function create() {

        const url = controller.create()
        if (url.toString() === "") return

        const uuid = HubController.addVM(url)
        if (uuid === "") return

        HubController.select(uuid)
        HubController.open()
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
            title: "Almost Done!"
            description: "Name your virtual machine and click Create."
        }

        VSpacer {}

        ColumnLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: parent.width * 0.8
            Layout.fillWidth: false
            spacing: 10

            SuText {
                text: "Machine Name"
                color: "#bbffffff"
                font.pixelSize: Style.regular
                Layout.alignment: Qt.AlignLeft
            }

            // New RowLayout to put the field and button side-by-side
            RowLayout {
                Layout.fillWidth: true
                spacing: 15

                TextField {
                    id: nameField
                    // 1. Text field takes up all remaining horizontal space
                    Layout.fillWidth: true

                    placeholderText: controller.suggestedName()
                    font.pixelSize: Style.large

                    // 2. Setting the text color
                    color: Palette.primary
                    placeholderTextColor: Palette.secondary

                    verticalAlignment: TextInput.AlignVCenter

                    background: Rectangle {
                        implicitHeight: 38
                        color: nameField.activeFocus ? "#44ffffff" : "#22ffffff"
                        radius: Style.borderRadius
                        border.color: nameField.activeFocus ? "white" : "#66ffffff"
                        border.width: nameField.activeFocus ? 2 : 1
                    }

                    // No binding: it would refill the field while the user clears it
                    Component.onCompleted: text = controller.name
                    onTextEdited: controller.name = text
                }

                OnboardingButton {

                    implicitWidth: 96
                    implicitHeight: nameField.implicitHeight

                    text: "Create"
                    font.pixelSize: Style.large
                    onClicked: root.create()
                }
            }
        }

        VSpacer {}
    }
}