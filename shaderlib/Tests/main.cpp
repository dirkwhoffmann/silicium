// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* Tests shaderlib without opening a window:
 *
 *     cmake --build <build folder> --target shaderlibtest
 *     QT_QPA_PLATFORM=offscreen <build folder>/shaderlib/shaderlibtest
 */

#include "ShaderChain.h"
#include "ShaderLibrary.h"

#include <QGuiApplication>
#include <QImage>
#include <cmath>
#include <cstdio>

#if QT_CONFIG(opengl)
#include <QOffscreenSurface>
#endif

using namespace shaderlib;

static int failures = 0;

#define EXPECT(x) \
    do { if (!(x)) { failures++; printf("%s:%d: FAILED: %s\n", __FILE__, __LINE__, #x); } } while (0)

static std::unique_ptr<QRhi>
createRhi()
{
    #if QT_CONFIG(metal) || defined(Q_OS_MACOS)
    QRhiMetalInitParams params;
    return std::unique_ptr<QRhi>(QRhi::create(QRhi::Metal, &params));
    #elif defined(Q_OS_WIN)
    QRhiD3D11InitParams params;
    return std::unique_ptr<QRhi>(QRhi::create(QRhi::D3D11, &params));
    #elif QT_CONFIG(opengl)
    static std::unique_ptr<QOffscreenSurface> surface(QRhiGles2InitParams::newFallbackSurface());
    QRhiGles2InitParams params;
    params.fallbackSurface = surface.get();
    return std::unique_ptr<QRhi>(QRhi::create(QRhi::OpenGLES2, &params));
    #else
    return nullptr;
    #endif
}

struct Tester {

    std::unique_ptr<QRhi> rhi = createRhi();
    ShaderChain chain;

    // Runs a picture through the chain
    QImage run(const QImage &image, const Settings &settings, QSize size, QRectF rect = QRectF(0, 0, 1, 1))
    {
        const auto source = image.convertToFormat(QImage::Format_RGBA8888);

        Resource<QRhiTexture> texture(rhi->newTexture(QRhiTexture::RGBA8, source.size()));
        texture->create();

        QRhiCommandBuffer *cb = nullptr;
        rhi->beginOffscreenFrame(&cb);

        auto *updates = rhi->nextResourceUpdateBatch();
        updates->uploadTexture(texture.get(), source);
        cb->resourceUpdate(updates);

        QRhiReadbackResult result;
        auto *output = chain.run({ rhi.get(), cb }, settings, texture.get(), rect, size);
        if (output) {

            updates = rhi->nextResourceUpdateBatch();
            updates->readBackTexture({ output }, &result);
            cb->resourceUpdate(updates);
        }
        rhi->endOffscreenFrame();
        if (!output) return {};

        return QImage(reinterpret_cast<const uchar *>(result.data.constData()),
                      result.pixelSize.width(), result.pixelSize.height(),
                      result.pixelSize.width() * 4, QImage::Format_RGBA8888).copy();
    }
};

static QImage
pattern(int w, int h)
{
    QImage image(w, h, QImage::Format_RGBA8888);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            image.setPixelColor(x, y, QColor((x * 37 + y * 11) % 256, (x * 5 + y * 71) % 256, (x * y * 3) % 256));
        }
    }
    return image;
}

// Returns the largest difference between two pictures
static int
difference(const QImage &a, const QImage &b)
{
    if (a.size() != b.size() || a.isNull()) return 256;

    int result = 0;
    for (int y = 0; y < a.height(); y++) {
        for (int x = 0; x < a.width(); x++) {

            const auto p = a.pixelColor(x, y), q = b.pixelColor(x, y);
            result = std::max({ result, std::abs(p.red() - q.red()),
                                std::abs(p.green() - q.green()), std::abs(p.blue() - q.blue()) });
        }
    }
    return result;
}

static void
testSettings()
{
    Settings settings;

    // Defaults
    EXPECT(settings.shader() == "none");
    EXPECT(settings.get("RESAMPLE.X") == 1.0f);
    EXPECT(settings.get("DEBUG.Y") == 1.0f);
    EXPECT(settings.modified().empty());
    EXPECT(!settings.active());

    // Unknown names are ignored
    EXPECT(!settings.set("RESAMPLE.Z", 1));
    EXPECT(!settings.setShader("unknown"));
    EXPECT(settings == Settings());

    // Values are limited to what is allowed
    settings.set("RESAMPLE.X", 100);
    EXPECT(settings.get("RESAMPLE.X") == 4.0f);
    settings.set("RESAMPLE.X", 2.4f);
    EXPECT(settings.get("RESAMPLE.X") == 2.0f);
    settings.set("RESAMPLE.FILTER", 7);
    EXPECT(settings.get("RESAMPLE.FILTER") == 0.0f);
    settings.set("DEBUG.X", NAN);
    EXPECT(settings.get("DEBUG.X") == 0.5f);
    EXPECT(settings.active());

    // Only values that differ from the default are stored
    EXPECT(settings.modified().size() == 1);
    settings.set("RESAMPLE.X", 1);
    EXPECT(settings.modified().empty());

    // All keys are unique, and all defaults are valid
    std::map<std::string, int> keys;
    auto check = [&](const SettingGroup &group) {
        for (auto &s : group.settings) {
            EXPECT(keys[s.key]++ == 0);
            EXPECT(std::abs(s.sanitize(s.fallback) - s.fallback) < 1e-5f);
        }
        EXPECT(group.enableKey.empty() || ShaderLibrary::findSetting(group.enableKey));
    };
    check(ShaderLibrary::resamplerSettings());
    check(Debugger::settings());
    for (auto &entry : ShaderLibrary::shaders()) for (auto &group : entry.groups) check(group);
}

static void
testConversion()
{
    Settings settings;
    EXPECT(settings.pairs().empty());

    settings.set("RESAMPLE.X", 3);
    settings.set("DEBUG.AREA", 2);
    settings.set("DEBUG.X", 0.333f);

    // Pairs
    auto pairs = settings.pairs();
    EXPECT(pairs.size() == 3);
    EXPECT(pairs["RESAMPLE.X"] == "3");
    EXPECT(pairs["DEBUG.X"] == "0.333");
    EXPECT(Settings::fromPairs(pairs) == settings);

    // Unknown and malformed entries are ignored
    pairs["UNKNOWN"] = "1";
    pairs["SHADER"] = "unknown";
    pairs["RESAMPLE.Y"] = "2,5";
    EXPECT(Settings::fromPairs(pairs) == settings);

    // Files. The texture debugger is left out.
    auto look = settings;
    look.reset("DEBUG.AREA");
    look.reset("DEBUG.X");
    EXPECT(Settings::fromText(settings.text()) == look);
    EXPECT(Settings::fromText("SHADER = none # comment\r\n[X]\r\nresample.x = 3\r\n") == look);

    for (auto text : { "", "Hello", "RESAMPLE.X=3", "SHADER=unknown" }) {

        bool thrown = false;
        try { Settings::fromText(text); } catch (std::exception &) { thrown = true; }
        EXPECT(thrown);
    }
}

static void
testResampler(Tester &tester)
{
    const auto image = pattern(64, 48);

    for (int filter : { Resampler::Bilinear, Resampler::Lanczos }) {

        Settings settings;
        settings.set("RESAMPLE.FILTER", float(filter));

        // Nothing changes if the size remains the same
        EXPECT(difference(tester.run(image, settings, image.size()), image) <= 1);

        // Cut out a part without scaling it
        const auto part = tester.run(image, settings, QSize(16, 12), QRectF(0.25, 0.5, 0.25, 0.25));
        EXPECT(difference(part, image.copy(16, 24, 16, 12)) <= 1);

        // A plain color remains the same at all sizes
        QImage plain(64, 48, QImage::Format_RGBA8888);
        plain.fill(QColor(200, 100, 50));
        for (auto size : { QSize(7, 5), QSize(64, 5), QSize(300, 500), QSize(1, 1) }) {

            QImage expected(size, QImage::Format_RGBA8888);
            expected.fill(QColor(200, 100, 50));
            EXPECT(difference(tester.run(plain, settings, size), expected) <= 1);
        }
    }

    // The scale factors reduce the resolution, but not the size of the output
    QImage left(64, 48, QImage::Format_RGBA8888);
    for (int y = 0; y < 48; y++) for (int x = 0; x < 64; x++) {
        left.setPixelColor(x, y, x < 32 ? Qt::white : Qt::black);
    }
    Settings settings;
    settings.set("RESAMPLE.X", 4);
    const auto result = tester.run(left, settings, left.size());
    EXPECT(result.size() == left.size());
    EXPECT(result.pixelColor(0, 0).red() == 255);
    EXPECT(result.pixelColor(63, 47).red() == 0);
    EXPECT(result.pixelColor(31, 20).red() > 0 && result.pixelColor(31, 20).red() < 255);
}

static void
testDebugger(Tester &tester)
{
    /* Use a low resolution for the shader input, which is shown outside the
     * area, and compare with the picture without the debugger.
     */
    const auto image = pattern(64, 48);
    const QSize size(64, 48);

    Settings settings;
    settings.set("RESAMPLE.X", 4);
    settings.set("RESAMPLE.Y", 4);
    const auto effect = tester.run(image, settings, size);
    const auto original = tester.run(image, Settings(), QSize(16, 12)).scaled(size);

    settings.set("DEBUG.X", 0.25f);
    settings.set("DEBUG.Y", 0.5f);

    const QRect areas[] = { QRect(0, 0, 16, 24), QRect(48, 0, 16, 24), QRect(0, 24, 16, 24), QRect(48, 24, 16, 24) };

    for (int area = 1; area <= 4; area++) {
        for (int mode = 0; mode <= 5; mode++) {

            settings.set("DEBUG.AREA", float(area));
            settings.set("DEBUG.MODE", float(mode));
            const auto result = tester.run(image, settings, size);

            QImage expected = original;
            for (int y = 0; y < 48; y++) for (int x = 0; x < 64; x++) {

                if (!areas[area - 1].contains(x, y)) continue;

                const auto o = original.pixelColor(x, y), e = effect.pixelColor(x, y);
                const int r = std::abs(o.red() - e.red()), g = std::abs(o.green() - e.green()),
                          b = std::abs(o.blue() - e.blue());
                const int l = int(std::lround(0.299 * r + 0.587 * g + 0.114 * b));

                const QColor colors[] = { e, { r, g, b }, { r, r, r }, { g, g, g }, { b, b, b }, { l, l, l } };
                expected.setPixelColor(x, y, colors[mode]);
            }
            EXPECT(difference(result, expected) <= 2);
        }
    }
}

static void
testSankara(Tester &tester)
{
    const QSize size(320, 240);

    // Runs the shader with a few changed settings
    auto run = [&](const QImage &image, std::vector<std::pair<const char *, float>> values) {

        Settings settings;
        settings.setShader("sankara");
        for (auto &[key, value] : values) EXPECT(settings.set(std::string("SANKARA.") + key, value));
        return tester.run(image, settings, size);
    };

    QImage plain(64, 48, QImage::Format_RGBA8888);
    plain.fill(QColor(200, 100, 50));

    auto filled = [&](QColor color) {
        QImage result(size, QImage::Format_RGBA8888);
        result.fill(color);
        return result;
    };

    // Without any effects, only the color conversion remains
    for (float pal : { 0.0f, 1.0f }) {

        const auto result = run(plain, { { "SCANLINES_ENABLE", 0 }, { "DOTMASK_ENABLE", 0 }, { "PAL", pal } });
        EXPECT(difference(result, filled(QColor(200, 100, 50))) <= 6);
    }

    // All filters keep a plain color, including the pixels at the border
    for (float filter : { 0.0f, 1.0f, 2.0f }) {

        const auto result = run(plain, { { "SCANLINES_ENABLE", 0 }, { "DOTMASK_ENABLE", 0 }, { "PAL", 1 },
                                         { "CV_ENABLE", 1 }, { "BLUR_FILTER", filter } });
        EXPECT(difference(result, filled(QColor(200, 100, 50))) <= 6);
    }

    // Each effect changes the picture
    const auto image = pattern(64, 48);
    const auto standard = run(image, { });
    for (auto &values : std::vector<std::vector<std::pair<const char *, float>>> {
             { { "SCANLINES_ENABLE", 0 } }, { { "DOTMASK_ENABLE", 0 } }, { { "CV_ENABLE", 1 } },
             { { "BLOOM_ENABLE", 1 } }, { { "DOTMASK_TYPE", 1 } }, { { "DOTMASK_TYPE", 2 } },
             { { "DOTMASK_COLOR", 1 } }, { { "DOTMASK_BLUR", 2 } }, { { "RESAMPLE_FILTER", 1 } } }) {

        EXPECT(difference(run(image, values), standard) > 2);

        // The previous picture appears again (tests the dot mask cache)
        EXPECT(difference(run(image, { }), standard) == 0);
    }

    // The texture debugger works with and without the effects
    for (float texture = 0; texture < 10; texture++) {
        for (float enable : { 0.0f, 1.0f }) {

            const auto result = run(image, { { "DEBUG_ENABLE", 1 }, { "DEBUG_TEXTURE", texture }, { "DEBUG_MIPMAP", 4 },
                                             { "CV_ENABLE", enable }, { "BLOOM_ENABLE", enable }, { "DOTMASK_ENABLE", enable } });
            EXPECT(result.size() == size);
        }
    }

    // Restoring the defaults only affects the selected shader
    Settings settings;
    settings.setShader("sankara");
    settings.set("SANKARA.TEX_SCALE", 1);
    settings.set("RESAMPLE.X", 2);
    settings.resetShader();
    EXPECT(settings.get("SANKARA.TEX_SCALE") == 2.0f);
    EXPECT(settings.get("RESAMPLE.X") == 2.0f);
    EXPECT(settings.shader() == "sankara");
}

static void
testSimpleShaders(Tester &tester)
{
    const auto image = pattern(64, 48);

    auto run = [&](const QImage &picture, const std::string &shader, std::vector<std::pair<const char *, float>> values,
                   QSize size = QSize(64, 48)) {

        Settings settings;
        settings.setShader(shader);
        for (auto &[key, value] : values) EXPECT(settings.set(key, value));
        return tester.run(picture, settings, size);
    };

    // The color shaders don't change anything by default
    EXPECT(difference(run(image, "colorfilter", { }), image) <= 1);
    EXPECT(difference(run(image, "colorfilter", { { "COLORFILTER.FILTER_ENABLE", 1 } }), image) <= 3);

    // The color space conversions are reversible
    for (float space : { 0.0f, 1.0f, 2.0f, 3.0f }) {
        EXPECT(difference(run(image, "colorsplitter", { { "COLORSPLITTER.COLOR_SPACE", space } }), image) <= 2);
    }

    // A black and white picture has equal channels
    const auto gray = run(image, "colorfilter", { { "COLORFILTER.FILTER_ENABLE", 1 }, { "COLORFILTER.PALETTE", 1 } });
    for (int x = 0; x < 64; x++) {

        const auto color = gray.pixelColor(x, 20);
        EXPECT(std::abs(color.red() - color.green()) <= 1 && std::abs(color.red() - color.blue()) <= 1);
    }

    // Blurring keeps a plain color, at all scales and including the border
    QImage plain(64, 48, QImage::Format_RGBA8888);
    plain.fill(QColor(200, 100, 50));
    for (float filter : { 0.0f, 1.0f, 2.0f }) {
        for (float scale : { 0.1f, 1.0f }) {

            const auto result = run(plain, "colorfilter",
                                    { { "COLORFILTER.FILTER_ENABLE", 1 }, { "COLORFILTER.BLUR_FILTER", filter },
                                      { "COLORFILTER.BLUR_RADIUS_X", 9.5f }, { "COLORFILTER.BLUR_RADIUS_Y", 4 },
                                      { "COLORFILTER.RESAMPLE_SCALE_X", scale } });
            EXPECT(difference(result, plain) <= 3);
        }
    }

    // Extract and replace a channel
    EXPECT(run(plain, "colorsplitter", { { "COLORSPLITTER.FILTER", 1 } }).pixelColor(5, 5) == QColor(100, 100, 100));
    EXPECT(run(plain, "colorsplitter", { { "COLORSPLITTER.Z_ENABLE", 1 }, { "COLORSPLITTER.Z_VALUE", 1 } })
           .pixelColor(5, 5) == QColor(200, 100, 255));

    // The scanlines of CRT Easy disappear if the output is too high
    auto rows = [&](float cutoff, int height = 48) {
        const auto result = run(plain, "crteasy", { { "CRTEASY.SCANLINE_CUTOFF", cutoff } }, QSize(64, height));
        return difference(result.copy(0, 0, 64, 1), result.copy(0, 2, 64, 1));
    };
    EXPECT(rows(1000) > 5);
    EXPECT(rows(48) == 0);

    // At the highest cutoff value, they never disappear
    EXPECT(rows(1000, 1200) > 5);
    EXPECT(rows(999, 1200) == 0);

    // Each color of the dot mask is one pixel wide
    const auto mask = run(plain, "crteasy", { { "CRTEASY.MASK_STRENGTH", 1 } });
    EXPECT(mask.pixelColor(0, 0).red() > 0 && mask.pixelColor(0, 0).green() == 0);
    EXPECT(mask.pixelColor(1, 0).green() > 0 && mask.pixelColor(1, 0).red() == 0);
    EXPECT(mask.pixelColor(2, 0).blue() > 0 && mask.pixelColor(2, 0).green() == 0);
}

static void
testShaders(Tester &tester)
{
    const auto image = pattern(64, 48);

    // Run all shaders in different sizes, back and forth
    for (int i = 0; i < 3; i++) {
        for (auto &entry : ShaderLibrary::shaders()) {
            for (auto size : { QSize(320, 200), QSize(1, 1), QSize(33, 77) }) {

                Settings settings;
                EXPECT(settings.setShader(entry.id));
                EXPECT(tester.run(image, settings, size).size() == size);
            }
        }
    }
}

int
main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    testSettings();
    testConversion();

    Tester tester;
    if (!tester.rhi) { printf("No graphics backend available\n"); return 1; }
    printf("Backend: %s\n", tester.rhi->backendName());

    testResampler(tester);
    testDebugger(tester);
    testSankara(tester);
    testSimpleShaders(tester);
    testShaders(tester);

    printf(failures ? "%d checks failed\n" : "All tests passed\n", failures);
    return failures ? 1 : 0;
}
