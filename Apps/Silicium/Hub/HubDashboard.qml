// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls
import Silicium.Controllers
import Sulfur

// Displays live data of the selected machine
Item {

    id: root

    readonly property MetricsHistory history: HubController.metricsHistory

    // Without a running machine, there are no series
    readonly property bool running: history.series.length > 0
    readonly property bool hasData: running && !history.series[0].empty

    // The point in time shown at the right border of all graphs
    property real now: 0

    // Moves the graphs (new data arrives less frequently)
    Timer {

        interval: 33
        repeat: true
        running: HubController.liveData && root.running && root.visible
        onTriggered: root.now = root.history.viewTime()
    }

    SiOverlayRect {

        anchors.centerIn: parent
        width: hint.implicitWidth + 2 * Style.largeSpacing
        height: hint.implicitHeight + 2 * Style.largeSpacing
        visible: !root.hasData

        SuText {

            id: hint
            anchors.centerIn: parent
            font.pixelSize: Style.large
            font.bold: true
            color: "white"
            text: root.running ? qsTr("Waiting for data...") : qsTr("Start the machine to see live data")
        }
    }

    ScrollView {

        id: scrollView

        anchors.fill: parent
        anchors.margins: Style.largeSpacing
        contentWidth: availableWidth
        contentHeight: grid.height
        ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
        visible: root.hasData

        Grid {

            id: grid

            readonly property int count: root.history.series.length
            readonly property int rowCount: Math.ceil(count / columns)

            width: scrollView.availableWidth
            columns: Math.max(1, Math.min(6, count, Math.floor((width + spacing) / (180 + spacing))))
            spacing: Style.mediumSpacing

            // The tiles use the available space, but don't become too small or too large
            readonly property real tileWidth: (width - (columns - 1) * spacing) / columns
            readonly property real tileHeight: Math.max(140, Math.min(220,
                (scrollView.availableHeight - (rowCount - 1) * spacing) / Math.max(1, rowCount)))

            Repeater {

                model: root.history.series

                MetricTile {

                    required property MetricSeries modelData

                    width: grid.tileWidth
                    height: grid.tileHeight
                    series: modelData
                    now: root.now
                }
            }
        }
    }
}
