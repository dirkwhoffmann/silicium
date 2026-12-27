import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

Item {

    id: root

    property alias title: title.text
    property alias message: message.text
    required property int severity

    Layout.fillWidth: true
    Layout.preferredHeight: implicitHeight
    implicitWidth: 300
    implicitHeight: delegateItem.implicitHeight

    DebugRect {}

    ColumnLayout {

        id: delegateItem

        anchors.fill: parent
        Layout.fillWidth: true

        //
        // First row
        //

        RowLayout {

            Layout.fillWidth: true
            spacing: Style.mediumSpacing

            SuSymbol {

                Layout.alignment: Qt.AlignVCenter
                awesome: root.severity === 0 ? "info-circle" : "circle-exclamation"
                bold: true
                color: root.severity === 0 ? Palette.accent : Palette.statusError;
            }

            SuText {

                id: title
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                font.bold: true
                font.pixelSize: Style.regular
                color: Palette.primary
            }
        }

        //
        // Second row
        //

        SuText {

            id: message
            Layout.fillWidth: true
            Layout.leftMargin: title.x
            wrapMode: Text.WordWrap
            font.pixelSize: Style.regular
            color: Palette.secondary
        }
    }
}