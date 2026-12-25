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

void
MetricSeries::add(const Metrics &metrics, qint64 now)
{
    Sample sample { .time = now };

    for (const auto &source : m_info.sources) {

        const auto it = std::find_if(metrics.begin(), metrics.end(),
                                     [&](const Metric &metric) { return source.matches(metric); });
        if (it == metrics.end()) return;

        sample.values << std::clamp(it->value * source.scale + source.offset, 0.0, m_info.maximum);
    }

    // Delete outdated samples, but keep one beyond the left border
    while (m_samples.size() >= 2 && m_samples[1].time <= now - timeSpan) m_samples.removeFirst();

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

    for (const auto &info : describe(platform)) m_series << new MetricSeries(info, this);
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
    auto addShare = [&](const QString &title, const QString &subtitle, const QString &metric) {
        result << MetricSeriesInfo { title, subtitle, "%", 100, false, { { prefix + metric, {}, 100 } } };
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
              { metric, { { "location", location }, { "type", "write" } } } } };
    };

    // Adds a DMA channel
    auto addDMA = [&](const QString &title, const QString &channel, double maximum, bool logScale = false) {
        result << MetricSeriesInfo {
            title + " DMA", "Memory Accesses", "", maximum, logScale, { { prefix + "activity_" + channel } } };
    };

    addShare("Host", "CPU Load", "cpu_load");
    result << MetricSeriesInfo { machine, "Refresh Rate", "Fps", 120, false, { { prefix + "fps" } } };
    addShare("Audio Buffer", "Fill Level", "audio_fill_level");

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

        default:
            break;
    }
    return result;
}
