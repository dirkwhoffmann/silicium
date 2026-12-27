// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600Waveform.h"
#include "Si2600Controller.h"
#include <QQuickWindow>
#include <QSGSimpleTextureNode>

Si2600Waveform::Si2600Waveform(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

void
Si2600Waveform::setChannel(int value)
{
    if (m_channel != value) {

        m_channel = value;
        emit channelChanged();
    }
}

void
Si2600Waveform::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemSceneChange) {

        disconnect(m_frameConnection);

        if (value.window) {

            m_frameConnection = connect(value.window, &QQuickWindow::frameSwapped, this, [this]() {
                grab();
                update();
            });
        }
    }

    QQuickItem::itemChange(change, value);
}

void
Si2600Waveform::grab()
{
    qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    texW = qRound(width() * dpr);
    texH = qRound(height() * dpr);
    if (texW <= 0 || texH <= 0) return;

    // The color is white with full opacity
    buffer.resize(size_t(texW) * size_t(texH));
    maxAmp = Si2600Controller::core().audioPort.draw(buffer.data(), texW, texH, maxAmp, 0xFFFFFFFF, m_channel);
}

QSGNode *
Si2600Waveform::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (texW <= 0 || texH <= 0 || buffer.size() != size_t(texW) * size_t(texH)) {
        delete node;
        return nullptr;
    }

    auto *textureNode = static_cast<QSGSimpleTextureNode *>(node);

    if (!textureNode) {

        textureNode = new QSGSimpleTextureNode();
        textureNode->setOwnsTexture(true);
        textureNode->setFiltering(QSGTexture::Linear);
    }

    QImage img(reinterpret_cast<const uchar *>(buffer.data()), texW, texH, QImage::Format_ARGB32);
    textureNode->setTexture(window()->createTextureFromImage(img));
    textureNode->setRect(boundingRect());

    return textureNode;
}
