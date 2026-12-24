// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Renderer.h"
#include "Settings.h"
#include "SiC64Controller.h"
#include "utl/common.h"
#include <QImage>

class SiC64Renderer : public Renderer {

    Q_OBJECT

    //
    // Members
    //

    class SiC64Controller *controller = nullptr;
    u32 *tex                        = nullptr;

    // The xray texture of the same frame, and how it is blended into the
    // picture by the GPU (see sic64merge.frag). Null if the GPU is not asked to.
    u32 *xrayTex                    = nullptr;
    float xrayStyle                 = 0.0f;
    float xrayWeight                = 0.0f;

    // Frame counter
    isize frame = 0;

  public:

    isize frameCount() const { return frame; }

  private:

    // Frame parameters
    isize nr     = 0;
    isize width  = 0;
    isize height = 0;

    QMetaObject::Connection m_frameConnection;
    QMetaObject::Connection m_configConnection;
    QMetaObject::Connection m_zoomConnection;
    QMetaObject::Connection m_shaderConnection;

    // Configuration of the shader chain (see shaderlib)
    shaderlib::Settings shaderSettings;

    // Blends between the visible (0) and the entire (1) texture area
    utl::Animated<double> zoomOut { 0.0, 1.0, 0.0 };

    Q_PROPERTY(
        SiC64Controller *controller READ getController WRITE setController NOTIFY controllerChanged)

    //
    // Methods
    //

  public:

    using Renderer::Renderer;

    SiC64Controller *getController() const { return controller; }
    void setController(SiC64Controller *ptr);

    const shaderlib::Settings &getShaderSettings() const { return shaderSettings; }
    void setShaderSettings(const shaderlib::Settings &settings);

    void start() override;
    void stop() override;

  protected:

    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

  private:

    // Called within start()
    void setupRefreshRate();

    // Called within the render loop
    void tick();

    //
    // Texture cutout
    //

  public:

    // Returns the used texture area (including HBLANK and VBLANK)
    TexRect entire() const override;
    TexRect entireNormalized() const override { return normalize(entire()); }

    // Returns the largest visibile texture area (excluding HBLANK and VBLANK)
    TexRect largestVisible() const override;
    TexRect largestVisibleNormalized() const override { return normalize(largestVisible()); }

    // Returns the visible texture area based on the zoom and center parameters
    TexRect visible() const override;
    TexRect visibleNormalized() const override { return normalize(visible()); }

  private:

    TexRect normalize(TexRect rect) const;

    // Recomputes the cutout from visible(). Called on every config change.
    void updateTextureCutout();

    // Computes the cutout for the current state of the zoom animation
    void computeTextureCutout();


    //
    // Screenshots
    //

  public:

    // Grabs a screenshot of the currently displayed frame, cropped to
    // largestVisible() (the same convention the core's own snapshot
    // thumbnails use). Returns a null QImage if no frame has been rendered
    // yet.
    QImage grabScreenshot() const;

  signals:

    void controllerChanged();
};
