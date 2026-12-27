// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiC64XRayView.h"
#include "SiC64Controller.h"
#include "VirtualC64.h"

#include <QQuickWindow>
#include <QSGSimpleTextureNode>

SiC64XRayView::SiC64XRayView(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

void
SiC64XRayView::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemSceneChange) {

        disconnectFromWindow();
        if (value.window) connectToWindow(value.window);
    }

    QQuickItem::itemChange(change, value);
}

void
SiC64XRayView::connectToWindow(QQuickWindow *win)
{
    // Grab a fresh DMA texture and repaint once per rendered frame, exactly
    // like SiC64Renderer. Because a hidden window emits no frames, this loop
    // is naturally idle while the X-Ray inspector is closed.
    m_frameConnection = connect(win, &QQuickWindow::frameSwapped, this, [this]() {
        grab();
        update();
    });
}

void
SiC64XRayView::disconnectFromWindow()
{
    if (m_frameConnection) {

        disconnect(m_frameConnection);
        m_frameConnection = QMetaObject::Connection();
    }
}

void
SiC64XRayView::grab()
{
    auto &videoPort = SiC64Controller::core().videoPort;

    videoPort.lockTexture();
    const u32 *tex = videoPort.getXrayTexture();

    if (tex) {

        buffer.assign(tex, tex + (vc64::Tex::width * vc64::Tex::height));
        width = int(vc64::Tex::width);
        height = int(vc64::Tex::height);
    }
    videoPort.unlockTexture();
}

QSGNode *
SiC64XRayView::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (buffer.empty() || width <= 0 || height <= 0) {
        delete node;
        return nullptr;
    }

    auto *textureNode = static_cast<QSGSimpleTextureNode *>(node);
    if (!textureNode) {
        textureNode = new QSGSimpleTextureNode();
        textureNode->setOwnsTexture(true);
    }

    // Wrap the private copy in a QImage (no copy) and hand it to the scene
    // graph, which copies it into a GPU texture.
    QImage img(reinterpret_cast<const uchar *>(buffer.data()),
               int(width), int(height), QImage::Format_ARGB32);

    textureNode->setTexture(window()->createTextureFromImage(img));
    textureNode->setRect(boundingRect());
    textureNode->setFiltering(QSGTexture::Linear);

    return textureNode;
}
