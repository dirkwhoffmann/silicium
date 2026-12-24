// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmMergeNode.h"

#include <QQuickWindow>
#include <QSGMaterialShader>
#include <QSGRendererInterface>
#include <QSGTexture>

namespace {

// Byte offsets into the std140 uniform block both shaders declare
constexpr int uniformMatrix = 0;            // mat4  (64 bytes)
constexpr int uniformOpacity = 64;          // float
constexpr int uniformLongFrameScale = 68;   // float
constexpr int uniformShortFrameScale = 72;  // float
constexpr int uniformTexHeight = 76;        // float
constexpr int uniformXrayOverlay = 80;      // float
constexpr int uniformXrayFgWeight = 84;     // float
constexpr int uniformXrayBgWeight = 88;     // float
constexpr int uniformSize = 92;

class SiAmMergeShader : public QSGMaterialShader {

  public:

    SiAmMergeShader()
    {
        setShaderFileName(VertexStage, QStringLiteral(":/shaders/merge.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/shaders/merge.frag.qsb"));
    }

    bool updateUniformData(RenderState &state,
                           QSGMaterial *newMaterial,
                           QSGMaterial *oldMaterial) override
    {
        Q_UNUSED(oldMaterial);

        auto *material = static_cast<SiAmMergeMaterial *>(newMaterial);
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

        // The scales change with every interlaced frame (see the flicker
        // handling in SiAmRenderer::tick()), so they're always rewritten.
        memcpy(buf->data() + uniformLongFrameScale, &material->longFrameScale, 4);
        memcpy(buf->data() + uniformShortFrameScale, &material->shortFrameScale, 4);
        memcpy(buf->data() + uniformTexHeight, &material->texHeight, 4);
        memcpy(buf->data() + uniformXrayOverlay, &material->xrayOverlay, 4);
        memcpy(buf->data() + uniformXrayFgWeight, &material->xrayFgWeight, 4);
        memcpy(buf->data() + uniformXrayBgWeight, &material->xrayBgWeight, 4);

        return true;
    }

    void updateSampledImage(RenderState &state,
                            int binding,
                            QSGTexture **texture,
                            QSGMaterial *newMaterial,
                            QSGMaterial *oldMaterial) override
    {
        Q_UNUSED(oldMaterial);

        auto *material = static_cast<SiAmMergeMaterial *>(newMaterial);
        QSGTexture *t = nullptr;
        switch (binding) {

            case 1: t = material->longFrame; break;
            case 2: t = material->shortFrame; break;
            case 3: t = material->longXray; break;
            default: t = material->shortXray; break;
        }

        if (!t) { *texture = nullptr; return; }

        // The xray pixels are compared against black, so they are not smoothed
        const bool xray = binding >= 3;

        t->setFiltering(xray ? QSGTexture::Nearest : QSGTexture::Linear);
        t->setMipmapFiltering(QSGTexture::None);
        t->setHorizontalWrapMode(QSGTexture::ClampToEdge);
        t->setVerticalWrapMode(QSGTexture::ClampToEdge);
        t->commitTextureOperations(state.rhi(), state.resourceUpdateBatch());

        *texture = t;
    }
};

} // namespace

SiAmMergeMaterial::SiAmMergeMaterial()
{
    setFlag(QSGMaterial::Blending, true);
}

QSGMaterialType *
SiAmMergeMaterial::type() const
{
    static QSGMaterialType type;
    return &type;
}

QSGMaterialShader *
SiAmMergeMaterial::createShader(QSGRendererInterface::RenderMode) const
{
    return new SiAmMergeShader;
}

int
SiAmMergeMaterial::compare(const QSGMaterial *other) const
{
    auto *o = static_cast<const SiAmMergeMaterial *>(other);

    if (longFrame != o->longFrame) return longFrame < o->longFrame ? -1 : 1;
    if (shortFrame != o->shortFrame) return shortFrame < o->shortFrame ? -1 : 1;
    if (longXray != o->longXray) return longXray < o->longXray ? -1 : 1;
    if (shortXray != o->shortXray) return shortXray < o->shortXray ? -1 : 1;
    if (xrayOverlay != o->xrayOverlay) return xrayOverlay < o->xrayOverlay ? -1 : 1;
    if (xrayFgWeight != o->xrayFgWeight) return xrayFgWeight < o->xrayFgWeight ? -1 : 1;
    if (xrayBgWeight != o->xrayBgWeight) return xrayBgWeight < o->xrayBgWeight ? -1 : 1;
    if (longFrameScale != o->longFrameScale) return longFrameScale < o->longFrameScale ? -1 : 1;
    if (shortFrameScale != o->shortFrameScale) return shortFrameScale < o->shortFrameScale ? -1 : 1;
    if (texHeight != o->texHeight) return texHeight < o->texHeight ? -1 : 1;

    return 0;
}

