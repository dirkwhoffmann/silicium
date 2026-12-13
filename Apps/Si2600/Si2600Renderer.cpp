// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600Renderer.h"
#include "AtariController.h"
#include "AppServices.h"
#include "Logger.h"
#include <QQuickWindow>
#include <QSGSimpleTextureNode>
#include <QScreen>

using tiara::Opt;
using tiara::Texture;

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

    // Copy the latest frame
    core.withTexture([&](const Texture &texture) {

        if (texture.nr == pictureNr && !picture.isNull()) return;

        pictureNr = texture.nr;
        picture = QImage(reinterpret_cast<const uchar *>(texture.pixels.ptr),
                         int(Texture::width), int(Texture::height), QImage::Format_ARGB32).copy();
    });

    // Sample the input devices as late as possible, so that the emulator
    // sees the latest state when it computes the next frame
    AppServices::inputManager.poll();
    controller->movePaddles();

    // Let the emulator compute the next frame
    core.wakeUp();
}

QSGNode *
Si2600Renderer::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (picture.isNull()) {
        delete node;
        return nullptr;
    }

    auto *textureNode = static_cast<QSGSimpleTextureNode *>(node);

    if (!textureNode) {

        textureNode = new QSGSimpleTextureNode();
        textureNode->setOwnsTexture(true);
        textureNode->setFiltering(QSGTexture::Nearest);
    }

    textureNode->setTexture(window()->createTextureFromImage(picture, QQuickWindow::TextureIsOpaque));
    textureNode->setRect(boundingRect());
    textureNode->setSourceRect(QRectF(x.current, y.current, w.current, h.current));

    return textureNode;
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

void
Si2600Renderer::updateTextureCutout()
{
    if (!controller) return;

    auto rect = visible();
    x = rect.x;
    y = rect.y;
    w = rect.w;
    h = rect.h;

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
