// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGMaterial>
#include <QSGTextureMaterial>
#include <memory>

#include "SceneTexture.h"
#include "ShaderChain.h"

class QQuickWindow;
class QSGTexture;

// Draws the Amiga picture by weaving its two half-frames (fields) together --
// the Qt counterpart of vAmiga's merge1X4Y/scale1X4Y compute kernels (see
// GUI/Metal/Shaders.metal and Canvas.makeCommandBuffer()).
//
// vAmiga materializes the result in a 4x-height merge texture because a chain
// of further compute passes (enhancer, bloom, upscaler, scanlines) reads it
// back. Without any effects, SiAmiga doesn't need such a texture. The merged
// picture goes straight to the screen, and the field selection happens in the
// fragment shader at sample time.
//
// With effects, the same shader draws the merged picture into a texture with
// one line per field line. It is passed through the shader chain (shaderlib),
// and the node shows the result (see SiAmMergeNode::preprocess()).
//
// Non-interlace mode points both texture slots at the same field and leaves
// both scales at 1.0, which collapses the merge to scale1X4Y's plain copy.

class SiAmMergeMaterial : public QSGMaterial {

  public:

    SiAmMergeMaterial();

    QSGMaterialType *type() const override;
    QSGMaterialShader *createShader(QSGRendererInterface::RenderMode) const override;
    int compare(const QSGMaterial *other) const override;

    // Field textures, owned by the node rather than by this material. Both
    // point at the same texture while the machine isn't interlacing.
    QSGTexture *longFrame = nullptr;
    QSGTexture *shortFrame = nullptr;

    // The xray textures of both fields (same dimensions as the field textures)
    QSGTexture *longXray = nullptr;
    QSGTexture *shortXray = nullptr;

    // Blends the xray texture into the picture if set (see merge.frag)
    float xrayOverlay = 0.0f;
    float xrayFgWeight = 0.0f;
    float xrayBgWeight = 0.0f;

    // Per-field brightness, used to emulate interlace flicker
    float longFrameScale = 1.0f;
    float shortFrameScale = 1.0f;

    // Height of a single field texture, in texels
    float texHeight = 1.0f;
};

class SiAmMergeNode : public QSGGeometryNode {

  public:

    SiAmMergeNode();
    ~SiAmMergeNode() override;

    SiAmMergeMaterial *mergeMaterial() { return &m_material; }

    QSGTexture *longFrameTexture() const { return m_lfTexture; }
    QSGTexture *shortFrameTexture() const { return m_sfTexture; }
    QSGTexture *longXrayTexture() const { return m_lxTexture; }
    QSGTexture *shortXrayTexture() const { return m_sxTexture; }

    // Both take ownership and drop whatever texture they replace. Called
    // from updatePaintNode(), i.e. on the render thread, which is also where
    // this node is destroyed -- so every texture create and delete stays on
    // the thread that owns the graphics resources.
    void setLongFrameTexture(QSGTexture *texture);
    void setShortFrameTexture(QSGTexture *texture);
    void setLongXrayTexture(QSGTexture *texture);
    void setShortXrayTexture(QSGTexture *texture);

    // 'source' is in normalized texture coordinates
    void updateGeometry(const QRectF &target, const QRectF &source);

    /* Hands over the shader settings and the size of the output in pixels. Must
     * be called after the textures and the geometry have been updated.
     */
    void updateEffects(QQuickWindow *window, const shaderlib::Settings &settings, QSize size);

    // Runs the shader chain. Called by the scene graph before anything is drawn.
    void preprocess() override;

  private:

    // Shows the merged picture directly, without any effects
    void showPicture();

    // Draws the merged picture and runs the shader chain
    QRhiTexture *renderEffects();

    QSGGeometry m_geometry;
    SiAmMergeMaterial m_material;

    // The area to draw and the visible part of the picture
    QRectF m_target;
    QRectF m_source;

    // Everything that is needed to apply effects. Only exists while they are used.
    struct Effects {

        shaderlib::Pass merge { QStringLiteral(":/shaders/merge.frag.qsb") };
        shaderlib::Resource<QRhiTexture> merged;
        shaderlib::ShaderChain chain;

        // The result, wrapped for the scene graph
        shaderlib::SceneTexture texture;
    };
    std::unique_ptr<Effects> m_effects;
    QSGTextureMaterial m_effectMaterial;

    QQuickWindow *m_window = nullptr;
    shaderlib::Settings m_settings;
    QSize m_size;

    // Set if the shader chain needs to be run
    bool m_render = false;

    QSGTexture *m_lfTexture = nullptr;
    QSGTexture *m_sfTexture = nullptr;
    QSGTexture *m_lxTexture = nullptr;
    QSGTexture *m_sxTexture = nullptr;
};
