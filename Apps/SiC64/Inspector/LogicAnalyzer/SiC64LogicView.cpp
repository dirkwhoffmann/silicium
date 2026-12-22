// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiC64LogicView.h"
#include "SiC64Controller.h"
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QPainter>
#include <cmath>

using namespace vc64;

SiC64LogicView::SiC64LogicView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSizeF(fontSize);

    connect(this, &SiC64LogicView::optionsChanged, this, [this]() { update(); });
}

bool
SiC64LogicView::refresh()
{
    auto &core = SiC64Controller::core();

    auto latest = samples.empty() ? -1 : samples.back().cycle;

    samples = core.logicAnalyzer.getTrace();
    if (samples.size() > cycles) samples.erase(samples.begin(), samples.end() - cycles);

    bits[0] = 16;
    bits[1] = 8;
    for (int i = 2; i < rows; i++) {
        bits[i] = int(ProbeEnum::bits(Probe(core.get(Opt(long(Opt::LA_PROBE0) + i - 2)))));
    }

    xrayColors = SiC64Controller::instance().getConfigController()->xrayColors();

    update();
    return !samples.empty() && samples.back().cycle != latest;
}

const LogicAnalyzerSample *
SiC64LogicView::sample(int column) const
{
    auto index = column / 2 - (cycles - int(samples.size()));
    return column >= 0 && index >= 0 && index < int(samples.size()) ? &samples[index] : nullptr;
}

BusOwner
SiC64LogicView::owner(int column) const
{
    auto *s = sample(column);

    if (!s) return BusOwner::NONE;
    return isPhi1(column) ? s->ownerPhi1 : s->owner;
}

int
SiC64LogicView::value(int row, int column) const
{
    auto *s = sample(column);

    if (!s) return -1;

    // A floating bus has no value
    if (row < 2 && owner(column) == BusOwner::NONE) return -1;

    if (row == 0) return isPhi1(column) ? s->addrPhi1 : s->addrPhi2;
    if (row == 1) return isPhi1(column) ? s->dataPhi1 : s->dataPhi2;
    return s->values[row - 2];
}

bool
SiC64LogicView::sameCycle(int column1, int column2) const
{
    return column1 / 2 == column2 / 2 && sample(column1) && sample(column2);
}

QString
SiC64LogicView::accessLabel(int column) const
{
    static const char *vicii[] = { "REF", "IDLE", "C", "G", "P", "S" };

    auto *s = sample(column);
    if (!s) return "";

    switch (owner(column)) {

        case BusOwner::VICII:   return vicii[long(isPhi1(column) ? s->accessPhi1 : s->accessPhi2)];
        case BusOwner::CPU:     return s->read ? "READ" : "WRITE";

        default:

            // The CPU stops in phi2 while BA is low
            return !isPhi1(column) && !(s->lines & LA::BA) ? "WAIT" : "";
    }
}

QString
SiC64LogicView::accessDescription(int column) const
{
    static const char *vicii[] = {

        "VICII refresh", "VICII idle access", "VICII c-access",
        "VICII g-access", "VICII p-access", "VICII s-access"
    };

    auto *s = sample(column);
    if (!s) return "";

    switch (owner(column)) {

        case BusOwner::VICII:   return vicii[long(isPhi1(column) ? s->accessPhi1 : s->accessPhi2)];
        case BusOwner::CPU:     return s->read ? "CPU read" : "CPU write";

        default:
            return !isPhi1(column) && !(s->lines & LA::BA) ? "CPU waits" : "";
    }
}

template <class F> int
SiC64LogicView::endOf(int column, F &&belongs)
{
    int result = column + 1;
    while (result < columns && belongs(result)) result++;
    return result;
}

QString
SiC64LogicView::format(int value, int bits) const
{
    int digits = m_hex ? (bits + 3) / 4 : int(std::floor(bits * std::log10(2.0))) + 1;

    return QString("%1").arg(value, m_padded ? digits : 0, m_hex ? 16 : 10, QChar('0')).toUpper();
}

QString
SiC64LogicView::label(int row, int column) const
{
    auto v = value(row, column);

    if (row == 0 && m_symbolic) {

        auto *s = sample(column);
        auto type = isPhi1(column) ? s->typePhi1 : s->typePhi2;
        return QString::fromStdString(LogicAnalyzerAPI::symbolize(u16(v), type));
    }
    return format(v, bits[row]);
}

QVariantMap
SiC64LogicView::sampleAt(qreal x, qreal y) const
{
    if (columnWidth() <= 0 || rowHeight() <= 0) return { };

    auto column = int((x + m_offset) / columnWidth());
    auto row = int(y / rowHeight()) - 1;

    auto *s = sample(column);
    if (!s) return { };

    QVariantMap result {
        { "frame", qint64(s->frame) },
        { "vpos", int(s->vpos) },
        { "hpos", int(s->hpos) },
        { "phase", isPhi1(column) ? 1 : 2 }
    };

    if (auto access = accessDescription(column); !access.isEmpty()) result["access"] = access;

    if (row >= 0 && row < rows && bits[row] && value(row, column) >= 0) {
        result["value"] = format(value(row, column), bits[row]);
    }
    return result;
}

