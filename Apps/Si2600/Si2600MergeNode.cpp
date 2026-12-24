// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600MergeNode.h"

#include <QSGMaterialShader>
#include <QSGTexture>

namespace {

// Byte offsets into the std140 uniform block both shaders declare
constexpr int uniformMatrix = 0;        // mat4  (64 bytes)
constexpr int uniformOpacity = 64;      // float
constexpr int uniformXrayOverlay = 68;  // float
constexpr int uniformXrayStyle = 72;    // float
constexpr int uniformXrayWeight = 76;   // float
constexpr int uniformSize = 80;

class Si2600MergeShader : public QSGMaterialShader {

  public:

    Si2600MergeShader()
    {
        setShaderFileName(VertexStage, QStringLiteral(":/shaders/si2600merge.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/shaders/si2600merge.frag.qsb"));
    }

    bool updateUniformData(RenderState &state,
                           QSGMaterial *newMaterial,
                           QSGMaterial *oldMaterial) override
    {
        Q_UNUSED(oldMaterial);

        auto *material = static_cast<Si2600MergeMaterial *>(newMaterial);
        auto *buf = state.uniformData();
        Q_ASSERT(buf->size() >= uniformSize);

        if (state.isMatrixDirty()) {
            const auto matrix = state.combinedMatrix();
            memcpy(buf->data() + uniformMatrix, matrix.constData(), 64);
        }

        if (state.isOpacityDirty()) {
            const float opacity = state.opacity();
            memcpy(buf->data() + uniformOpacity, &opacity, 4);
        }

        memcpy(buf->data() + uniformXrayOverlay, &material->xrayOverlay, 4);
        memcpy(buf->data() + uniformXrayStyle, &material->xrayStyle, 4);
        memcpy(buf->data() + uniformXrayWeight, &material->xrayWeight, 4);

        return true;
    }

    void updateSampledImage(RenderState &state,
                            int binding,
                            QSGTexture **texture,
                            QSGMaterial *newMaterial,
                            QSGMaterial *oldMaterial) override
    {
        Q_UNUSED(oldMaterial);

        auto *material = static_cast<Si2600MergeMaterial *>(newMaterial);
        auto *t = (binding == 1) ? material->picture : material->xray;

        if (!t) { *texture = nullptr; return; }

        // Pixels are shown as they are, and the xray pixels are compared
        // against black, so nothing is smoothed
        t->setFiltering(QSGTexture::Nearest);
        t->setMipmapFiltering(QSGTexture::None);
        t->setHorizontalWrapMode(QSGTexture::ClampToEdge);
        t->setVerticalWrapMode(QSGTexture::ClampToEdge);
        t->commitTextureOperations(state.rhi(), state.resourceUpdateBatch());

        *texture = t;
    }
};

} // namespace

Si2600MergeMaterial::Si2600MergeMaterial()
{
    setFlag(QSGMaterial::Blending, true);
}

QSGMaterialType *
Si2600MergeMaterial::type() const
{
    static QSGMaterialType type;
    return &type;
}

QSGMaterialShader *
Si2600MergeMaterial::createShader(QSGRendererInterface::RenderMode) const
{
    return new Si2600MergeShader;
}

int
Si2600MergeMaterial::compare(const QSGMaterial *other) const
{
    auto *o = static_cast<const Si2600MergeMaterial *>(other);

    if (picture != o->picture) return picture < o->picture ? -1 : 1;
    if (xray != o->xray) return xray < o->xray ? -1 : 1;
    if (xrayOverlay != o->xrayOverlay) return xrayOverlay < o->xrayOverlay ? -1 : 1;
    if (xrayStyle != o->xrayStyle) return xrayStyle < o->xrayStyle ? -1 : 1;
    if (xrayWeight != o->xrayWeight) return xrayWeight < o->xrayWeight ? -1 : 1;

    return 0;
}

Si2600MergeNode::Si2600MergeNode() : PictureNode(m_material, QStringLiteral(":/shaders/si2600merge.frag.qsb"))
{
}

Si2600MergeNode::~Si2600MergeNode()
{
    delete m_picture;
    delete m_xray;
}

void
Si2600MergeNode::setPictureTexture(QSGTexture *texture)
{
    if (m_picture == texture) return;

    delete m_picture;
    m_picture = texture;
}

void
Si2600MergeNode::setXrayTexture(QSGTexture *texture)
{
    if (m_xray == texture) return;

    delete m_xray;
    m_xray = texture;
}

PictureNode::Picture
Si2600MergeNode::picture() const
{
    // Enlarge the pixels first, because the shader chain smoothes the picture.
    // This way, they keep their sharp edges.
    const auto size = m_material.picture ? m_material.picture->textureSize() : QSize();

    Picture result {

        .size = QSize(8 * size.width(), 4 * size.height()),
        .textures = {

            { m_material.picture, shaderlib::Filter::Nearest },
            { m_material.xray, shaderlib::Filter::Nearest }
        },
        .uniforms = { }
    };

    // Same layout as the uniform block in si2600merge.frag
    const struct {

        float matrix[16];
        float opacity;
        float xrayOverlay, xrayStyle, xrayWeight;

    } uniforms {

        { }, 1.0f,
        m_material.xrayOverlay, m_material.xrayStyle, m_material.xrayWeight
    };
    static_assert(sizeof(uniforms) == uniformSize);
    result.setUniforms(uniforms);

    return result;
}
