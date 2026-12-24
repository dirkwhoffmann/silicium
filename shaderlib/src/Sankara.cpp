// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Sankara.h"

#include <QImage>
#include <cmath>

namespace shaderlib {

//
// Settings
//

using Items = std::vector<std::pair<std::string, int>>;
using Condition = std::function<bool(const Settings &)>;

static Setting
slider(const char *key, const char *title, float min, float max, float step, float fallback,
       Condition available = {})
{
    return { .key = key, .title = title, .min = min, .max = max, .step = step, .fallback = fallback,
             .available = std::move(available) };
}

static Setting
menu(const char *key, const char *title, float fallback, Items items)
{
    return { .key = key, .title = title, .fallback = fallback, .items = std::move(items) };
}

static Setting
toggle(const char *key, const char *title, float fallback)
{
    return menu(key, title, fallback, { { "Off", 0 }, { "On", 1 } });
}

SettingGroups
Sankara::settings()
{
    // Checks whether a scanline is tall enough to use a certain weight
    auto usesLine = [](int nr) {
        return [nr](const Settings &settings) { return settings.getInt("SANKARA.SCANLINE_DISTANCE") >= nr; };
    };

    return {

        {
            .title = "General",
            .enableKey = "",
            .settings = {

                menu("SANKARA.PAL", "Video Standard", 0,
                     { { "PAL", 1 }, { "NTSC", 0 } }),
                slider("SANKARA.GAMMA_INPUT", "Gamma Input", 0.1f, 5, 0.1f, 2.2f),
                slider("SANKARA.GAMMA_OUTPUT", "Gamma Output", 0.1f, 5, 0.1f, 2.2f),
                slider("SANKARA.BRIGHT_BOOST", "Brightness Boost", 0, 2, 0.01f, 1),
                slider("SANKARA.TEX_SCALE", "Internal Upscaling", 1, 2, 0.125f, 2),
                menu("SANKARA.RESAMPLE_FILTER", "Resampler", 0,
                     { { "Bilinear", 0 }, { "Lanczos", 1 } }),
                menu("SANKARA.BLUR_FILTER", "Blur Filter", 0,
                     { { "Box", 0 }, { "Tent", 1 }, { "Gauss", 2 } })
            }
        },
        {
            .title = "Composite Video Effects",
            .enableKey = "SANKARA.CV_ENABLE",
            .settings = {

                toggle("SANKARA.CV_ENABLE", "Enable", 0),
                slider("SANKARA.CV_BRIGHTNESS", "Brightness", -0.5f, 0.5f, 0.01f, 0),
                slider("SANKARA.CV_CONTRAST", "Contrast", 0.5f, 1.5f, 0.01f, 1),
                slider("SANKARA.CV_SATURATION", "Saturation", 0.5f, 1.5f, 0.01f, 1),
                slider("SANKARA.CV_TINT", "Tint", -3.14f, 3.14f, 0.01f, 0),
                slider("SANKARA.CV_CHROMA_BOOST", "Chroma Boost", 0, 32, 1, 8),
                slider("SANKARA.CV_CHROMA_BLUR", "Chroma Blur", 1, 32, 1, 24)
            }
        },
        {
            .title = "Scanlines",
            .enableKey = "SANKARA.SCANLINES_ENABLE",
            .settings = {

                toggle("SANKARA.SCANLINES_ENABLE", "Enable", 1),
                slider("SANKARA.SCANLINE_DISTANCE", "Scanline Distance", 1, 8, 1, 6),
                slider("SANKARA.SCANLINE_BLUR", "Scanline Blur", 0, 4, 0.01f, 1.5f),
                slider("SANKARA.SCANLINE_BLOOM", "Scanline Bloom", 0, 1, 0.01f, 1),
                slider("SANKARA.SCANLINE_GAIN", "Scanline Gain", 0, 1, 0.01f, 0.5f),
                slider("SANKARA.SCANLINE_LOSS", "Scanline Loss", -1, 0, 0.01f, -0.5f),
                slider("SANKARA.SCANLINE_WEIGHT1", "Scanline Weight 1", 0, 1, 0.01f, 0.2f, usesLine(1)),
                slider("SANKARA.SCANLINE_WEIGHT2", "Scanline Weight 2", 0, 1, 0.01f, 0.36f, usesLine(2)),
                slider("SANKARA.SCANLINE_WEIGHT3", "Scanline Weight 3", 0, 1, 0.01f, 0.6f, usesLine(3)),
                slider("SANKARA.SCANLINE_WEIGHT4", "Scanline Weight 4", 0, 1, 0.01f, 0.68f, usesLine(4)),
                slider("SANKARA.SCANLINE_WEIGHT5", "Scanline Weight 5", 0.1f, 1, 0.01f, 0.75f, usesLine(5)),
                slider("SANKARA.SCANLINE_WEIGHT6", "Scanline Weight 6", 0.1f, 1, 0.01f, 0.8f, usesLine(6)),
                slider("SANKARA.SCANLINE_WEIGHT7", "Scanline Weight 7", 0.1f, 1, 0.01f, 1, usesLine(7)),
                slider("SANKARA.SCANLINE_WEIGHT8", "Scanline Weight 8", 0.1f, 1, 0.01f, 1, usesLine(8))
            }
        },
        {
            .title = "Blooming",
            .enableKey = "SANKARA.BLOOM_ENABLE",
            .settings = {

                toggle("SANKARA.BLOOM_ENABLE", "Enable", 0),
                slider("SANKARA.BLOOM_THRESHOLD", "Bloom Threshold", 0, 1, 0.01f, 0),
                slider("SANKARA.BLOOM_INTENSITY", "Bloom Intensity", 0.1f, 2, 0.01f, 1),
                slider("SANKARA.BLOOM_RADIUS_X", "Bloom Radius X", 0, 31, 1, 5),
                slider("SANKARA.BLOOM_RADIUS_Y", "Bloom Radius Y", 0, 31, 1, 3)
            }
        },
        {
            .title = "Dot Mask",
            .enableKey = "SANKARA.DOTMASK_ENABLE",
            .settings = {

                toggle("SANKARA.DOTMASK_ENABLE", "Enable", 1),
                menu("SANKARA.DOTMASK_TYPE", "Dotmask Type", 0,
                     { { "Aperture Grille", 0 }, { "Slot Mask", 1 }, { "Shadow Mask", 2 } }),
                menu("SANKARA.DOTMASK_COLOR", "Dotmask Color", 0,
                     { { "GM", 0 }, { "RGB", 1 } }),
                slider("SANKARA.DOTMASK_SIZE", "Dotmask Size", 1, 16, 1, 5),
                slider("SANKARA.DOTMASK_SATURATION", "Dotmask Saturation", 0, 1, 0.01f, 0.5f),
                slider("SANKARA.DOTMASK_BRIGHTNESS", "Dotmask Brightness", 0, 1, 0.01f, 0.5f),
                slider("SANKARA.DOTMASK_BLUR", "Dotmask Blur", 0, 4, 0.01f, 0),
                slider("SANKARA.DOTMASK_GAIN", "Dotmask Gain", 0, 1, 0.01f, 1),
                slider("SANKARA.DOTMASK_LOSS", "Dotmask Loss", -1, 0, 0.01f, -0.5f)
            }
        },
        {
            .title = "Shader Debugger",
            .enableKey = "SANKARA.DEBUG_ENABLE",
            .settings = {

                toggle("SANKARA.DEBUG_ENABLE", "Enable", 0),
                menu("SANKARA.DEBUG_TEXTURE", "Texture", 0,
                     { { "Final", 0 }, { "Ycc", 1 }, { "Ycc (Luma)", 2 },
                       { "Ycc (Chroma 1)", 3 }, { "Ycc (Chroma 2)", 4 }, { "Bright Pass", 5 },
                       { "Bloom (Luma)", 6 }, { "Filtered (Chroma 1)", 7 }, { "Filtered (Chroma 2)", 8 },
                       { "Dotmask", 9 } }),
                slider("SANKARA.DEBUG_MIPMAP", "Mipmap level", 0, 4, 0.01f, 0)
            }
        }
    };
}


//
// Dot mask patterns
//

// Returns a small picture with one pixel for each cell of the pattern
static QImage
dotMaskPattern(int type, int color, float saturation, float brightness)
{
    // Aperture grille, slot mask, and shadow mask. The first pattern of each type
    // is made of magenta and green, the second one of red, green, and blue.
    static const std::vector<std::string> patterns[3][2] = {

        { { "MG.",
            "MG." },

          { "RGB.",
            "RGB.",
            "RGB.",
            "RGB." } },

        { { "MG.MG.",
            "MG....",
            "MG.MG.",
            "...MG." },

          { "RGB.RGB.",
            "RGB.RGB.",
            "RGB.....",
            "RGB.RGB.",
            "RGB.RGB.",
            "....RGB." } },

        { { "MG.",
            "MG.",
            "...",
            ".MG",
            ".MG",
            "...",
            "G.M",
            "G.M",
            "..." },

          { "RGB.",
            "RGB.",
            "RGB.",
            "....",
            "B.RG",
            "B.RG",
            "B.RG",
            "...." } }
    };

    // The primary colors get brighter if the saturation is reduced
    const int on = 255, off = int(255 * (1 - saturation)), gap = int(255 * brightness);

    const auto &rows = patterns[type][color];
    QImage result(int(rows[0].size()), int(rows.size()), QImage::Format_RGBA8888);

    for (int y = 0; y < result.height(); y++) {
        for (int x = 0; x < result.width(); x++) {

            QColor cell(gap, gap, gap);
            switch (rows[size_t(y)][size_t(x)]) {

                case 'R': cell = QColor(on, off, off); break;
                case 'G': cell = QColor(off, on, off); break;
                case 'B': cell = QColor(off, off, on); break;
                case 'M': cell = QColor(on, off, on); break;
                default: break;
            }
            result.setPixelColor(x, y, cell);
        }
    }
    return result;
}

bool
Sankara::updateDotMask(const Context &context, const Settings &settings, QSize size)
{
    const DotMaskKey key {

        .type = settings.getInt("SANKARA.DOTMASK_TYPE"),
        .color = settings.getInt("SANKARA.DOTMASK_COLOR"),
        .cellSize = settings.getInt("SANKARA.DOTMASK_SIZE"),
        .saturation = settings.get("SANKARA.DOTMASK_SATURATION"),
        .brightness = settings.get("SANKARA.DOTMASK_BRIGHTNESS"),

        // The mipmaps are only needed to blur the mask
        .mipmaps = settings.get("SANKARA.DOTMASK_BLUR") > 0 || settings.get("SANKARA.DEBUG_MIPMAP") > 0
    };

    const bool created = ensureTexture(context.rhi, dotMask, size, QRhiTexture::RGBA8, key.mipmaps);
    if (!dotMask) return false;
    if (!created && key == dotMaskKey) return true;

    // Upload the pattern
    const auto image = dotMaskPattern(key.type, key.color, key.saturation, key.brightness);
    Resource<QRhiTexture> pattern(context.rhi->newTexture(QRhiTexture::RGBA8, image.size()));
    if (!pattern->create()) return false;

    auto *updates = context.rhi->nextResourceUpdateBatch();
    updates->uploadTexture(pattern.get(), image);
    context.cb->resourceUpdate(updates);

    // Repeat it
    const struct {

        qint32 outSize[2];
        qint32 cellSize;

    } uniforms { { dotMask->pixelSize().width(), dotMask->pixelSize().height() }, key.cellSize };

    if (!dotMaskPass.run(context, { { pattern.get(), Filter::Linear } }, { dotMask.get() }, uniforms)) return false;
    if (key.mipmaps && !pyramid.run(context, dotMask.get())) return false;

    dotMaskKey = key;
    return true;
}


//
// Running the shader
//

void
Sankara::beginFrame()
{
    for (auto *pass : { &splitPass, &compositePass, &dotMaskPass, &crtPass, &debugPass }) pass->beginFrame();

    blur.beginFrame();
    dilation.beginFrame();
    pyramid.beginFrame();
    resampler.beginFrame();
}

bool
Sankara::run(const Context &context, const Settings &settings, QRhiTexture *input, QRhiTexture *output)
{
    if (!context.rhi || !context.cb || !input || !output) return false;

    auto *rhi = context.rhi;
    auto get = [&](const char *key) { return settings.get(std::string("SANKARA.") + key); };
    auto getInt = [&](const char *key) { return settings.getInt(std::string("SANKARA.") + key); };

    const auto size = input->pixelSize();
    const auto scale = get("TEX_SCALE");
    const QSize crtSize(int(float(output->pixelSize().width()) * scale),
                        int(float(output->pixelSize().height()) * scale));

    const bool composite = getInt("CV_ENABLE");
    const bool scanlines = getInt("SCANLINES_ENABLE");
    const bool blooming = getInt("BLOOM_ENABLE");
    const bool masking = getInt("DOTMASK_ENABLE");
    const bool debugging = getInt("DEBUG_ENABLE");
    const auto blurType = Blur::Type(getInt("BLUR_FILTER"));

    ensureTexture(rhi, split, size);
    ensureTexture(rhi, ycc, size, QRhiTexture::RGBA8, true);
    ensureTexture(rhi, bright, size);
    ensureTexture(rhi, crt, crtSize);

    //
    // Pass 1: Convert the picture into YUV/YIQ space
    //

    const struct {

        qint32 pal;
        float gammaInput;
        float bloomThreshold;
        float bloomIntensity;

    } splitUniforms {

        getInt("PAL"),
        get("GAMMA_INPUT"),
        std::min(get("BLOOM_THRESHOLD"), 0.999f),
        get("BLOOM_INTENSITY")
    };

    // Without composite effects, the result is already final
    auto *splitTarget = composite ? split.get() : ycc.get();
    if (!splitPass.run(context, { { input, Filter::Nearest } }, { splitTarget, bright.get() }, splitUniforms)) return false;

    //
    // Pass 2: Emulate composite effects
    //

    if (composite) {

        auto *chroma = split.get();

        // Dilate the two chroma channels (this also affects the luma channel, which isn't used)
        if (const int boost = getInt("CV_CHROMA_BOOST"); boost > 0) {

            ensureTexture(rhi, dilated, size);
            if (!dilation.run(context, QSize(boost, 3), chroma, dilated.get())) return false;
            chroma = dilated.get();
        }

        // Blur the two chroma channels
        ensureTexture(rhi, blurred, size);
        if (!blur.run(context, blurType, QSize(getInt("CV_CHROMA_BLUR"), 3), chroma, blurred.get())) return false;

        const struct {

            float brightness;
            float contrast;
            float saturation;
            float tint;

        } uniforms { get("CV_BRIGHTNESS"), get("CV_CONTRAST"), get("CV_SATURATION"), get("CV_TINT") };

        // Recombine the channels
        if (!compositePass.run(context,
                               { { split.get(), Filter::Nearest }, { blurred.get(), Filter::Nearest } },
                               { ycc.get() }, uniforms)) return false;
    }

    // The scanline effect uses the mipmaps to blur the picture
    if ((scanlines || debugging) && !pyramid.run(context, ycc.get())) return false;

    //
    // Pass 3: Create the bloom texture
    //

    if (blooming) {

        ensureTexture(rhi, bloom, size);
        const QSize radius(getInt("BLOOM_RADIUS_X"), getInt("BLOOM_RADIUS_Y"));
        if (!blur.run(context, blurType, radius, bright.get(), bloom.get())) return false;
    }

    //
    // Pass 4: Emulate CRT effects
    //

    if (masking && !updateDotMask(context, settings, crt->pixelSize())) return false;

    const float maxLevel = float(Pyramid::maxLevel);
    const struct {

        float weights[8];
        qint32 pal;
        float gammaOutput;
        float brightBoost;
        float outHeight;
        qint32 scanlines;
        qint32 scanlineDistance;
        float scanlineBlur;
        float scanlineBloom;
        float scanlineGain;
        float scanlineLoss;
        qint32 bloom;
        qint32 dotmask;
        float dotmaskBlur;
        float dotmaskGain;
        float dotmaskLoss;

    } crtUniforms {

        { get("SCANLINE_WEIGHT1"), get("SCANLINE_WEIGHT2"), get("SCANLINE_WEIGHT3"), get("SCANLINE_WEIGHT4"),
          get("SCANLINE_WEIGHT5"), get("SCANLINE_WEIGHT6"), get("SCANLINE_WEIGHT7"), get("SCANLINE_WEIGHT8") },
        getInt("PAL"),
        get("GAMMA_OUTPUT"),
        get("BRIGHT_BOOST"),
        float(crt->pixelSize().height()),
        scanlines,
        getInt("SCANLINE_DISTANCE"),
        std::min(get("SCANLINE_BLUR"), maxLevel),
        get("SCANLINE_BLOOM"),
        get("SCANLINE_GAIN"),
        get("SCANLINE_LOSS"),
        blooming,
        masking,
        std::min(get("DOTMASK_BLUR"), maxLevel),
        get("DOTMASK_GAIN"),
        get("DOTMASK_LOSS")
    };

    // Unused textures are replaced by an arbitrary one
    if (!crtPass.run(context,
                     { { ycc.get(), Filter::Mipmap },
                       { blooming ? bloom.get() : bright.get(), Filter::Linear },
                       { masking ? dotMask.get() : bright.get(), masking && dotMaskKey.mipmaps ? Filter::Mipmap : Filter::Linear } },
                     { crt.get() }, crtUniforms)) return false;

    //
    // Pass 5: Scale the picture to its final size, or show an intermediate texture
    //

    if (debugging) return debug(context, settings, output);

    return resampler.run(context, Resampler::Type(getInt("RESAMPLE_FILTER")), crt.get(), output);
}

bool
Sankara::debug(const Context &context, const Settings &settings, QRhiTexture *output)
{
    enum { AsIs = 0, Ycc = 1, Channel1 = 2, Channel2 = 3, Channel3 = 4 };

    const bool composite = settings.getBool("SANKARA.CV_ENABLE");
    const bool blooming = settings.getBool("SANKARA.BLOOM_ENABLE");
    const bool masking = settings.getBool("SANKARA.DOTMASK_ENABLE");
    const float level = std::min(settings.get("SANKARA.DEBUG_MIPMAP"), float(Pyramid::maxLevel));

    // Before and after applying the composite effects
    auto *before = composite ? split.get() : ycc.get();
    auto *after = composite ? blurred.get() : ycc.get();

    QRhiTexture *texture = nullptr;
    struct { qint32 mode; qint32 pal; float level; } uniforms { AsIs, settings.getInt("SANKARA.PAL"), 0.0f };

    switch (settings.getInt("SANKARA.DEBUG_TEXTURE")) {

        case 0: texture = crt.get(); break;
        case 1: texture = ycc.get(); uniforms.mode = Ycc; uniforms.level = level; break;
        case 2: texture = before; uniforms.mode = Channel1; break;
        case 3: texture = before; uniforms.mode = Channel2; break;
        case 4: texture = before; uniforms.mode = Channel3; break;
        case 5: texture = bright.get(); uniforms.mode = Channel1; break;
        case 6: texture = blooming ? bloom.get() : nullptr; uniforms.mode = Channel1; break;
        case 7: texture = after; uniforms.mode = Channel2; break;
        case 8: texture = after; uniforms.mode = Channel3; break;
        case 9: texture = masking ? dotMask.get() : nullptr; uniforms.level = level; break;
        default: break;
    }

    // Show the picture if the selected texture isn't in use
    if (!texture) { texture = crt.get(); uniforms.level = 0.0f; uniforms.mode = AsIs; }

    const bool mipmaps = texture->flags().testFlag(QRhiTexture::MipMapped);
    return debugPass.run(context, { { texture, mipmaps ? Filter::Mipmap : Filter::Linear } }, { output }, uniforms);
}

}
