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
#include "utl/common.h"
#include <QImage>

class AtariController;

class Si2600Renderer : public Renderer {

    Q_OBJECT
    Q_MOC_INCLUDE("AtariController.h")

    AtariController *controller = nullptr;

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

    Q_PROPERTY(AtariController *controller READ getController WRITE setController NOTIFY controllerChanged)

    // Aspect ratio of the visible area on a TV
    Q_PROPERTY(qreal aspectRatio READ aspectRatio NOTIFY videoFormatChanged)

  public:

    Si2600Renderer(QQuickItem *parent = nullptr);

    AtariController *getController() const { return controller; }
    void setController(AtariController *ptr);

    void start() override;
    void stop() override;

    qreal aspectRatio() const;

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
    void videoFormatChanged();
};
