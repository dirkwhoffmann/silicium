// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "SceneTexture.h"
#include "ShaderChain.h"

#include <QSGGeometry>
#include <QSGGeometryNode>
#include <QSGTextureMaterial>
#include <memory>

class QQuickWindow;
class QSGTexture;

/* Draws the picture of an emulator, with or without effects
 *
 * Without effects, the node draws the emulator textures directly to the screen.
 * The subclass provides the material that does this.
 *
 * With effects, the fragment shader of this material draws the picture into a
 * texture first. It is passed through the shader chain (shaderlib), and the node
 * shows the result (see preprocess()).
 */
class PictureNode : public QSGGeometryNode {

  protected:

    // What the fragment shader of the material needs to draw the picture
    struct Picture {

        // Size of the texture to draw into
        QSize size;

        // The emulator textures (bindings 1, 2, ...)
        struct Texture { QSGTexture *texture; shaderlib::Filter filter; };
        std::vector<Texture> textures;

        // The contents of the uniform block (binding 0)
        std::vector<std::byte> uniforms;

        template <class T> void setUniforms(const T &block)
        {
            auto *bytes = reinterpret_cast<const std::byte *>(&block);
            uniforms.assign(bytes, bytes + sizeof(block));
        }
    };

    // Describes the current picture. Called on the render thread.
    virtual Picture picture() const = 0;

  public:

    /* The material draws the picture without effects. It belongs to the subclass.
     * 'shader' is the resource path of its fragment shader.
     */
    PictureNode(QSGMaterial &material, const QString &shader);

    // 'source' is in normalized texture coordinates
    void updateGeometry(const QRectF &target, const QRectF &source);

    /* Hands over the shader settings and the size of the output in pixels. Must
     * be called after the textures and the geometry have been updated.
     */
    void updateEffects(QQuickWindow *window, const shaderlib::Settings &settings, QSize size);

    // Runs the shader chain. Called by the scene graph before anything is drawn.
    void preprocess() override;

  private:

    // Shows the picture directly, without any effects
    void showPicture();

    // Draws the picture into a texture and runs the shader chain
    QRhiTexture *renderEffects();

    QSGGeometry m_geometry;

    QSGMaterial &m_pictureMaterial;
    QString m_pictureShader;

    // The area to draw and the visible part of the picture
    QRectF m_target;
    QRectF m_source;

    // Everything that is needed to apply effects. Only exists while they are used.
    struct Effects {

        shaderlib::Pass pass;
        shaderlib::Resource<QRhiTexture> picture;
        shaderlib::ShaderChain chain;

        // The result, wrapped for the scene graph
        shaderlib::SceneTexture texture;

        explicit Effects(const QString &shader) : pass(shader) { }
    };
    std::unique_ptr<Effects> m_effects;
    QSGTextureMaterial m_effectMaterial;

    QQuickWindow *m_window = nullptr;
    shaderlib::Settings m_settings;
    QSize m_size;

    // Set if the shader chain needs to be run
    bool m_render = false;
};
