// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "utl/common.h"
#include "utl/wrappers/Animated.h"
#include <QQuickItem>
#include <QSGSimpleRectNode>

//
// Types
//

struct TexRect {
    double x, y, w, h;
};

class Renderer : public QQuickItem {

    Q_OBJECT

  protected:

    // Texture cutout
    utl::Animated<double> x;
    utl::Animated<double> y;
    utl::Animated<double> w;
    utl::Animated<double> h;

  public:

    Renderer(QQuickItem *parent = nullptr);

    //
    // Life cycle
    //

  public:

    virtual void start() {}
    virtual void stop() {}

    //
    // Texture cutout
    //

  public:

    // Returns the used texture area (including HBLANK and VBLANK)
    virtual TexRect entire() const = 0;
    virtual TexRect entireNormalized() const = 0;

    // Returns the largest visibile texture area (excluding HBLANK and VBLANK)
    virtual TexRect largestVisible() const = 0;
    virtual TexRect largestVisibleNormalized() const = 0;

    // Returns the visible texture area based on the zoom and center parameters
    virtual TexRect visible() const = 0;
    virtual TexRect visibleNormalized() const = 0;

    /* The canvas is the screen of a TV (4:3), and the zoom settings decide how
     * much of the picture it shows, like the size knobs of a monitor. The area
     * they scale has the width a TV shows the visible lines with. Hence, with
     * equal zoom values, the pixels have the same shape as on a TV.
     */

    /* Returns the width of a texel relative to its height on a TV, for texels
     * drawn with the given clock. A TV draws square pixels with 7.375 MHz (50 Hz,
     * 625 lines) or 6.1363 MHz (60 Hz, 525 lines).
     */
    static double pixelRatio(double texelClock, bool pal) {
        return (pal ? 7375000.0 : 6136364.0) / texelClock;
    }

    // Returns the number of texels a TV shows next to the given number of lines
    static double tvWidth(double lines, double pixelRatio) {
        return lines * 4.0 / 3.0 / pixelRatio;
    }

    /* Positions a cut-out of the given size within a picture, from its start
     * (center = 0) to its end (center = 1). A cut-out that is larger than the
     * picture is centered on it.
     */
    static double place(double start, double length, double size, double center) {
        return size <= length ? start + center * (length - size) : start - 0.5 * (size - length);
    }

    // Returns the number of texture lines that are drawn
    Q_INVOKABLE qreal visibleLines() const { return visible().h; }
};