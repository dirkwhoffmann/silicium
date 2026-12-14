// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Tiara.h"
#include <QColor>
#include <QFont>
#include <QQuickPaintedItem>
#include <QVariantMap>
#include <vector>

/* The timing diagram of the logic analyzer. It shows the most recent samples
 * of the trace, one per column, with the newest one at the right end. A sample
 * belongs to a color clock cycle. Three of them make up a CPU cycle.
 *
 * The diagram can be much wider than the item, which only draws the section
 * that starts at 'offset'.
 */
class Si2600LogicView : public QQuickPaintedItem {

    Q_OBJECT

    // Address bus, data bus, and the probes
    static constexpr int rows = 2 + int(tiara::LA_CHANNEL_COUNT);

    // Number of columns (a bit more than a line)
    static constexpr int columns = 256;

    static constexpr qreal fontSize = 9.0;

    // The samples to show. If there are too few of them, the first columns
    // stay empty.
    std::vector<tiara::LogicAnalyzerSample> samples;

    // Number of bits in each row (0 = nothing to show)
    int bits[rows] = { };

    // Colors of the register writes
    QList<QColor> xrayColors;

    QFont font;

    qreal m_offset = 0.0;
    qreal m_contentWidth = 0.0;
    bool m_hex = true;
    bool m_padded = false;
    bool m_symbolic = false;
    QColor m_textColor = Qt::black;
    QColor m_lineColor = Qt::gray;

  public:

    Q_PROPERTY(int columnCount READ columnCount CONSTANT)
    Q_PROPERTY(qreal offset MEMBER m_offset NOTIFY optionsChanged)
    Q_PROPERTY(qreal contentWidth MEMBER m_contentWidth NOTIFY optionsChanged)
    Q_PROPERTY(bool hex MEMBER m_hex NOTIFY optionsChanged)
    Q_PROPERTY(bool padded MEMBER m_padded NOTIFY optionsChanged)
    Q_PROPERTY(bool symbolic MEMBER m_symbolic NOTIFY optionsChanged)
    Q_PROPERTY(QColor textColor MEMBER m_textColor NOTIFY optionsChanged)
    Q_PROPERTY(QColor lineColor MEMBER m_lineColor NOTIFY optionsChanged)

    explicit Si2600LogicView(QQuickItem *parent = nullptr);

    int columnCount() const { return columns; }

    // Reads the trace. Returns true if there are new samples
    Q_INVOKABLE bool refresh();

    // Describes the sample at a certain position: { frame, vpos, hpos, value }.
    // The result is empty if there is none. The value is optional.
    Q_INVOKABLE QVariantMap sampleAt(qreal x, qreal y) const;

    void paint(QPainter *painter) override;

  private:

    qreal columnWidth() const { return m_contentWidth / columns; }
    qreal rowHeight() const { return height() / (rows + 1); }

    // Returns the sample of a column (null if there is none)
    const tiara::LogicAnalyzerSample *sample(int column) const;

    // Returns the value of a row in a certain column (-1 if there is none)
    int value(int row, int column) const;

    // Checks if two columns belong to the same CPU cycle
    bool sameCycle(int column1, int column2) const;

    // Checks if the CPU waited in the cycle that starts in a certain column
    bool isWaiting(int column) const;

    // Returns the first column behind a range of columns that form a unit
    template <class F> static int endOf(int column, F &&belongs);

    QString format(int value, int bits) const;
    QString label(int row, int column) const;

    void drawGrid(QPainter *p, int first, int last) const;
    void drawHeader(QPainter *p, int first, int last) const;
    void drawBus(QPainter *p, int row, int first, int last) const;
    void drawSignal(QPainter *p, int row, int first, int last) const;
    void drawText(QPainter *p, const QRectF &rect, const QString &text) const;

  signals:

    void optionsChanged();
};
