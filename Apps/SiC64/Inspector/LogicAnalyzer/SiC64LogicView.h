// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "VirtualC64.h"
#include <QColor>
#include <QFont>
#include <QQuickPaintedItem>
#include <QVariantMap>
#include <vector>

/* The timing diagram of the logic analyzer. It shows the most recent samples
 * of the trace with the newest one at the right end. A sample belongs to a CPU
 * cycle, which is drawn as two columns: one for each clock phase. In the first
 * phase (phi1), VICII accesses the bus. In the second one (phi2), the bus
 * belongs to the CPU, unless VICII has taken it away.
 *
 * The diagram can be much wider than the item, which only draws the section
 * that starts at 'offset'.
 */
class SiC64LogicView : public QQuickPaintedItem {

    Q_OBJECT

    // Address bus, data bus, and the probes
    static constexpr int rows = 2 + int(vc64::LA_CHANNEL_COUNT);

    // Number of CPU cycles (a bit more than four lines)
    static constexpr int cycles = 256;

    // Number of columns (two per cycle)
    static constexpr int columns = 2 * cycles;

    static constexpr qreal fontSize = 9.0;

    // The samples to show. If there are too few of them, the first columns
    // stay empty.
    std::vector<vc64::LogicAnalyzerSample> samples;

    // Number of bits in each row (0 = nothing to show)
    int bits[rows] = { };

    // Colors of the VICII accesses (indexed by MemAccess)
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

    explicit SiC64LogicView(QQuickItem *parent = nullptr);

    int columnCount() const { return columns; }

    // Reads the trace. Returns true if there are new samples
    Q_INVOKABLE bool refresh();

    // Describes the sample at a certain position:
    // { frame, vpos, hpos, phase, access, value }. The result is empty if
    // there is none. The access and the value are optional.
    Q_INVOKABLE QVariantMap sampleAt(qreal x, qreal y) const;

    void paint(QPainter *painter) override;

  private:

    qreal columnWidth() const { return m_contentWidth / columns; }
    qreal rowHeight() const { return height() / (rows + 1); }

    // Returns the sample of a column (null if there is none)
    const vc64::LogicAnalyzerSample *sample(int column) const;

    // Checks if a column shows the first clock phase
    static bool isPhi1(int column) { return column % 2 == 0; }

    // Returns the device that has accessed the bus in a column
    vc64::BusOwner owner(int column) const;

    // Returns the value of a row in a certain column (-1 if there is none)
    int value(int row, int column) const;

    // Checks if two columns belong to the same CPU cycle
    bool sameCycle(int column1, int column2) const;

    // Describes the bus access of a column (empty if there is none)
    QString accessLabel(int column) const;
    QString accessDescription(int column) const;

    // Returns the first column behind a range of columns that form a unit
    template <class F> static int endOf(int column, F &&belongs);

    QString format(int value, int bits) const;

    // Returns the text of a bus cell. In symbolic mode, addresses are shown
    // as the register or the memory they have reached
    QString label(int row, int column) const;

    void drawGrid(QPainter *p, int first, int last) const;
    void drawHeader(QPainter *p, int first, int last) const;
    void drawBus(QPainter *p, int row, int first, int last) const;
    void drawSignal(QPainter *p, int row, int first, int last) const;
    void drawText(QPainter *p, const QRectF &rect, const QString &text) const;

  signals:

    void optionsChanged();
};
