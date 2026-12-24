// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QSGTexture>
#include <rhi/qrhi.h>

namespace shaderlib {

/* Makes a texture available to the scene graph of Qt Quick.
 *
 * This class is used instead of QQuickWindow::createTextureFromRhiTexture(),
 * because the texture returned by this function deletes the wrapped one. The
 * textures of a shader chain belong to the chain.
 *
 * The library itself doesn't need Qt Quick. Applications that include this
 * header have to link it.
 */
class SceneTexture final : public QSGTexture {

    QRhiTexture *texture = nullptr;

  public:

    void setTexture(QRhiTexture *value) { texture = value; }

    QRhiTexture *rhiTexture() const override { return texture; }
    qint64 comparisonKey() const override { return qint64(texture); }
    QSize textureSize() const override { return texture ? texture->pixelSize() : QSize(); }
    bool hasAlphaChannel() const override { return false; }
    bool hasMipmaps() const override { return false; }
};

}
