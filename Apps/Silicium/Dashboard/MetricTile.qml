// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import QtGraphs
import Sulfur

/* Displays the recent history of a MetricSeries as an area graph. The basic idea
 * is taken from Area2DGraph.qml in the Aerospace Hub example of Qt Graphs
 * (Copyright (C) 2026 The Qt Company Ltd., BSD-3-Clause).
 */
Rectangle {

    id: root

    // The displayed MetricSeries
    property QtObject series

    // Display style. A click on the tile switches between the graph and the gauge.
    readonly property bool gauge: series?.gauge ?? false

    readonly property string valueText: !series || series.empty ? "" : series.latest.toFixed(series.decimals)

    // The point in time shown at the right border (see MetricsHistory::viewTime)
    property real now: 0

    // Colors of the first and the second value
    property color color1: Palette.accent
    property color color2: Qt.hsva((color1.hsvHue + 0.42) % 1.0, color1.hsvSaturation * 0.8, 0.9, 1.0)

    // Color of the line on top
    property color lineColor: Palette.primary

    readonly property int numValues: series ? series.numValues : 0

    color: Palette.surface
    border.color: Palette.surfaceBorder
    radius: Style.radius

    onNowChanged: refresh()
    onSeriesChanged: refresh()
    onGaugeChanged: refresh()

    TapHandler {
        onTapped: if (root.series) root.series.gauge = !root.series.gauge
    }

    function refresh() {

        // The graph is hidden
        if (gauge) return

        const first = numValues > 0 ? series.curve(0, now) : []
        const second = numValues > 1 ? series.curve(1, now) : []

        upper1.replace(first)
        lower2.replace(second.length ? first : [])
        upper2.replace(second)
        line.replace(second.length ? second : first)
    }

    ColumnLayout {

        anchors.fill: parent
        anchors.margins: Style.mediumSpacing
        spacing: Style.smallSpacing

        RowLayout {

            Layout.fillWidth: true
            spacing: Style.smallSpacing

            SuLabel {

                text: root.series?.title ?? ""
                font.bold: true
                elide: Text.ElideRight
                Layout.fillWidth: true
            }

            SuLabel {

                text: root.valueText === "" ? "" : (root.valueText + " " + root.series.unit).trim()
                visible: !root.gauge
                size: Size.small
            }
        }

        SuLabel {

            text: root.series?.subtitle ?? ""
            size: Size.small
            color: Palette.secondary
            elide: Text.ElideRight
            Layout.fillWidth: true
        }

        MetricGauge {

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: root.gauge
            position: root.series?.position ?? 0
            centered: root.series?.centered ?? false
            text: root.valueText
            unit: root.series?.unit ?? ""
        }

        Item {

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !root.gauge

            // The axes of Qt Graphs don't support a logarithmic grid
            Repeater {

                model: root.series?.gridLines ?? []

                Rectangle {

                    required property double modelData

                    y: Math.round((parent.height - height) * (1 - modelData))
                    width: parent.width
                    height: 1
                    color: Palette.tertiary
                    opacity: 0.4
                }
            }

            GraphsView {

                id: graph

                anchors.fill: parent
                marginTop: 0
                marginBottom: 0
                marginLeft: 0
                marginRight: 0
                clipPlotArea: true

                theme: GraphsTheme {

                    backgroundVisible: false
                    plotAreaBackgroundVisible: false
                    gridVisible: false
                    labelsVisible: false
                }

                axisX: ValueAxis {

                    min: -5
                    max: 0
                    visible: false
                    lineVisible: false
                }

                axisY: ValueAxis {

                    min: 0
                    max: 1
                    visible: false
                    lineVisible: false
                }

                AreaSeries {

                    borderWidth: 0
                    borderColor: "transparent"
                    gradient: LinearGradient {

                        x1: 0; y1: 0
                        x2: 0; y2: graph.plotArea.height
                        GradientStop { position: 0.0; color: root.color1 }
                        GradientStop { position: 1.0; color: Qt.alpha(root.color1, 0.3) }
                    }
                    upperSeries: LineSeries { id: upper1 }
                }

                AreaSeries {

                    borderWidth: 0
                    borderColor: "transparent"
                    gradient: LinearGradient {

                        x1: 0; y1: 0
                        x2: 0; y2: graph.plotArea.height
                        GradientStop { position: 0.0; color: root.color2 }
                        GradientStop { position: 1.0; color: Qt.alpha(root.color2, 0.3) }
                    }
                    upperSeries: LineSeries { id: upper2 }
                    lowerSeries: LineSeries { id: lower2 }
                }

                LineSeries {

                    id: line
                    color: root.lineColor
                    width: 1.5
                }
            }
        }
    }
}
