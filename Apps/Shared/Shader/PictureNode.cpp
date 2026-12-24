// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "PictureNode.h"

#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QSGTexture>

PictureNode::PictureNode(QSGMaterial &material, const QString &shader) :
    m_geometry(QSGGeometry::defaultAttributes_TexturedPoint2D(), 4),
    m_pictureMaterial(material),
    m_pictureShader(shader)
{
    setGeometry(&m_geometry);
    setMaterial(&m_pictureMaterial);
    setFlag(QSGNode::UsePreprocess);
}

void
PictureNode::updateGeometry(const QRectF &target, const QRectF &source)
{
    m_target = target;
    m_source = source;

    // The result of the shader chain only contains the visible part
    QSGGeometry::updateTexturedRectGeometry(&m_geometry, target, m_effects ? QRectF(0, 0, 1, 1) : source);
    markDirty(QSGNode::DirtyGeometry);
}

void
PictureNode::updateEffects(QQuickWindow *window, const shaderlib::Settings &settings, QSize size)
{
    m_window = window;
    m_settings = settings;
    m_size = size;

    // There is no graphics context if Qt draws in software
    const bool enable = settings.active() && window && window->rhi();

    if (enable && !m_effects) {

        m_effects = std::make_unique<Effects>(m_pictureShader);
        updateGeometry(m_target, m_source);

    } else if (!enable && m_effects) {

        showPicture();
    }
    m_render = enable;
}

void
PictureNode::showPicture()
{
    setMaterial(&m_pictureMaterial);
    m_effectMaterial.setTexture(nullptr);
    m_effects.reset();
    m_render = false;

    updateGeometry(m_target, m_source);
    markDirty(QSGNode::DirtyMaterial);
}

void
PictureNode::preprocess()
{
    // Reuse the previous result if nothing has changed
    if (!m_render) return;
    m_render = false;

    auto *result = renderEffects();

    // Fall back to the plain picture if something went wrong
    if (!result) { showPicture(); return; }

    m_effects->texture.setTexture(result);
    m_effectMaterial.setTexture(&m_effects->texture);
    m_effectMaterial.setFiltering(QSGTexture::Linear);
    setMaterial(&m_effectMaterial);
    markDirty(QSGNode::DirtyMaterial);
}

QRhiTexture *
PictureNode::renderEffects()
{
    auto *rhi = m_window->rhi();
    if (!rhi) return nullptr;

    // Get the command buffer of the current frame
    auto *cb = static_cast<QRhiCommandBuffer *>(
        m_window->rendererInterface()->getResource(m_window, QSGRendererInterface::RhiRedirectCommandBuffer));
    if (!cb && m_window->swapChain()) cb = m_window->swapChain()->currentFrameCommandBuffer();
    if (!cb) return nullptr;

    const auto picture = this->picture();

    // Upload the textures. The scene graph only does this for textures it draws.
    auto *updates = rhi->nextResourceUpdateBatch();
    for (auto &it : picture.textures) if (it.texture) it.texture->commitTextureOperations(rhi, updates);
    cb->resourceUpdate(updates);

    std::vector<shaderlib::Input> inputs;
    for (auto &it : picture.textures) {
        inputs.push_back({ it.texture ? it.texture->rhiTexture() : nullptr, it.filter });
    }

    // Draw the picture
    shaderlib::ensureTexture(rhi, m_effects->picture, picture.size);

    const shaderlib::Context context { rhi, cb, float(m_window->effectiveDevicePixelRatio()) };
    auto *texture = m_effects->picture.get();
    m_effects->pass.beginFrame();
    if (!m_effects->pass.run(context, inputs, { texture }, picture.uniforms.data(), picture.uniforms.size())) return nullptr;

    // Apply the effects
    return m_effects->chain.run(context, m_settings, texture, m_source, m_size);
}
