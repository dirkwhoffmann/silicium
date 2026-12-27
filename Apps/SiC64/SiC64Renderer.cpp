// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiC64Renderer.h"
#include "Logger.h"
#include "AppServices.h"
#include "VCCore/Infrastructure/Constants.h"
#include "VirtualC64.h"

#include <QQuickWindow>
#include "SiC64MergeNode.h"

void
SiC64Renderer::setController(SiC64Controller *ptr)
{
    if (controller != ptr) {

        controller = ptr;

        // Track the monitor's zoom and center options
        if (m_configConnection) disconnect(m_configConnection);
        if (m_zoomConnection) disconnect(m_zoomConnection);
        if (m_shaderConnection) disconnect(m_shaderConnection);
        if (controller) {
            m_configConnection = connect(controller->getConfigController(),
                                         &SiC64ConfigController::configChanged,
                                         this,
                                         &SiC64Renderer::updateTextureCutout);
            m_zoomConnection = connect(controller, &SiC64Controller::zoomedOutChanged,
                                       this, &SiC64Renderer::updateTextureCutout);

            // Track the shader settings
            auto *shaderModel = controller->getShaderModel();
            m_shaderConnection = connect(shaderModel, &ShaderModel::changed, this, [this, shaderModel] {
                setShaderSettings(shaderModel->settings());
            });
            setShaderSettings(shaderModel->settings());
        }

        emit controllerChanged();
    }
}

void
SiC64Renderer::start()
{
    LogTask task("Starting renderer...");

    updateTextureCutout();

    // Get the refresh rate and pass it to the core
    setupRefreshRate();

    // Set the texture format
    controller->getConfigController()->setHostTexFormat((int)vc64::TexFormat::ARGB);

    // The GPU blends the xray texture into the picture (see merge.frag)
    controller->core().setAsync(vc64::Opt::XRAY_COMPOSITOR, (i64)vc64::XRayCompositor::GPU);

    // Only proceed if no connection exists yet
    if (m_frameConnection) return;

    setFlag(ItemHasContents, true);
    m_frameConnection = connect(window(), &QQuickWindow::frameSwapped, this, [this]() {
        tick();
        update();
    });
}

void
SiC64Renderer::setupRefreshRate()
{
    auto updateRefreshRate = [this](QScreen *screen) {
        qCDebug(siLog) << "Refresh rate:" << screen->refreshRate();
        auto *config = controller->getConfigController();
        config->setHostRefreshRate(qRound(screen->refreshRate()));
    };

    if (auto screen = window()->screen()) {

        updateRefreshRate(screen);
        connect(screen, &QScreen::refreshRateChanged, this, [=](qreal rate) {
            updateRefreshRate(screen);
        });
        connect(window(), &QQuickWindow::screenChanged, this, [=](QScreen *newScreen) {
            updateRefreshRate(newScreen);
            connect(newScreen, &QScreen::refreshRateChanged, this, [=](qreal rate) {
                updateRefreshRate(newScreen);
            });
        });
    }
}

void
SiC64Renderer::stop()
{
    qCDebug(siLog) << "Stopping renderer...";

    if (m_frameConnection) {

        disconnect(m_frameConnection);
        m_frameConnection = QMetaObject::Connection();

        // Back to polling by timer
        AppServices::inputManager.poll(utl::Time::milliseconds(25));
    }

    // Optional: stop rendering
    setFlag(ItemHasContents, false);
}

void
SiC64Renderer::setShaderSettings(const shaderlib::Settings &settings)
{
    if (shaderSettings == settings) return;

    shaderSettings = settings;
    update();
}

void
SiC64Renderer::tick()
{
    if (!controller) return;

    frame++;

    // Proceed with the zoom animation
    if (zoomOut.isFading()) {

        zoomOut.shift();
        computeTextureCutout();
    }

    auto &core = controller->core();
    /* Find out whether the xray texture is blended into the picture by the
     * GPU. The weights are those of XRay::computeOverlay() in the core,
     * which does the same if the compositor is the CPU.
     */
    bool blend = false;
    try {

        blend = core.get(vc64::Opt::XRAY_OVERLAY)
            && core.get(vc64::Opt::XRAY_MODE) != (i64)vc64::XRayMode::XRAY_NONE
            && core.get(vc64::Opt::XRAY_COMPOSITOR) == (i64)vc64::XRayCompositor::GPU;

        xrayStyle = float(core.get(vc64::Opt::XRAY_OVERLAY_STYLE));
        xrayWeight = float(core.get(vc64::Opt::XRAY_OVERLAY_OPACITY)) / 255.0f;

    } catch (...) { }

    // Update texture
    core.videoPort.lockTexture();
    tex = const_cast<u32 *>(core.videoPort.getTexture(&nr));
    width = vc64::Tex::width;
    height = vc64::Tex::height;
    xrayTex = nullptr;
    if (blend) {
        isize xrayNr;
        xrayTex = const_cast<u32 *>(core.videoPort.getXrayTexture(&xrayNr));
    }
    core.videoPort.unlockTexture();

    // Sample the input devices as late as possible, so that the emulator
    // sees the latest state when it computes the next frame
    AppServices::inputManager.poll();

    // Let the emulator compute the next frame
    core.wakeUp();
}

