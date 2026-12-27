// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600LogicView.h"
#include "Si2600Controller.h"
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QPainter>
#include <cmath>

using namespace tiara;

Si2600LogicView::Si2600LogicView(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSizeF(fontSize);

    connect(this, &Si2600LogicView::optionsChanged, this, [this]() { update(); });
}

bool
Si2600LogicView::refresh()
{
    auto &core = Si2600Controller::core();

    auto latest = samples.empty() ? -1 : samples.back().cycle;

    samples = core.logicAnalyzer.getTrace();
    if (samples.size() > columns) samples.erase(samples.begin(), samples.end() - columns);

    // The CPU has 13 address lines
    bits[0] = 13;
    bits[1] = 8;
    for (int i = 2; i < rows; i++) {
        bits[i] = int(ProbeEnum::bits(Probe(core.get(Opt(long(Opt::LA_PROBE0) + i - 2)))));
    }

    xrayColors = Si2600Controller::instance().getConfigController()->xrayColors();

    update();
    return !samples.empty() && samples.back().cycle != latest;
}

const LogicAnalyzerSample *
Si2600LogicView::sample(int column) const
{
    auto index = column - (columns - int(samples.size()));
    return index >= 0 && index < int(samples.size()) ? &samples[index] : nullptr;
}

int
Si2600LogicView::value(int row, int column) const
{
    auto *s = sample(column);

    if (!s) return -1;
    if (row == 0) return s->state.addrBus;
    if (row == 1) return s->state.dataBus;
    return s->values[row - 2];
}

bool
Si2600LogicView::sameCycle(int column1, int column2) const
{
    auto *s1 = sample(column1), *s2 = sample(column2);
    return s1 && s2 && s1->cycle == s2->cycle;
}

bool
Si2600LogicView::isWaiting(int column) const
{
    /* The CPU runs first in a cycle, so it is the previous sample that tells
     * what it has seen on the RDY line. A register write is always carried
     * out, because the 6507 only stops in read cycles.
     */
    auto *s = sample(column > 0 && sample(column - 1) ? column - 1 : column);
    return s && !s->state.is(XRAY_RDY) && sample(column)->state.reg == TIA_VOID;
}

template <class F> int
Si2600LogicView::endOf(int column, F &&belongs)
{
    int result = column + 1;
    while (result < columns && belongs(result)) result++;
    return result;
}

QString
Si2600LogicView::format(int value, int bits) const
{
    int digits = m_hex ? (bits + 3) / 4 : int(std::floor(bits * std::log10(2.0))) + 1;

    return QString("%1").arg(value, m_padded ? digits : 0, m_hex ? 16 : 10, QChar('0')).toUpper();
}

QString
Si2600LogicView::label(int row, int column) const
{
    auto v = value(row, column);

    if (row == 0 && m_symbolic) {
        return QString::fromStdString(Tiara::symbolize(u16(v), sample(column)->read));
    }
    return format(v, bits[row]);
}

QVariantMap
Si2600LogicView::sampleAt(qreal x, qreal y) const
{
    if (columnWidth() <= 0 || rowHeight() <= 0) return { };

    auto column = int((x + m_offset) / columnWidth());
    auto row = int(y / rowHeight()) - 1;

    auto *s = sample(column);
    if (!s) return { };

    QVariantMap result {
        { "frame", qint64(s->frame) },
        { "vpos", int(s->vpos) },
        { "hpos", int(s->hpos) }
    };

    if (row >= 0 && row < rows && bits[row] && value(row, column) >= 0) {
        result["value"] = format(value(row, column), bits[row]);
    }
    return result;
}

void
Si2600LogicView::paint(QPainter *p)
{
    auto dx = columnWidth();
    if (dx <= 0 || height() <= 0) return;

    // Determine the visible columns
    auto first = std::clamp(int(m_offset / dx), 0, columns - 1);
    auto last = std::clamp(int((m_offset + width()) / dx), 0, columns - 1);

    // Don't start inside a CPU cycle
    while (first > 0 && sameCycle(first - 1, first)) first--;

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
Si2600LogicView::drawGrid(QPainter *p, int first, int last) const
{
    auto dx = columnWidth();
    p->setPen(QPen(m_lineColor, 0.5));

    for (int i = std::max(first, 1); i <= last; i++) {

        // Only separate the CPU cycles if there is little space
        if (dx < 8 && sameCycle(i - 1, i)) continue;
        p->drawLine(QPointF(i * dx, 0), QPointF(i * dx, height()));
    }
}

void
Si2600LogicView::drawHeader(QPainter *p, int first, int last) const
{
    auto dx = columnWidth();
    auto dy = rowHeight();

    // Only number the CPU cycles if there is no space for three digits
    bool narrow = dx < QFontMetricsF(font).horizontalAdvance("000") + 4;

    for (int i = first, next; i <= last; i = next) {

        next = endOf(i, [&](int column) { return narrow && sameCycle(i, column); });

        if (auto *s = sample(i)) drawText(p, QRectF(i * dx, 0, (next - i) * dx, 0.5 * dy), format(int(s->hpos), 8));
    }

    for (int i = first, next; i <= last; i = next) {

        next = endOf(i, [&](int column) { return sameCycle(i, column); });

        auto *s = sample(i);
        if (!s) continue;

        // Show what the CPU does. Register writes appear in the X-Ray colors
        QString text = s->read ? "READ" : "WRITE";
        std::optional<XRayChannel> channel;

        if (s->state.reg != TIA_VOID) {

            text = TIARegisterEnum::key(TIARegister(s->state.reg));
            channel = Tiara::getXRayChannel(TIARegister(s->state.reg));

        } else if (isWaiting(i)) {

            text = "WAIT";
            channel = XRayChannel::WAIT;
        }

        if (channel) {
            p->fillRect(QRectF(i * dx, 0.5 * dy - 2, (next - i) * dx, 4), xrayColors[int(*channel)]);
        }
        drawText(p, QRectF(i * dx, 0.5 * dy, (next - i) * dx, 0.5 * dy), text);
    }
}

void
Si2600LogicView::drawBus(QPainter *p, int row, int first, int last) const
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
Si2600LogicView::drawSignal(QPainter *p, int row, int first, int last) const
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
Si2600LogicView::drawText(QPainter *p, const QRectF &rect, const QString &text) const
{
    const QFontMetricsF metrics(font);

    // Text that does not fit is cut off. Skip it if nothing would be left
    auto shown = metrics.elidedText(text, Qt::ElideRight, rect.width() - 4);
    if (shown.isEmpty() || shown == QChar(0x2026)) return;

    p->setPen(m_textColor);
    p->drawText(rect, Qt::AlignCenter, shown);
}
