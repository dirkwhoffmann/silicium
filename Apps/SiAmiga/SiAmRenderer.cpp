// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmRenderer.h"
#include "Logger.h"
#include "AppServices.h"
#include "Constants.h"
#include "SiAmMergeNode.h"
#include "VAmiga.h"

#include <QQuickWindow>
#include <QScreen>
#include <QSGTexture>
#include <algorithm>

static constexpr isize texWidth  = vamiga::Tex::width;
static constexpr isize texHeight = vamiga::Tex::height;

void
SiAmRenderer::setController(SiAmController *ptr)
{
    if (controller != ptr) {

        controller = ptr;

        // Track the monitor's zoom and center options
        if (m_configConnection) disconnect(m_configConnection);
        if (m_zoomConnection) disconnect(m_zoomConnection);
        if (m_shaderConnection) disconnect(m_shaderConnection);
        if (controller) {
            m_configConnection = connect(controller->getConfigController(),
                                         &SiAmConfigController::configChanged,
                                         this,
                                         &SiAmRenderer::updateTextureCutout);
            m_zoomConnection = connect(controller, &SiAmController::zoomedOutChanged,
                                       this, &SiAmRenderer::updateTextureCutout);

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
SiAmRenderer::start()
{
    LogTask task("Starting renderer...");

    updateTextureCutout();

    // Get the refresh rate and pass it to the core
    setupRefreshRate();

    // Set the texture format
    controller->getConfigController()->setHostTexFormat((int)vamiga::TexFormat::ARGB);

    // Only proceed if no connection exists yet
    if (m_frameConnection) return;

    setFlag(ItemHasContents, true);
    m_frameConnection = connect(window(), &QQuickWindow::frameSwapped, this, [this]() {
        tick();
        update();
    });
}

void
SiAmRenderer::setupRefreshRate()
{
    // Passes on the refresh rate of the screen that shows the window
    auto update = [this] {

        if (auto *screen = window() ? window()->screen() : nullptr) {

            qCDebug(siLog) << "Refresh rate:" << screen->refreshRate();
            controller->core().setAsync(vamiga::Opt::HOST_REFRESH_RATE, qRound(screen->refreshRate()));
        }
    };

    // The window may move to another screen, or the user changes the display mode
    auto follow = [this, update](QScreen *screen) {

        update();
        if (screen) connect(screen, &QScreen::refreshRateChanged, this, update);
    };

    if (!window()) return;

    follow(window()->screen());
    connect(window(), &QQuickWindow::screenChanged, this, follow);
}

void
SiAmRenderer::stop()
{
    qCDebug(siLog) << "Stopping renderer...";

    if (m_frameConnection) {

        disconnect(m_frameConnection);
        m_frameConnection = QMetaObject::Connection();

        // Back to polling by timer
        AppServices::inputManager.poll(utl::Time::milliseconds(25));
    }

    setFlag(ItemHasContents, false);
}

void
SiAmRenderer::setShaderSettings(const shaderlib::Settings &settings)
{
    if (shaderSettings == settings) return;

    shaderSettings = settings;
    update();
}

void
SiAmRenderer::tick()
{
    if (!controller) return;

    frame++;

    // Proceed with the zoom animation
    if (zoomOut.isFading()) {

        zoomOut.shift();
        computeTextureCutout();
    }

    auto &core = controller->core();
    // Grab the current frame
    updateTexture();

    // Sample the input devices as late as possible, so that the emulator
    // sees the latest state when it computes the next frame
    AppServices::inputManager.poll();

    // Let the emulator compute the next frame
    core.wakeUp();
}

void
SiAmRenderer::updateTexture()
{
    auto &core = controller->core();

    isize nr = 0;
    bool lof = true;
    bool prevlof = true;

    auto *config = controller->getConfigController();

    // Work out whether and how the xray texture is blended into the picture.
    // The weights are those of PixelEngine::mergeXray() in the core, which
    // does the same if the compositor is the CPU.
    xrayOverlay = false;
    try {

        if (core.get(vamiga::Opt::XRAY_OVERLAY)
            && core.get(vamiga::Opt::XRAY_MODE) != 0
            && core.get(vamiga::Opt::XRAY_COMPOSITOR) == (i64)vamiga::XRayCompositor::GPU) {

            double opacity = double(core.get(vamiga::Opt::XRAY_OVERLAY_OPACITY)) / 255.0;

            switch (core.get(vamiga::Opt::XRAY_OVERLAY_STYLE)) {

                case 0: xrayBgWeight = 0.0f;           xrayFgWeight = 1.0f - opacity; break; // Foreground layer
                case 1: xrayBgWeight = 1.0f - opacity; xrayFgWeight = 0.0f;           break; // Background layer
                default: xrayBgWeight = opacity;       xrayFgWeight = 1.0f - opacity; break; // Mixed layers
            }
            xrayOverlay = true;
        }

    } catch (...) { }

    // Prevent the stable texture from changing
    core.videoPort.lockTexture();

    if (auto *buffer = core.videoPort.getTexture(&nr, &lof, &prevlof)) {

        currLOF = lof;
        prevLOF = prevlof;

        // Check for duplicated or dropped frames
        if (nr != prevNr + 1) {
            // qCDebug(siLog) << "Frame sync mismatch (" << prevNr << "->" << nr << ")";
        }
        prevNr = nr;

        /* Copy the frame out rather than holding on to the emulator's own
         * buffer: the upload happens later, on the render thread, long after
         * the lock is gone. The copy is deep and handed over whole, so the
         * texture built from it keeps its own reference and this never has
         * to be written in place behind the GPU's back.
         */
        QImage frame(reinterpret_cast<const uchar *>(buffer),
                     (int)texWidth, (int)texHeight, QImage::Format_ARGB32);

        if (currLOF) {
            lfImage = frame.copy();
            lfDirty = true;
        } else {
            sfImage = frame.copy();
            sfDirty = true;
        }

        // The xray texture of the same frame
        if (xrayOverlay) {

            if (auto *xray = core.videoPort.getXrayTexture()) {

                QImage xrayFrame(reinterpret_cast<const uchar *>(xray),
                                 (int)texWidth, (int)texHeight, QImage::Format_ARGB32);

                if (currLOF) {
                    lfXray = xrayFrame.copy();
                    lfXrayDirty = true;
                } else {
                    sfXray = xrayFrame.copy();
                    sfXrayDirty = true;
                }
            }
        }
    }

    // Release the texture lock
    core.videoPort.unlockTexture();

    /* Work out how bright each field is drawn. Only interlaced frames can
     * flicker -- a non-interlaced picture is carried by a single field, so
     * dimming every other one would just make the whole screen pulse.
     * Mirrors the merge-uniform half of Canvas.makeCommandBuffer().
     */
    if (currLOF != prevLOF && !config->flickerFixer()) {

        auto weight = 1.0f - float(config->flickerJitter()) / 1000.0f;
        longFrameScale = (flickerCnt % 4 >= 2) ? 1.0f : weight;
        shortFrameScale = (flickerCnt % 4 >= 2) ? weight : 1.0f;
        flickerCnt++;

    } else {

        longFrameScale = 1.0f;
        shortFrameScale = 1.0f;
    }
}

QSGNode *
SiAmRenderer::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (lfImage.isNull() && sfImage.isNull()) {
        delete node;
        return nullptr;
    }

    auto *mergeNode = static_cast<SiAmMergeNode *>(node);
    if (!mergeNode) mergeNode = new SiAmMergeNode();

    // Upload whichever fields have been refilled since the last paint. Only
    // one of them changes per frame, so the other one's texture survives --
    // which is the whole point, since interlace needs the previous frame's
    // opposite field to still be around.
    if (lfDirty) {
        lfDirty = false;
        mergeNode->setLongFrameTexture(window()->createTextureFromImage(lfImage));
    }
    if (sfDirty) {
        sfDirty = false;
        mergeNode->setShortFrameTexture(window()->createTextureFromImage(sfImage));
    }

    if (lfXrayDirty) {
        lfXrayDirty = false;
        mergeNode->setLongXrayTexture(window()->createTextureFromImage(lfXray));
    }
    if (sfXrayDirty) {
        sfXrayDirty = false;
        mergeNode->setShortXrayTexture(window()->createTextureFromImage(sfXray));
    }

    auto *lf = mergeNode->longFrameTexture();
    auto *sf = mergeNode->shortFrameTexture();
    auto *lx = mergeNode->longXrayTexture();
    auto *sx = mergeNode->shortXrayTexture();

    // Until both fields have been seen once, the one that has stands in for
    // the other. Same substitution non-interlace mode makes below, so the
    // startup frames simply take the plain-copy path.
    if (!lf) lf = sf;
    if (!sf) sf = lf;
    if (!lf) return mergeNode;

    // The same for the xray textures. Without any, nothing is blended.
    if (!lx) lx = sx;
    if (!sx) sx = lx;
    const bool blend = xrayOverlay && lx;
    if (!lx) lx = lf;
    if (!sx) sx = sf;

    auto *material = mergeNode->mergeMaterial();
    material->texHeight = float(texHeight);

    if (currLOF == prevLOF) {

        // Non-interlace mode: a single field carries the whole picture.
        // Feeding it to both slots collapses the merge to scale1X4Y's copy.
        auto *field = currLOF ? lf : sf;
        auto *xray = currLOF ? lx : sx;
        material->longFrame = field;
        material->shortFrame = field;
        material->longXray = xray;
        material->shortXray = xray;
        material->longFrameScale = 1.0f;
        material->shortFrameScale = 1.0f;

    } else {

        // Interlace mode: long frame followed by a short frame, or the
        // other way round -- the shader weaves them line by line.
        material->longFrame = lf;
        material->shortFrame = sf;
        material->longXray = lx;
        material->shortXray = sx;
        material->longFrameScale = longFrameScale;
        material->shortFrameScale = shortFrameScale;
    }

    material->xrayOverlay = blend ? 1.0f : 0.0f;
    material->xrayFgWeight = xrayFgWeight;
    material->xrayBgWeight = xrayBgWeight;

    mergeNode->updateGeometry(boundingRect(),
                              QRectF(x.current / texWidth, y.current / texHeight,
                                     w.current / texWidth, h.current / texHeight));
    mergeNode->markDirty(QSGNode::DirtyMaterial);

    // Hand over the shader settings
    const auto dpr = window()->effectiveDevicePixelRatio();
    mergeNode->updateEffects(window(), shaderSettings,
                             QSize(qRound(width() * dpr), qRound(height() * dpr)));

    return mergeNode;
}

void
SiAmRenderer::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);

    if (controller) {

        qreal dpr    = window() ? window()->effectiveDevicePixelRatio() : 1.0;
        auto pxWidth  = qRound(newGeometry.width() * dpr);
        auto pxHeight = qRound(newGeometry.height() * dpr);

        controller->core().setAsync(vamiga::Opt::HOST_FRAMEBUF_WIDTH, pxWidth);
        controller->core().setAsync(vamiga::Opt::HOST_FRAMEBUF_HEIGHT, pxHeight);
    }
}