void
SiC64LogicView::paint(QPainter *p)
{
    auto dx = columnWidth();
    if (dx <= 0 || height() <= 0) return;

    // Determine the visible columns
    auto first = std::clamp(int(m_offset / dx), 0, columns - 1);
    auto last = std::clamp(int((m_offset + width()) / dx), 0, columns - 1);

    // Don't start inside a CPU cycle
    if (!isPhi1(first)) first--;

    p->setFont(font);
    p->translate(-m_offset, 0);

    drawGrid(p, first, last);
    drawHeader(p, first, last);

    for (int row = 0; row < rows; row++) {

        if (bits[row] == 1) drawSignal(p, row, first, last);
        if (bits[row] > 1) drawBus(p, row, first, last);
    }
}

void
SiC64LogicView::drawGrid(QPainter *p, int first, int last) const
{
    auto dx = columnWidth();

    for (int i = std::max(first, 1); i <= last; i++) {

        if (isPhi1(i)) {

            p->setPen(QPen(m_lineColor, 0.5));

        } else {

            // Only separate the clock phases if there is enough space
            if (dx < 8) continue;
            p->setPen(QPen(m_lineColor, 0.5, Qt::DotLine));
        }
        p->drawLine(QPointF(i * dx, 0), QPointF(i * dx, height()));
    }
}

void
SiC64LogicView::drawHeader(QPainter *p, int first, int last) const
{
    auto dx = columnWidth();
    auto dy = rowHeight();

    // Number the CPU cycles
    for (int i = first, next; i <= last; i = next) {

        next = endOf(i, [&](int column) { return sameCycle(i, column); });

        if (auto *s = sample(i)) drawText(p, QRectF(i * dx, 0, (next - i) * dx, 0.5 * dy), format(int(s->hpos), 8));
    }

    // Show who accesses the bus. VICII accesses appear in the X-Ray colors
    for (int i = first; i <= last; i++) {

        auto *s = sample(i);
        if (!s) continue;

        if (owner(i) == BusOwner::VICII) {

            auto access = long(isPhi1(i) ? s->accessPhi1 : s->accessPhi2);
            if (access < xrayColors.size()) p->fillRect(QRectF(i * dx, 0.5 * dy - 2, dx, 4), xrayColors[access]);
        }
        drawText(p, QRectF(i * dx, 0.5 * dy, dx, 0.5 * dy), accessLabel(i));
    }
}

void
SiC64LogicView::drawBus(QPainter *p, int row, int first, int last) const
{
    auto dx = columnWidth();
    auto dy = rowHeight();
    auto margin = std::max(0.0, (dy - 24.0) / 2.0);

    for (int i = first, next; i <= last; i = next) {

        auto curr = value(row, i);

        // Draw equal values once per CPU cycle
        next = endOf(i, [&](int column) { return sameCycle(i, column) && value(row, column) == curr; });

        QRectF r(i * dx, (row + 1) * dy + margin, (next - i) * dx, dy - 2 * margin);
        auto y = r.center().y();

        p->setPen(QPen(m_textColor, 1.5));

        if (curr < 0) {

            p->drawLine(QPointF(r.left(), y), QPointF(r.right(), y));
            continue;
        }

        // Draw an open hexagon. Cells with the same value are joined
        bool joinL = i > 0 && value(row, i - 1) == curr;
        bool joinR = next < columns && value(row, next) == curr;
        auto notch = std::min(4.0, 0.2 * r.width());

        for (auto edge : { r.top(), r.bottom() }) {

            const QPointF points[] = {
                { r.left(), joinL ? edge : y }, { r.left() + notch, edge },
                { r.right() - notch, edge }, { r.right(), joinR ? edge : y }
            };

            // Only the diagonal lines benefit from smoothing
            p->setRenderHint(QPainter::Antialiasing, true);
            p->drawPolyline(points, 4);
            p->setRenderHint(QPainter::Antialiasing, false);
        }

        drawText(p, r, label(row, i));
    }
}

void
SiC64LogicView::drawSignal(QPainter *p, int row, int first, int last) const
{
    auto dx = columnWidth();
    auto dy = rowHeight();
    auto margin = std::max(2.0, (dy - 16.0) / 2.0);
    auto top = (row + 1) * dy + margin;
    auto bottom = (row + 2) * dy - margin;

    auto level = [&](int v) { return v < 0 ? 0.5 * (top + bottom) : v ? top : bottom; };

    p->setPen(QPen(m_textColor, 1.5));

    for (int i = first, next; i <= last; i = next) {

        auto curr = value(row, i);
        next = endOf(i, [&](int column) { return value(row, column) == curr; });

        auto y = level(curr);
        p->drawLine(QPointF(i * dx, y), QPointF(next * dx, y));

        if (next < columns) p->drawLine(QPointF(next * dx, y), QPointF(next * dx, level(value(row, next))));
    }
}

void
SiC64LogicView::drawText(QPainter *p, const QRectF &rect, const QString &text) const
{
    const QFontMetricsF metrics(font);

    // Text that does not fit is cut off. Skip it if nothing would be left
    auto shown = metrics.elidedText(text, Qt::ElideRight, rect.width() - 4);
    if (shown.isEmpty() || shown == QChar(0x2026)) return;

    p->setPen(m_textColor);
    p->drawText(rect, Qt::AlignCenter, shown);
}
