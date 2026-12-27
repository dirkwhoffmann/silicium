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
#include "SiAmController.h"
#include "utl/common.h"
#include <QImage>

class SiAmRenderer : public Renderer {

    Q_OBJECT

    //
    // Members
    //

    class SiAmController *controller = nullptr;

    // Frame counter
    isize frame = 0;

  public:

    isize frameCount() const { return frame; }

  private:

    /* Long and short frame buffers (raw emulator data). Which one a frame
     * lands in is decided by its LOF flag. While the machine isn't
     * interlacing every frame carries the same flag and one buffer holds the
     * whole picture; in interlace mode the flag alternates and the two
     * buffers hold consecutive half-frames, which the merge shader weaves
     * back together. Mirrors Canvas.lfTexture/sfTexture in vAmiga.
     */
    QImage lfImage;
    QImage sfImage;

    // Set once the matching buffer holds a frame the GPU hasn't seen yet
    bool lfDirty = false;
    bool sfDirty = false;

    /* The xray textures that belong to the long and the short frame. They are
     * blended into the picture by the merge shader if the compositor is the
     * GPU (Opt::XRAY_COMPOSITOR). Only grabbed while that is the case.
     */
    QImage lfXray;
    QImage sfXray;
    bool lfXrayDirty = false;
    bool sfXrayDirty = false;

    // Blend parameters of the grabbed frame, worked out in updateTexture()
    bool xrayOverlay = false;
    float xrayFgWeight = 0.0f;
    float xrayBgWeight = 0.0f;

    // Configuration of the shader chain (see shaderlib)
    shaderlib::Settings shaderSettings;

    // Indicates whether the recently grabbed frames were long or short frames
    bool currLOF = true;
    bool prevLOF = true;

    // Frame number of the previously grabbed texture (drop/dup detection)
    isize prevNr = 0;

    // Used to emulate interlace flickering
    isize flickerCnt = 0;

    // Per-field brightness, recomputed with every grabbed frame
    float longFrameScale = 1.0f;
    float shortFrameScale = 1.0f;

    QMetaObject::Connection m_frameConnection;
    QMetaObject::Connection m_configConnection;
    QMetaObject::Connection m_zoomConnection;
    QMetaObject::Connection m_shaderConnection;

    // Blends between the visible (0) and the entire (1) texture area
    utl::Animated<double> zoomOut { 0.0, 1.0, 0.0 };

    // Live display-window rect, fed by Msg::VIEWPORT
    double x1 = 0.0, y1 = 0.0, x2 = 0.0, y2 = 0.0;

    Q_PROPERTY(SiAmController *controller READ getController WRITE setController NOTIFY controllerChanged)


    //
    // Methods
    //

  public:

    using Renderer::Renderer;

    SiAmController *getController() const { return controller; }
    void setController(SiAmController *ptr);

    void start() override;
    void stop() override;

    // Passes the refresh rate of the screen to the core and keeps it up to date
    void setupRefreshRate();

    const shaderlib::Settings &getShaderSettings() const { return shaderSettings; }
    void setShaderSettings(const shaderlib::Settings &settings);

  protected:

    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;

  private:

    // Called within the render loop
    void tick();

    // Grabs the emulator's stable texture into the matching field buffer and
    // works out this frame's flicker weights. Mirrors Canvas.updateTexture()
    // plus the merge-uniform half of Canvas.makeCommandBuffer() in vAmiga.
    void updateTexture();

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

    // Feeds a fresh display-window rect into visible()'s AutoShift branch and recomputes the cutout.
    void updateTextureRect(int hstrt, int vstrt, int hstop, int vstop);

  private:

    TexRect normalize(TexRect rect) const;

    // Recomputes the cutout from visible(). Called on every config change, and once from start()
    void updateTextureCutout();

    // Computes the cutout for the current state of the zoom animation
    void computeTextureCutout();


    //
    // Screenshots
    //

  public:

    // Grabs a screenshot of the currently displayed frame, cropped to largestVisible()
    QImage grabScreenshot() const;

  signals:

    void controllerChanged();
};