TexRect
SiAmRenderer::entire() const
{
    return { 0, 0, double(texWidth), double(texHeight) };
}

TexRect
SiAmRenderer::largestVisible() const
{
    if (!controller) return entire();

    bool pal = controller->core().agnus.getTraits().isPAL;

    auto x1 = 8.0 * vamiga::HBLANK_CNT;
    auto x2 = 8.0 * vamiga::PAL::HPOS_CNT;
    auto y1 = double(pal ? vamiga::PAL::VBLANK_CNT : vamiga::NTSC::VBLANK_CNT);
    auto y2 = double(pal ? vamiga::PAL::VPOS_CNT : vamiga::NTSC::VPOS_CNT);

    return TexRect { .x = x1, .y = y1, .w = x2 - x1, .h = y2 - y1 - 1 };
}

TexRect
SiAmRenderer::visible() const
{
    if (!controller) return entire();

    auto *config = controller->getConfigController();
    auto max = largestVisible();

    auto hZoom = double(config->hZoom()) / 1000.0;
    auto vZoom = double(config->vZoom()) / 1000.0;
    auto hCenter = double(config->hCenter()) / 1000.0;
    auto vCenter = double(config->vCenter()) / 1000.0;

    /* MON_ZOOM overrides the H/V Zoom knobs with a fixed preset -- SiAmVideoConfig.qml
     * disables those knobs whenever this isn't 0 (Custom), same as
     * VideoSettings.swift's zoomAction/refresh. Narrow and Wide keep vAmiga's
     * vertical zoom and show as many texels as a TV shows next to these lines,
     * so the pixels have the same shape as on a TV. Extreme shows everything.
     */
    auto preset = config->zoom();
    switch (preset) {
        case 1: vZoom = 0.27;  break;           // Narrow
        case 2: vZoom = 0.032; break;           // Wide
        case 3: hZoom = vZoom = 0.0; break;     // Extreme
        default: break;
    }

    auto hscale = 1.0 - 0.2 * hZoom;
    auto vscale = 1.0 - 0.2 * vZoom;
    auto width = hscale * max.w;
    auto height = vscale * max.h;

    if (preset == 1 || preset == 2) {

        // The texture holds a texel per cycle of the master clock (super hires)
        bool pal = controller->core().agnus.getTraits().isPAL;
        auto clock = double(pal ? vamiga::PAL::CLK_FREQUENCY : vamiga::NTSC::CLK_FREQUENCY);
        width = std::min(max.w, tvWidth(height, pixelRatio(clock, pal)));
    }

    double bw, bh;

    if (config->center() == 1) {

        // Automatic: center on the live beam window (x1/y1/x2/y2) fed by
        // updateTextureRect(), clamped to the largest visible area.
        bw = x1 - 0.5 * (width - (x2 - x1));
        if (bw < max.x) bw = max.x;
        if (bw > max.x + max.w - width) bw = max.x + max.w - width;

        bh = y1 - 0.5 * (height - (y2 - y1));
        if (bh < max.y) bh = max.y;
        if (bh > max.y + max.h - height) bh = max.y + max.h - height;

    } else {

        bw = place(max.x, max.w, width, hCenter);
        bh = place(max.y, max.h, height, vCenter);
    }

    return TexRect { .x = bw, .y = bh, .w = width, .h = height };
}

