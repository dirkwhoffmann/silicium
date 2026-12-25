// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MetricsClient.h"
#include "Images/RVM/RVMTypes.h"
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QPointF>

using retro::vault::Platform;

// Tells where a value of a series comes from
struct MetricSource {

    // Name and labels of the metric. Additional labels are ignored.
    QString name;
    QMap<QString, QString> labels;

    // Applied to the received value
    double scale = 1.0;
    double offset = 0.0;

    bool matches(const Metric &metric) const;
};

// Describes a series
struct MetricSeriesInfo {

    QString title;
    QString subtitle;
    QString unit;

    // The largest value (the smallest one is always 0)
    double maximum = 1.0;

    // Recommends a logarithmic scale
    bool logScale = false;

    // One or two values (e.g., read and write accesses)
    QList<MetricSource> sources;

    // The number of decimal places to display
    int decimals = 0;

    // Indicates that medium values are best (affects the colors of the gauge)
    bool centered = false;

    // The initial display style (gauge or area graph)
    bool gauge = true;
};

/* The recent history of one or two related values
 *
 * Values are stored in the original scale. Function curve() clamps them to the
 * valid range and applies the logarithmic scale.
 */
class MetricSeries : public QObject {

    Q_OBJECT

    struct Sample {

        qint64 time;
        QList<double> values;
    };

    const MetricSeriesInfo m_info;
    QList<Sample> m_samples;

    // Display style (area graph or gauge)
    bool m_gauge = m_info.gauge;

  public:

    // The time span covered by the history, in milliseconds
    static constexpr qint64 timeSpan = 5000;

    /* The view lags behind by this time, in milliseconds. It is longer than the
     * interval between two samples, so that a curve always reaches the right
     * border while it is moving smoothly.
     */
    static constexpr qint64 viewDelay = 300;

    explicit MetricSeries(const MetricSeriesInfo &info, QObject *parent = nullptr) : QObject(parent), m_info(info) { }

    Q_PROPERTY(QString title READ title CONSTANT)
    Q_PROPERTY(QString subtitle READ subtitle CONSTANT)
    Q_PROPERTY(QString unit READ unit CONSTANT)
    Q_PROPERTY(double maximum READ maximum CONSTANT)
    Q_PROPERTY(bool logScale READ logScale CONSTANT)
    Q_PROPERTY(int numValues READ numValues CONSTANT)
    Q_PROPERTY(int decimals READ decimals CONSTANT)
    Q_PROPERTY(bool centered READ centered CONSTANT)

    // Display style (area graph or gauge)
    Q_PROPERTY(bool gauge READ gauge WRITE setGauge NOTIFY gaugeChanged)

    // The relative positions of the horizontal grid lines (0 = bottom, 1 = top)
    Q_PROPERTY(QList<double> gridLines READ gridLines CONSTANT)

    // The sum of the latest values
    Q_PROPERTY(double latest READ latest NOTIFY changed)

    // The relative position of this sum in the graph (0 = minimum, 1 = maximum)
    Q_PROPERTY(double position READ position NOTIFY changed)

    // Indicates that there is no data
    Q_PROPERTY(bool empty READ isEmpty NOTIFY changed)

    QString title() const { return m_info.title; }
    QString subtitle() const { return m_info.subtitle; }
    QString unit() const { return m_info.unit; }
    double maximum() const { return m_info.maximum; }
    bool logScale() const { return m_info.logScale; }
    int numValues() const { return int(m_info.sources.size()); }
    int decimals() const { return m_info.decimals; }
    bool centered() const { return m_info.centered; }
    bool gauge() const { return m_gauge; }
    void setGauge(bool value);
    QList<double> gridLines() const;
    double latest() const;
    double position() const;
    bool isEmpty() const { return m_samples.isEmpty(); }

    // Records the matching values. Does nothing if one of them is missing.
    void add(const Metrics &metrics, qint64 now);

    // Removes all samples
    void clear();

    /* Returns the history of a value. The x coordinate is the age in seconds
     * (0 = now, -5 = five seconds ago). The first point may be older than the
     * time span, so that a curve reaches the left border.
     */
    QList<QPointF> points(int index, qint64 now) const;

    /* Returns the upper border of a value in a stacked area graph. The x
     * coordinate is the same as above. The y coordinate ranges from 0 to 1 and
     * takes the logarithmic scale into account.
     */
    Q_INVOKABLE QList<QPointF> curve(int index, qint64 now) const;

  private:

    // Maps a value to its relative position in the graph
    double scaled(double value) const;

  signals:

    void changed();
    void gaugeChanged();
};

/* The recent history of all values shown for an emulator. The set of series
 * depends on the platform.
 */
class MetricsHistory : public QObject {

    Q_OBJECT

    QList<MetricSeries *> m_series;
    QElapsedTimer m_clock;

    // Remembers the display styles chosen by the user (true = gauge)
    QMap<QString, bool> m_styles;

  public:

    Q_PROPERTY(QList<MetricSeries *> series READ series NOTIFY seriesChanged)

    explicit MetricsHistory(QObject *parent = nullptr);

    const QList<MetricSeries *> &series() const { return m_series; }

    // Starts over with the series of the given platform
    void start(Platform platform);

    // Removes all series
    void stop();

    // Records all values
    void add(const Metrics &metrics);

    // The time base of all samples, in milliseconds
    qint64 now() const { return m_clock.elapsed(); }

    // The point in time shown at the right border of a graph
    Q_INVOKABLE qint64 viewTime() const { return now() - MetricSeries::viewDelay; }

    // Describes the series of a platform
    static QList<MetricSeriesInfo> describe(Platform platform);

  signals:

    void seriesChanged();
};
