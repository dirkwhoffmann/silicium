// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Pass.h"

#include <QFile>
#include <QLoggingCategory>
#include <algorithm>

Q_LOGGING_CATEGORY(shaderLog, "shaderlib")

namespace shaderlib {

bool
ensureTexture(QRhi *rhi, Resource<QRhiTexture> &texture, QSize size,
              QRhiTexture::Format format, bool mipmaps)
{
    const int max = rhi->resourceLimit(QRhi::TextureSizeMax);
    size = size.expandedTo(QSize(1, 1)).boundedTo(QSize(max, max));

    if (texture && texture->pixelSize() == size && texture->format() == format
        && texture->flags().testFlag(QRhiTexture::MipMapped) == mipmaps) return false;

    QRhiTexture::Flags flags = QRhiTexture::RenderTarget | QRhiTexture::UsedAsTransferSource;
    if (mipmaps) flags |= QRhiTexture::MipMapped | QRhiTexture::UsedWithGenerateMips;

    Resource<QRhiTexture> created(rhi->newTexture(format, size, 1, flags));
    if (!created->create()) {

        qCWarning(shaderLog) << "Failed to create a texture of size" << size;
        texture.reset();
        return false;
    }
    texture = std::move(created);
    return true;
}

static QShader
loadShader(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {

        qCWarning(shaderLog) << "Shader not found:" << path;
        return {};
    }
    return QShader::fromSerialized(file.readAll());
}

void
Pass::release()
{
    pipelines.clear();
    slots_.clear();
    samplers.clear();
    vertices.reset();
    used = 0;
}

QRhiSampler *
Pass::sampler(Filter filter)
{
    auto &result = samplers[filter];

    if (!result) {

        const auto minMag = filter == Filter::Nearest ? QRhiSampler::Nearest : QRhiSampler::Linear;
        const auto mipmap = filter == Filter::Mipmap ? QRhiSampler::Linear : QRhiSampler::None;

        result.reset(rhi->newSampler(minMag, minMag, mipmap,
                                     QRhiSampler::ClampToEdge, QRhiSampler::ClampToEdge));
        if (!result->create()) result.reset();
    }
    return result.get();
}

QRhiGraphicsPipeline *
Pass::pipeline(const Slot &slot)
{
    std::vector<QRhiTexture::Format> formats;
    for (auto *output : slot.outputs) formats.push_back(output->format());

    auto &result = pipelines[formats];

    if (!result) {

        const auto vertex = loadShader(QStringLiteral(":/shaderlib/quad.vert.qsb"));
        const auto fragment = loadShader(path);
        if (!vertex.isValid() || !fragment.isValid()) return nullptr;

        QRhiVertexInputLayout layout;
        layout.setBindings({ { 4 * sizeof(float) } });
        layout.setAttributes({ { 0, 0, QRhiVertexInputAttribute::Float2, 0 },
                               { 0, 1, QRhiVertexInputAttribute::Float2, 2 * sizeof(float) } });

        const std::vector<QRhiGraphicsPipeline::TargetBlend> blends(formats.size());

        result.reset(rhi->newGraphicsPipeline());
        result->setTopology(QRhiGraphicsPipeline::TriangleStrip);
        result->setShaderStages({ { QRhiShaderStage::Vertex, vertex },
                                  { QRhiShaderStage::Fragment, fragment } });
        result->setVertexInputLayout(layout);
        result->setTargetBlends(blends.begin(), blends.end());
        result->setShaderResourceBindings(slot.bindings.get());
        result->setRenderPassDescriptor(slot.descriptor.get());

        if (!result->create()) {

            qCWarning(shaderLog) << "Failed to create the pipeline of" << path;
            result.reset();
        }
    }
    return result.get();
}

bool
Pass::run(const Context &context,
          const std::vector<Input> &inputs,
          const std::vector<QRhiTexture *> &outputs,
          const void *uniforms, size_t size)
{
    if (!context.rhi || !context.cb || outputs.empty()) return false;

    // Check for missing textures
    for (auto &input : inputs) if (!input.texture) return false;
    for (auto *output : outputs) if (!output) return false;

    if (rhi != context.rhi) { release(); rhi = context.rhi; }

    auto *updates = rhi->nextResourceUpdateBatch();
    auto fail = [&]() { updates->release(); return false; };

    if (!vertices) {

        /* A rectangle that covers the output (x, y, u, v). The graphics backends
         * don't agree on where the first row of a texture is drawn.
         */
        const bool flip = rhi->isYUpInNDC() != rhi->isYUpInFramebuffer();
        const float top = flip ? 0.0f : 1.0f, bottom = 1.0f - top;
        const float data[] = {
            -1, -1, 0, bottom,   -1, 1, 0, top,   1, -1, 1, bottom,   1, 1, 1, top
        };

        vertices.reset(rhi->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(data)));
        if (!vertices->create()) { vertices.reset(); return fail(); }
        updates->uploadStaticBuffer(vertices.get(), data);
    }