void
SiAmRenderer::updateTextureRect(int hstrt, int vstrt, int hstop, int vstop)
{
    // hstrt/hstop already arrive in super-hires pixel coordinates
    x1 = double(hstrt);
    x2 = double(hstop);
    y1 = double(vstrt);
    y2 = double(vstop);

    // Compensate the texture shift
    x1 -= double(vamiga::HBLANK_MIN) * 8;
    x2 -= double(vamiga::HBLANK_MIN) * 8;

    // Crop to the largest visible area
    auto max = largestVisible();
    if (x1 < max.x) x1 = max.x;
    if (y1 < max.y) y1 = max.y;
    if (x2 > max.x + max.w) x2 = max.x + max.w;
    if (y2 > max.y + max.h) y2 = max.y + max.h;

    computeTextureCutout();
}

void
SiAmRenderer::updateTextureCutout()
{
    if (!controller) return;

    // Zoom in or out within half a second, or at once if nothing is drawn yet
    isize steps = m_frameConnection ? qRound(window()->screen()->refreshRate() / 2) : 0;
    controller->isZoomedOut() ? zoomOut.fadeIn(steps) : zoomOut.fadeOut(steps);

    computeTextureCutout();
}

void
SiAmRenderer::computeTextureCutout()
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
SiAmRenderer::normalize(TexRect rect) const
{
    return { .x = rect.x / texWidth,
             .y = rect.y / texHeight,
             .w = rect.w / texWidth,
             .h = rect.h / texHeight };
}

QImage
SiAmRenderer::grabScreenshot() const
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
                          (int)texWidth, (int)texHeight, QImage::Format_ARGB32).copy();
    }
    core.videoPort.unlockTexture();

    if (grabbed.isNull()) return QImage();

    auto rect = largestVisible();
    return grabbed.copy(qRound(rect.x), qRound(rect.y), qRound(rect.w), qRound(rect.h));
}
