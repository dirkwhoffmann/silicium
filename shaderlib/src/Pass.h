// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include <QSize>
#include <QString>
#include <rhi/qrhi.h>
#include <map>
#include <memory>
#include <vector>

namespace shaderlib {

/* Releases a graphics resource. If a frame is being recorded, it may still refer
 * to the resource. In this case, QRhi defers the deletion to the end of the frame.
 */
struct ResourceDeleter {
    void operator()(QRhiResource *resource) const { resource->deleteLater(); }
};
template <class T> using Resource = std::unique_ptr<T, ResourceDeleter>;

// What is needed to record drawing commands
struct Context {

    QRhi *rhi = nullptr;
    QRhiCommandBuffer *cb = nullptr;

    // Number of output pixels per point (2 on most high-resolution displays)
    float pixelRatio = 1.0f;
};

enum class Filter { Nearest, Linear, Mipmap };

struct Input {

    QRhiTexture *texture = nullptr;
    Filter filter = Filter::Linear;
};

/* Makes sure that a texture of the given size and format exists. Returns true if
 * it had to be created. The size is limited to what the GPU supports. Textures
 * can be drawn into, sampled, and copied.
 */
bool ensureTexture(QRhi *rhi, Resource<QRhiTexture> &texture, QSize size,
                   QRhiTexture::Format format = QRhiTexture::RGBA8, bool mipmaps = false);

/* Draws into one or more textures with a fragment shader.
 *
 * Shaders follow these conventions:
 *
 *   - Input 0 is a vec2 with the normalized coordinates of the pixel. The first
 *     row of a texture is at 0, independent of the graphics backend. For the
 *     same reason, gl_FragCoord must not be used.
 *   - Binding 0 is the uniform block, if there is one.
 *   - The input textures are bound to binding 1, 2, and so on.
 *
 * A pass can be run multiple times in a frame. beginFrame() must be called once
 * before that.
 */
class Pass {

    // Everything that belongs to a single run within a frame
    struct Slot {

        Resource<QRhiBuffer> uniforms;
        Resource<QRhiShaderResourceBindings> bindings;
        std::vector<Input> inputs;

        Resource<QRhiTextureRenderTarget> target;
        Resource<QRhiRenderPassDescriptor> descriptor;
        std::vector<QRhiTexture *> outputs;
    };

    // Resource path of the fragment shader
    QString path;

    // The graphics context all resources have been created with
    QRhi *rhi = nullptr;

    Resource<QRhiBuffer> vertices;
    std::map<Filter, Resource<QRhiSampler>> samplers;

    std::vector<std::unique_ptr<Slot>> slots_;
    size_t used = 0;

    // The pipelines for all combinations of output formats
    std::map<std::vector<QRhiTexture::Format>, Resource<QRhiGraphicsPipeline>> pipelines;

  public:

    // Takes the path of a compiled shader (e.g. :/shaderlib/copy.frag.qsb)
    explicit Pass(QString path) : path(std::move(path)) { }

    void beginFrame() { used = 0; }

    // Records the drawing commands. Returns false if something went wrong.
    bool run(const Context &context,
             const std::vector<Input> &inputs,
             const std::vector<QRhiTexture *> &outputs,
             const void *uniforms = nullptr, size_t size = 0);

    template <class U> bool run(const Context &context,
                                const std::vector<Input> &inputs,
                                const std::vector<QRhiTexture *> &outputs,
                                const U &uniforms) {
        return run(context, inputs, outputs, &uniforms, sizeof(U));
    }

  private:

    void release();
    QRhiSampler *sampler(Filter filter);
    QRhiGraphicsPipeline *pipeline(const Slot &slot);
};

}