SiAmMergeNode::SiAmMergeNode() : m_geometry(QSGGeometry::defaultAttributes_TexturedPoint2D(), 4)
{
    setGeometry(&m_geometry);
    setMaterial(&m_material);
    setFlag(QSGNode::UsePreprocess);
}

SiAmMergeNode::~SiAmMergeNode()
{
    delete m_lfTexture;
    delete m_sfTexture;
    delete m_lxTexture;
    delete m_sxTexture;
}

void
SiAmMergeNode::setLongFrameTexture(QSGTexture *texture)
{
    if (m_lfTexture == texture) return;

    delete m_lfTexture;
    m_lfTexture = texture;
}

void
SiAmMergeNode::setShortFrameTexture(QSGTexture *texture)
{
    if (m_sfTexture == texture) return;

    delete m_sfTexture;
    m_sfTexture = texture;
}

void
SiAmMergeNode::setLongXrayTexture(QSGTexture *texture)
{
    if (m_lxTexture == texture) return;

    delete m_lxTexture;
    m_lxTexture = texture;
}

void
SiAmMergeNode::setShortXrayTexture(QSGTexture *texture)
{
    if (m_sxTexture == texture) return;

    delete m_sxTexture;
    m_sxTexture = texture;
}

void
SiAmMergeNode::updateGeometry(const QRectF &target, const QRectF &source)
{
    m_target = target;
    m_source = source;

    // The result of the shader chain only contains the visible part
    QSGGeometry::updateTexturedRectGeometry(&m_geometry, target, m_effects ? QRectF(0, 0, 1, 1) : source);
    markDirty(QSGNode::DirtyGeometry);
}

void
SiAmMergeNode::updateEffects(QQuickWindow *window, const shaderlib::Settings &settings, QSize size)
{
    m_window = window;
    m_settings = settings;
    m_size = size;

    // There is no graphics context if Qt draws in software
    const bool enable = settings.active() && window && window->rhi();

    if (enable && !m_effects) {

        m_effects = std::make_unique<Effects>();
        updateGeometry(m_target, m_source);

    } else if (!enable && m_effects) {

        showPicture();
    }
    m_render = enable;
}

void
SiAmMergeNode::showPicture()
{
    setMaterial(&m_material);
    m_effectMaterial.setTexture(nullptr);
    m_effects.reset();
    m_render = false;

    updateGeometry(m_target, m_source);
    markDirty(QSGNode::DirtyMaterial);
}

void
SiAmMergeNode::preprocess()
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
SiAmMergeNode::renderEffects()
{
    auto *rhi = m_window->rhi();
    if (!rhi) return nullptr;

    // Get the command buffer of the current frame
    auto *cb = static_cast<QRhiCommandBuffer *>(
        m_window->rendererInterface()->getResource(m_window, QSGRendererInterface::RhiRedirectCommandBuffer));
    if (!cb && m_window->swapChain()) cb = m_window->swapChain()->currentFrameCommandBuffer();
    if (!cb) return nullptr;

    // Upload the textures. The scene graph only does this for textures it draws.
    QSGTexture *textures[] = {
        m_material.longFrame, m_material.shortFrame, m_material.longXray, m_material.shortXray
    };
    auto *updates = rhi->nextResourceUpdateBatch();
    for (auto *texture : textures) if (texture) texture->commitTextureOperations(rhi, updates);
    cb->resourceUpdate(updates);

    std::vector<shaderlib::Input> inputs;
    for (int i = 0; i < 4; i++) {

        // Same filters as in SiAmMergeShader
        const auto filter = i < 2 ? shaderlib::Filter::Linear : shaderlib::Filter::Nearest;
        inputs.push_back({ textures[i] ? textures[i]->rhiTexture() : nullptr, filter });
    }

    // Same layout as the uniform block in merge.frag
    const struct {

        float matrix[16];
        float opacity;
        float longFrameScale, shortFrameScale;
        float texHeight;
        float xrayOverlay, xrayFgWeight, xrayBgWeight;

    } uniforms {

        { }, 1.0f,
        m_material.longFrameScale, m_material.shortFrameScale,
        m_material.texHeight,
        m_material.xrayOverlay, m_material.xrayFgWeight, m_material.xrayBgWeight
    };
    static_assert(sizeof(uniforms) == uniformSize);

    // Merge both fields into a picture of twice the height
    const auto fieldSize = m_material.longFrame ? m_material.longFrame->textureSize() : QSize();
    shaderlib::ensureTexture(rhi, m_effects->merged, QSize(fieldSize.width(), 2 * fieldSize.height()));

    const shaderlib::Context context { rhi, cb, float(m_window->effectiveDevicePixelRatio()) };
    auto *merged = m_effects->merged.get();
    m_effects->merge.beginFrame();
    if (!m_effects->merge.run(context, inputs, { merged }, uniforms)) return nullptr;

    return m_effects->chain.run(context, m_settings, merged, m_source, m_size);
}
