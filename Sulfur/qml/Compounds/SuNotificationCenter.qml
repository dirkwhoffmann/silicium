import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sulfur

Rectangle {

    id: root

    property int maxHeight: 800
    property int maxWidth: 400
    property int watchdog: 0

    anchors.right: parent.right
    anchors.bottom: parent.bottom
    anchors.margins: Style.largeSpacing
    implicitHeight: closing ? 0 : Math.min(maxHeight, layout.implicitHeight + Style.largeSpacing)
    implicitWidth: Math.min(400, maxWidth)

    ListModel {
        id: notificationsModel
    }

    visible: notificationsModel.count > 0
    radius: Style.radius
    border.color: Palette.surfaceBorder
    color: Palette.background
    clip: true

    readonly property int info: 0
    readonly property int warning: 1

    // Set while the box is shrinking. The messages are removed at the end.
    property bool closing: false

    onImplicitHeightChanged: if (closing && implicitHeight === 0) finishClosing()

    function show(title, message, severity) {

        // Drop the old messages if the box is about to disappear
        if (closing) finishClosing()

        notificationsModel.append({
            "title": title,
            "message": message,
            "severity": severity ?? 0
        })

        // Gives the new message the full time
        if (watchdogTimer.running) watchdogTimer.restart()
    }

    function close() {

        closing = true
    }

    function finishClosing() {

        notificationsModel.clear()
        closing = false
    }

    Timer {

        id: watchdogTimer
        interval: root.watchdog
        running: interval > 0 && notificationsModel.count > 0 && !hoverHandler.hovered
        repeat: false
        onTriggered: root.close()
    }

    ScrollView {

        id: scrollView
        anchors.fill: parent

        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        ScrollBar.vertical.policy: ScrollBar.AsNeeded

        ColumnLayout {

            id: layout
            width: scrollView.availableWidth
            spacing: 0

            Repeater {

                model: notificationsModel

                delegate: ItemDelegate {

                    id: delegate
                    required property string title
                    required property string message
                    required property int severity
                    required property int index

                    Layout.fillWidth: true
                    Layout.preferredHeight: notification.implicitHeight
                    Layout.leftMargin: Style.largeSpacing
                    Layout.rightMargin: Style.largeSpacing
                    Layout.topMargin: Style.largeSpacing

                    background: Rectangle {

                        anchors.fill: parent
                        color: "transparent"
                    }

                    SuNotification {

                        id: notification
                        implicitWidth: parent.width
                        title: delegate.title
                        message: delegate.message
                        severity: delegate.severity
                    }
                }
            }
        }
    }

    //
    // Animation
    //

    Behavior on implicitHeight {

        NumberAnimation {

            duration: 800
            easing.type: Easing.InOutQuad
        }
    }

    HoverHandler {

        id: hoverHandler
    }

    SuSymbolButton {

        visible: hoverHandler.hovered
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: Style.mediumSpacing
        anchors.rightMargin: Style.mediumSpacing
        symbol: "close"
        onClicked: root.close()
    }
}