QSGNode *
SiC64Renderer::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (!tex || width <= 0 || height <= 0) {
        delete node;
        return nullptr;
    }

    auto *mergeNode = static_cast<SiC64MergeNode *>(node);
    if (!mergeNode) mergeNode = new SiC64MergeNode();

    // Wrap the raw u32 buffers into QImages (which don't copy the data) and
    // create GPU textures from them
    QImage img(reinterpret_cast<uchar *>(tex), width, height, QImage::Format_ARGB32);
    mergeNode->setPictureTexture(window()->createTextureFromImage(img));

    if (xrayTex) {

        QImage xrayImg(reinterpret_cast<uchar *>(xrayTex), width, height, QImage::Format_ARGB32);
        mergeNode->setXrayTexture(window()->createTextureFromImage(xrayImg));
    }

    auto *material = mergeNode->mergeMaterial();
    material->picture = mergeNode->pictureTexture();
    material->xrayOverlay = xrayTex ? 1.0f : 0.0f;
    material->xrayStyle = xrayStyle;
    material->xrayWeight = xrayWeight;

    // Without an xray texture, the shader gets the picture in its place
    if (!xrayTex) mergeNode->setXrayTexture(nullptr);
    material->xray = mergeNode->xrayTexture() ? mergeNode->xrayTexture() : material->picture;

    // Set the texture cutout
    mergeNode->updateGeometry(boundingRect(),
                              QRectF(x.current / width, y.current / height,
                                     w.current / width, h.current / height));
    mergeNode->markDirty(QSGNode::DirtyMaterial);

    // Hand over the shader settings
    const auto dpr = window()->effectiveDevicePixelRatio();
    mergeNode->updateEffects(window(), shaderSettings,
                             QSize(qRound(boundingRect().width() * dpr), qRound(boundingRect().height() * dpr)));

    return mergeNode;
}

void
SiC64Renderer::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);

    if (controller) {

        qreal dpr   = window() ? window()->effectiveDevicePixelRatio() : 1.0;
        auto width  = qRound(newGeometry.width() * dpr);
        auto height = qRound(newGeometry.height() * dpr);

        controller->core().setAsync(vc64::Opt::HOST_FRAMEBUF_WIDTH, width);
        controller->core().setAsync(vc64::Opt::HOST_FRAMEBUF_HEIGHT, height);
    }
}

TexRect
SiC64Renderer::entire() const
{
    auto &traits = controller->core().vicii.getTraits();
    auto w = traits.cyclesPerLine * 8;
    auto h = traits.linesPerFrame;

    return { 0, 0, double(w), double(h) };
}

TexRect
SiC64Renderer::largestVisible() const
{
    if (controller->core().vicii.getTraits().pal) {
        return TexRect { .x = 104, .y = 16, .w = 487 - 104, .h = 299 - 16 };
    } else {
        return TexRect { .x = 104, .y = 16, .w = 487 - 104, .h = 249 - 16 };
    }
}

TexRect
SiC64Renderer::visible() const {

    auto max = largestVisible();
    auto *config = controller->getConfigController();

    auto hCenter = double(config->hCenter()) / 1000.0;
    auto vCenter = double(config->vCenter()) / 1000.0;
    auto hZoom = double(config->hZoom()) / 1000.0;
    auto vZoom = double(config->vZoom()) / 1000.0;
    auto width = (1.0 - hZoom) * max.w;
    auto height = (1.0 - vZoom) * max.h;

    return TexRect { .x = place(max.x, max.w, width, hCenter),
                     .y = place(max.y, max.h, height, vCenter),
                     .w = width,
                     .h = height };
}

void
SiC64Renderer::updateTextureCutout()
{
    if (!controller) return;

    // Zoom in or out within half a second, or at once if nothing is drawn yet
    isize steps = m_frameConnection ? qRound(window()->screen()->refreshRate() / 2) : 0;
    controller->isZoomedOut() ? zoomOut.fadeIn(steps) : zoomOut.fadeOut(steps);

    computeTextureCutout();
}

void
SiC64Renderer::computeTextureCutout()
{
    if (!controller) return;

    auto from = visible();
    auto to = entire();
    auto mix = [&](double a, double b) { return a + zoomOut.current * (b - a); };

    x = mix(from.x, to.x);
    y = mix(from.y, to.y);
    w = mix(from.w, to.w);
    h = mix(from.h, to.h);

    // Repaint even if the render loop isn't running
    update();
}

TexRect
SiC64Renderer::normalize(TexRect rect) const
{
    return { .x = rect.x / vc64::Tex::width,
             .y = rect.y / vc64::Tex::height,
             .w = rect.w / vc64::Tex::width,
             .h = rect.h / vc64::Tex::height };
}

QImage
SiC64Renderer::grabScreenshot() const
{
    if (!controller) return QImage();

    auto &core = controller->core();

    // Lock, copy, and unlock right away -- unlike tick(), which only stores
    // the pointer for updatePaintNode() to consume shortly after (safe there
    // because it runs almost immediately on the same thread cadence), this
    // can be called at an arbitrary time from the GUI thread, so the pixel
    // data must be copied out while the emulator thread is held off.
    core.videoPort.lockTexture();
    const u32 *src = core.videoPort.getTexture();
    QImage grabbed;
    if (src) {
        grabbed = QImage(reinterpret_cast<const uchar *>(src),
                          (int)vc64::Tex::width, (int)vc64::Tex::height, QImage::Format_ARGB32).copy();
    }
    core.videoPort.unlockTexture();

    if (grabbed.isNull()) return QImage();

    auto rect = largestVisible();
    return grabbed.copy(qRound(rect.x), qRound(rect.y), qRound(rect.w), qRound(rect.h));
}
