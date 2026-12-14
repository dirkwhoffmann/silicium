// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600Renderer.h"
#include "Si2600MergeNode.h"
#include "AtariController.h"
#include "AppServices.h"
#include "Logger.h"
#include <QQuickWindow>
#include <QScreen>

using tiara::Opt;
using tiara::Texture;

Si2600Renderer::Si2600Renderer(QQuickItem *parent) : Renderer(parent)
{
    // Start with the visible texture area
    zoomOut.fadeOut(0);
}

void
Si2600Renderer::setController(AtariController *ptr)
{
    if (controller != ptr) {

        controller = ptr;

        // Track the monitor's zoom and center options
        if (m_configConnection) disconnect(m_configConnection);
        if (controller) {
            m_configConnection = connect(controller->getConfigController(),
                                         &Si2600ConfigController::configChanged,
                                         this,
                                         &Si2600Renderer::updateTextureCutout);
        }

        emit controllerChanged();
        emit videoFormatChanged();
    }
}

void
Si2600Renderer::start()
{
    LogTask task("Starting renderer...");

    updateTextureCutout();

    // Get the refresh rate and pass it to the core
    setupRefreshRate();

    // Set the texture format
    controller->core().setAsync(Opt::HOST_TEX_FORMAT, (i64)tiara::TexFormat::ARGB);

    // Let the GPU merge the X-Ray texture into the picture (see si2600merge.frag)
    controller->core().setAsync(Opt::XRAY_COMPOSITOR, (i64)tiara::XRayCompositor::GPU);

    // Only proceed if no connection exists yet
    if (m_frameConnection) return;

    setFlag(ItemHasContents, true);
    m_frameConnection = connect(window(), &QQuickWindow::frameSwapped, this, [this]() {
        tick();
        update();
    });
}

void
Si2600Renderer::setupRefreshRate()
{
    auto follow = [this](QScreen *screen) {

        if (!screen) return;

        auto pass = [this](qreal rate) {

            qCDebug(siLog) << "Refresh rate:" << rate;
            controller->core().setAsync(Opt::HOST_REFRESH_RATE, qRound(rate));
        };
        pass(screen->refreshRate());
        connect(screen, &QScreen::refreshRateChanged, this, pass);
    };

    follow(window()->screen());
    connect(window(), &QQuickWindow::screenChanged, this, follow);
}

void
Si2600Renderer::stop()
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
Si2600Renderer::tick()
{
    if (!controller) return;

    auto &core = controller->core();

    controller->tick();

    // Proceed with the zoom animation
    if (zoomOut.isFading()) {

        zoomOut.shift();
        computeTextureCutout();
    }

    grab();

    // Sample the input devices as late as possible, so that the emulator
    // sees the latest state when it computes the next frame
    AppServices::inputManager.poll();
    controller->movePaddles();

    // Let the emulator compute the next frame
    core.wakeUp();
}

void
Si2600Renderer::grab()
{
    auto &core = controller->core();

    auto toImage = [](const Texture &texture) {

        return QImage(reinterpret_cast<const uchar *>(texture.pixels.ptr),
                      int(Texture::width), int(Texture::height), QImage::Format_ARGB32).copy();
    };

    auto grabPicture = [&]() {

        core.withTexture([&](const Texture &texture) {

            if (texture.nr == pictureNr && !picture.isNull()) return;

            pictureNr = texture.nr;
            picture = toImage(texture);
        });
    };

    grabPicture();

    // Check if the GPU has to merge the X-Ray texture into the picture
    bool merge = hasOverlay() && core.get(Opt::XRAY_COMPOSITOR) == (i64)tiara::XRayCompositor::GPU;

    if (!merge) { xrayPicture = QImage(); return; }

    xrayStyle = float(core.get(Opt::XRAY_OVERLAY_STYLE));
    xrayWeight = float(core.get(Opt::XRAY_OVERLAY_OPACITY)) / 255.0f;

    // The texture also changes while the emulator is paused, so always copy it
    isize xrayNr = -1;
    core.withXRayTexture([&](const Texture &texture) {

        xrayNr = texture.nr;
        xrayPicture = toImage(texture);
    });

    // Catch up if a new frame was completed in between
    if (xrayNr != pictureNr) grabPicture();
}

