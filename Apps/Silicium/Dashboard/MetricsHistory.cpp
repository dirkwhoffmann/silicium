// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "MetricsHistory.h"
#include <algorithm>
#include <cmath>

//
// MetricSource
//

bool
MetricSource::matches(const Metric &metric) const
{
    if (metric.name != name) return false;

    for (auto it = labels.begin(); it != labels.end(); it++) {
        if (metric.labels.value(it.key()) != it.value()) return false;
    }
    return true;
}

//
// MetricSeries
//

double
MetricSeries::latest() const
{
    double result = 0.0;
    if (!m_samples.isEmpty()) for (auto value : m_samples.last().values) result += value;
    return result;
}

double
MetricSeries::position() const
{
    double result = 0.0;
    if (!m_samples.isEmpty()) for (auto value : m_samples.last().values) result += scaled(value);
    return std::min(result, 1.0);
}

void
MetricSeries::setGauge(bool value)
{
    if (m_gauge == value) return;

    m_gauge = value;
    emit gaugeChanged();
}

void
MetricSeries::add(const Metrics &metrics, qint64 now)
{
    Sample sample { .time = now };

    for (const auto &source : m_info.sources) {

        const auto it = std::find_if(metrics.begin(), metrics.end(),
                                     [&](const Metric &metric) { return source.matches(metric); });
        if (it == metrics.end()) return;

        sample.values << std::max(it->value * source.scale + source.offset, 0.0);
    }

    // Delete outdated samples, but keep one beyond the left border
    const auto border = now - timeSpan - viewDelay;
    while (m_samples.size() >= 2 && m_samples[1].time <= border) m_samples.removeFirst();

    m_samples << sample;
    emit changed();
}

void
MetricSeries::clear()
{
    if (m_samples.isEmpty()) return;

    m_samples.clear();
    emit changed();
}

QList<QPointF>
MetricSeries::points(int index, qint64 now) const
{
    QList<QPointF> result;
    if (index < 0 || index >= numValues()) return result;

    result.reserve(m_samples.size());
    for (const auto &sample : m_samples) {
        result << QPointF(double(sample.time - now) / 1000.0, sample.values[index]);
    }
    return result;
}

double
MetricSeries::scaled(double value) const
{
    const double result = std::min(value / m_info.maximum, 1.0);
    return m_info.logScale ? std::log(1.0 + 19.0 * result) / std::log(20.0) : result;
}

QList<QPointF>
MetricSeries::curve(int index, qint64 now) const
{
    QList<QPointF> result;
    if (index < 0 || index >= numValues()) return result;

    result.reserve(m_samples.size());
    for (const auto &sample : m_samples) {

        double y = 0.0;
        for (int i = 0; i <= index; i++) y += scaled(sample.values[i]);
        result << QPointF(double(sample.time - now) / 1000.0, std::min(y, 1.0));
    }
    return result;
}

QList<double>
MetricSeries::gridLines() const
{
    if (!m_info.logScale) return { 0.0, 0.25, 0.5, 0.75, 1.0 };

    QList<double> result;
    for (int i = 0; i <= 6; i++) result << scaled(m_info.maximum * i / 6.0);
    return result;
}

//
// MetricsHistory
//

MetricsHistory::MetricsHistory(QObject *parent) : QObject(parent)
{
    m_clock.start();
}

void
MetricsHistory::start(Platform platform)
{
    // The old series may still be in use by the view
    for (auto *series : m_series) series->deleteLater();
    m_series.clear();

    for (const auto &info : describe(platform)) {

        auto *series = new MetricSeries(info, this);
        const auto key = info.title + "/" + info.subtitle;

        series->setGauge(m_styles.value(key, info.gauge));
        connect(series, &MetricSeries::gaugeChanged, this, [this, series, key] {
            m_styles[key] = series->gauge();
        });
        m_series << series;
    }
    emit seriesChanged();
}

void
MetricsHistory::stop()
{
    if (m_series.isEmpty()) return;

    for (auto *series : m_series) series->deleteLater();
    m_series.clear();
    emit seriesChanged();
}

void
MetricsHistory::add(const Metrics &metrics)
{
    // All series share the same time stamp
    const auto time = now();
    for (auto *series : m_series) series->add(metrics, time);
}

QList<MetricSeriesInfo>
MetricsHistory::describe(Platform platform)
{
    QList<MetricSeriesInfo> result;

    const QString prefix =
        platform == Platform::AMIGA ? "vamiga_" :
        platform == Platform::C64   ? "vc64_"   : "tiara_";

    const QString machine =
        platform == Platform::AMIGA ? "Amiga" :
        platform == Platform::C64   ? "C64"   : "Atari";

    // Adds a share between 0 and 1 as a percentage
    auto addShare = [&](const QString &title, const QString &subtitle, const QString &metric, bool centered = false) {
        result << MetricSeriesInfo { title, subtitle, "%", 100, false, { { prefix + metric, {}, 100 } }, 0, centered };
    };

    // Adds the activity of a CIA (the server provides the idle time)
    auto addCIA = [&](const QString &title, const QString &component) {
        result << MetricSeriesInfo {
            title, "Activity", "%", 100, false,
            { { prefix + "cia_idle_percentage", { { "component", component } }, -100, 100 } } };
    };

    // Adds the read and write accesses to a memory area
    auto addMemory = [&](const QString &title, const QString &location) {

        // The number of accesses in a PAL frame
        constexpr int maximum = 227 * 313 / 2;
        const auto metric = prefix + "mem_accesses";

        result << MetricSeriesInfo {
            title, "Memory Accesses", "", maximum, false,
            { { metric, { { "location", location }, { "type", "read"  } } },
              { metric, { { "location", location }, { "type", "write" } } } }, 0, false, false };
    };

    // Adds a DMA channel
    auto addDMA = [&](const QString &title, const QString &channel, double maximum, bool logScale = false) {
        result << MetricSeriesInfo {
            title + " DMA", "Memory Accesses", "", maximum, logScale, { { prefix + "activity_" + channel } }, 0, false, false };
    };

    addShare("Host", "CPU Load", "cpu_load");
    result << MetricSeriesInfo {
        machine, "CPU Frequency", "MHz", platform == Platform::AMIGA ? 14.0 : 2.0, false, { { prefix + "cpu_mhz" } }, 2, true };
    result << MetricSeriesInfo { machine, "Refresh Rate", "Fps", 120, false, { { prefix + "fps" } }, 0, true };
    addShare("Audio Buffer", "Fill Level", "audio_fill_level", true);

    switch (platform) {

        case Platform::AMIGA:

            addCIA("CIA A", "ciaa");
            addCIA("CIA B", "ciab");

            addMemory("Chip Ram", "chip_ram");
            addMemory("Slow Ram", "slow_ram");
            addMemory("Fast Ram", "fast_ram");
            addMemory("Kickstart Rom", "rom");

            addDMA("Copper", "copper", 313 * 120, true);
            addDMA("Blitter", "blitter", 313 * 120, true);
            addDMA("Disk", "disk", 313 * 3);
            addDMA("Audio", "audio", 313 * 4);
            addDMA("Sprite", "sprite", 313 * 16);
            addDMA("Bitplane", "bitplane", 39330);
            break;

        case Platform::C64:

            addCIA("CIA 1", "cia1");
            addCIA("CIA 2", "cia2");
            break;

        case Platform::ATARI2600:

            addShare("WSYNC", "CPU Halts", "wsync_halt");
            break;
    }
    return result;
}
