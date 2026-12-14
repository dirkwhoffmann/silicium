// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QQuickItem>
#include <cstdint>
#include <vector>

/* Live view of the sound output or a sound channel. The item follows the frames of its window, so
 * it is idle while the window is hidden.
 */
class Si2600Waveform : public QQuickItem {

    Q_OBJECT

    std::vector<uint32_t> buffer;
    int texW = 0;
    int texH = 0;

    // The highest amplitude of the previous plot, used to scale the next one
    float maxAmp = 0.001f;

    // 0 = left output, 1 = right output, 2 = first channel, 3 = second channel
    int m_channel = 0;

    QMetaObject::Connection m_frameConnection;

  public:

    explicit Si2600Waveform(QQuickItem *parent = nullptr);

    Q_PROPERTY(int channel READ channel WRITE setChannel NOTIFY channelChanged)

    int channel() const { return m_channel; }
    void setChannel(int value);

  protected:

    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

  private:

    // Renders the current waveform into 'buffer'
    void grab();

  signals:

    void channelChanged();
};