QSGNode *
Si2600Renderer::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (picture.isNull()) {
        delete node;
        return nullptr;
    }

    auto *mergeNode = static_cast<Si2600MergeNode *>(node);
    if (!mergeNode) mergeNode = new Si2600MergeNode();

    auto toTexture = [this](const QImage &image) {
        return image.isNull() ? nullptr :
        window()->createTextureFromImage(image, QQuickWindow::TextureIsOpaque);
    };

    mergeNode->setPictureTexture(toTexture(picture));
    mergeNode->setXrayTexture(toTexture(xrayPicture));

    auto *material = mergeNode->mergeMaterial();
    material->picture = mergeNode->pictureTexture();
    material->xrayOverlay = mergeNode->xrayTexture() ? 1.0f : 0.0f;
    material->xrayStyle = xrayStyle;
    material->xrayWeight = xrayWeight;

    // Without an X-Ray texture, the shader gets the picture in its place
    material->xray = mergeNode->xrayTexture() ? mergeNode->xrayTexture() : material->picture;

    // Set the texture cutout
    mergeNode->updateGeometry(boundingRect(),
                              QRectF(x.current / Texture::width, y.current / Texture::height,
                                     w.current / Texture::width, h.current / Texture::height));
    mergeNode->markDirty(QSGNode::DirtyMaterial);

    return mergeNode;
}

void
Si2600Renderer::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);

    if (controller) {

        qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;

        controller->core().setAsync(Opt::HOST_FRAMEBUF_WIDTH, qRound(newGeometry.width() * dpr));
        controller->core().setAsync(Opt::HOST_FRAMEBUF_HEIGHT, qRound(newGeometry.height() * dpr));
    }
}

qreal
Si2600Renderer::aspectRatio() const
{
    if (!controller) return 4.0 / 3.0;

    /* A TV draws square pixels if the pixel clock is 6.1363 MHz (60 Hz, 525
     * lines) or 7.375 MHz (50 Hz, 625 lines). The TIA draws a pixel in each
     * color clock cycle, that is, three per CPU cycle.
     */
    auto traits = controller->core().getVideoTraits();
    auto squareClock = traits.fps == 50 ? 7375000.0 : 6136364.0;
    auto pixelRatio = squareClock / (3.0 * double(traits.cpuFrequency));
    auto rect = largestVisible();

    return rect.w * pixelRatio / rect.h;
}

void
Si2600Renderer::updateVideoFormat()
{
    updateTextureCutout();
    emit videoFormatChanged();
}

TexRect
Si2600Renderer::entire() const
{
    return { 0, 0, double(Texture::width), double(controller->core().getVideoTraits().height) };
}

TexRect
Si2600Renderer::largestVisible() const
{
    auto traits = controller->core().getVideoTraits();

    // The first 68 color clock cycles of each line are blank
    return { .x = 68, .y = double(traits.firstVisibleLine), .w = 160, .h = double(traits.visibleHeight) };
}

TexRect
Si2600Renderer::visible() const
{
    if (!controller) return { };

    auto max = largestVisible();
    auto *config = controller->getConfigController();

    auto hCenter = double(config->hCenter()) / 1000.0;
    auto vCenter = double(config->vCenter()) / 1000.0;
    auto hZoom = double(config->hZoom()) / 1000.0;
    auto vZoom = double(config->vZoom()) / 1000.0;
    auto width = (1.0 - hZoom) * max.w;
    auto height = (1.0 - vZoom) * max.h;

    return TexRect { .x = max.x + hCenter * (max.w - width),
                     .y = max.y + vCenter * (max.h - height),
                     .w = width,
                     .h = height };
}

bool
Si2600Renderer::hasOverlay() const
{
    auto &core = controller->core();
    return core.get(Opt::XRAY_OVERLAY) && core.get(Opt::XRAY_MODE) != (i64)tiara::XRayMode::NONE;
}

void
Si2600Renderer::updateTextureCutout()
{
    if (!controller) return;

    // Zoom in or out within half a second, or at once if nothing is drawn yet
    isize steps = m_frameConnection ? qRound(window()->screen()->refreshRate() / 2) : 0;
    hasOverlay() ? zoomOut.fadeIn(steps) : zoomOut.fadeOut(steps);

    computeTextureCutout();
}

void
Si2600Renderer::computeTextureCutout()
{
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
Si2600Renderer::normalize(TexRect rect) const
{
    return { .x = rect.x / double(Texture::width),
             .y = rect.y / double(Texture::height),
             .w = rect.w / double(Texture::width),
             .h = rect.h / double(Texture::height) };
}
