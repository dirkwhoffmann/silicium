// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600XRayView.h"
#include "Si2600Controller.h"
#include <QQuickWindow>
#include <QSGSimpleTextureNode>

using tiara::Texture;

Si2600XRayView::Si2600XRayView(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

void
Si2600XRayView::itemChange(ItemChange change, const ItemChangeData &value)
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
Si2600XRayView::grab()
{
    // Nothing to show if X-Ray is off
    if (!isVisible()) return;

    auto &core = Si2600Controller::core();

    // Skip the lines the TV standard does not use
    auto height = std::min(isize(Texture::height), isize(core.getVideoTraits().height));

    core.withXRayTexture([&](const Texture &texture) {

        image = QImage(reinterpret_cast<const uchar *>(texture.pixels.ptr),
                       int(Texture::width), int(height), QImage::Format_ARGB32).copy();
    });
}

QSGNode *
Si2600XRayView::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (image.isNull()) {
        delete node;
        return nullptr;
    }

    auto *textureNode = static_cast<QSGSimpleTextureNode *>(node);

    if (!textureNode) {

        textureNode = new QSGSimpleTextureNode();
        textureNode->setOwnsTexture(true);
        textureNode->setFiltering(QSGTexture::Linear);
    }

    textureNode->setTexture(window()->createTextureFromImage(image, QQuickWindow::TextureIsOpaque));
    textureNode->setRect(boundingRect());

    return textureNode;
}
