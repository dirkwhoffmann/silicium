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
#include "utl/common.h"
#include <QImage>

class Si2600Controller;

class Si2600Renderer : public Renderer {

    Q_OBJECT
    Q_MOC_INCLUDE("Si2600Controller.h")

    Si2600Controller *controller = nullptr;

    // Copy of the most recent frame
    QImage picture;
    utl::isize pictureNr = -1;

    // Copy of the X-Ray texture of the same frame. It is null if the GPU has
    // nothing to merge (see si2600merge.frag).
    QImage xrayPicture;
    float xrayStyle = 0.0f;
    float xrayWeight = 0.0f;

    // Position between the visible texture area (0) and the entire texture (1).
    // X-Ray overlays are shown on the entire texture.
    utl::Animated<double> zoomOut;

    QMetaObject::Connection m_frameConnection;
    QMetaObject::Connection m_configConnection;
    QMetaObject::Connection m_zoomConnection;
    QMetaObject::Connection m_shaderConnection;

    // Configuration of the shader chain (see shaderlib)
    shaderlib::Settings shaderSettings;

    Q_PROPERTY(Si2600Controller *controller READ getController WRITE setController NOTIFY controllerChanged)

  public:

    Si2600Renderer(QQuickItem *parent = nullptr);

    Si2600Controller *getController() const { return controller; }
    void setController(Si2600Controller *ptr);

    const shaderlib::Settings &getShaderSettings() const { return shaderSettings; }
    void setShaderSettings(const shaderlib::Settings &settings);

    void start() override;
    void stop() override;

    // Adapts the picture to the TV standard
    void updateVideoFormat();

  protected:

    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

  private:

    // Called within start()
    void setupRefreshRate();

    // Called once per host frame
    void tick();

    // Copies the latest frame
    void grab();


    //
    // Texture cutout
    //

  public:

    // Returns the used texture area (including HBLANK and VBLANK)
    TexRect entire() const override;
    TexRect entireNormalized() const override { return normalize(entire()); }

    // Returns the largest visible texture area (excluding HBLANK and VBLANK)
    TexRect largestVisible() const override;
    TexRect largestVisibleNormalized() const override { return normalize(largestVisible()); }

    // Returns the visible texture area based on the zoom and center parameters
    TexRect visible() const override;
    TexRect visibleNormalized() const override { return normalize(visible()); }

  private:

    TexRect normalize(TexRect rect) const;

    // Checks if an X-Ray overlay is visible in the picture
    bool hasOverlay() const;

    // Adapts the cutout to the current settings. Called on every config change.
    void updateTextureCutout();

    // Computes the cutout for the current zoom position
    void computeTextureCutout();

  signals:

    void controllerChanged();
};