    // Every run in a frame needs its own resources
    if (used == slots_.size()) slots_.push_back(std::make_unique<Slot>());
    auto &slot = *slots_[used++];

    // Pass in the uniforms. The size of a block is a multiple of 16 bytes.
    bool rebind = !slot.bindings;
    if (size) {

        const auto rounded = quint32((size + 15) & ~size_t(15));

        if (!slot.uniforms || slot.uniforms->size() != rounded) {

            slot.uniforms.reset(rhi->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, rounded));
            if (!slot.uniforms->create()) { slot.uniforms.reset(); return fail(); }
            rebind = true;
        }
        updates->updateDynamicBuffer(slot.uniforms.get(), 0, quint32(size), uniforms);
    }

    // Bind the input textures
    auto same = [](const Input &a, const Input &b) { return a.texture == b.texture && a.filter == b.filter; };
    if (rebind || !std::equal(inputs.begin(), inputs.end(), slot.inputs.begin(), slot.inputs.end(), same)) {

        const auto stage = QRhiShaderResourceBinding::FragmentStage;
        std::vector<QRhiShaderResourceBinding> bindings;

        if (size) bindings.push_back(QRhiShaderResourceBinding::uniformBuffer(0, stage, slot.uniforms.get()));
        for (size_t i = 0; i < inputs.size(); i++) {

            auto *smp = sampler(inputs[i].filter);
            if (!smp) return fail();
            bindings.push_back(QRhiShaderResourceBinding::sampledTexture(int(i) + 1, stage, inputs[i].texture, smp));
        }

        slot.bindings.reset(rhi->newShaderResourceBindings());
        slot.bindings->setBindings(bindings.begin(), bindings.end());
        if (!slot.bindings->create()) { slot.bindings.reset(); return fail(); }
        slot.inputs = inputs;
    }

    // Set up the output textures
    if (!slot.target || slot.outputs != outputs) {

        std::vector<QRhiColorAttachment> attachments;
        for (auto *output : outputs) attachments.emplace_back(output);

        QRhiTextureRenderTargetDescription description;
        description.setColorAttachments(attachments.begin(), attachments.end());

        slot.target.reset(rhi->newTextureRenderTarget(description));
        slot.descriptor.reset(slot.target->newCompatibleRenderPassDescriptor());
        slot.target->setRenderPassDescriptor(slot.descriptor.get());
        if (!slot.target->create()) { slot.target.reset(); return fail(); }
        slot.outputs = outputs;
    }

    auto *state = pipeline(slot);
    if (!state) return fail();

    // Draw
    const auto area = outputs.front()->pixelSize();
    const QRhiCommandBuffer::VertexInput input(vertices.get(), 0);

    context.cb->beginPass(slot.target.get(), Qt::black, { 1.0f, 0 }, updates);
    context.cb->setGraphicsPipeline(state);
    context.cb->setViewport({ 0, 0, float(area.width()), float(area.height()) });
    context.cb->setShaderResources(slot.bindings.get());
    context.cb->setVertexInput(0, 1, &input);
    context.cb->draw(4);
    context.cb->endPass();

    return true;
}

}
