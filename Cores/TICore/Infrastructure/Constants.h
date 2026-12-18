#pragma once

#include "BasicTypes.h"

namespace tiara {

/// Number of color clock cycles per scanline
static constexpr isize TIA_CYCLES_PER_LINE  = 228;

/// Number of CPU cycles per scanline
static constexpr isize CPU_CYCLES_PER_LINE  = 76;

/// First color clock cycle after the horizontal blank area
static constexpr isize FIRST_VISIBLE_PIXEL  = 68;

/// Number of visible pixels per scanline
static constexpr isize VISIBLE_PIXELS       = 160;

/* The following constants are nominal values. Because the game decides when a
 * frame ends, the real values vary, sometimes even from frame to frame.
 */

/** NTSC related constants
 */
namespace NTSC {

static constexpr isize CPU_FREQUENCY        = 1193182;  ///< CPU clock frequency in Hz
static constexpr isize FPS                  = 60;       ///< Frames per second
static constexpr isize HEIGHT               = 262;      ///< Lines per frame
static constexpr isize FIRST_VISIBLE_LINE   = 20;       ///< First line after VBLANK
static constexpr isize VISIBLE_HEIGHT       = 234;      ///< Number of visible lines
}

/** PAL related constants
 */
namespace PAL {

static constexpr isize CPU_FREQUENCY        = 1182298;  ///< CPU clock frequency in Hz
static constexpr isize FPS                  = 50;       ///< Frames per second
static constexpr isize HEIGHT               = 312;      ///< Lines per frame
static constexpr isize FIRST_VISIBLE_LINE   = 24;       ///< First line after VBLANK
static constexpr isize VISIBLE_HEIGHT       = 280;      ///< Number of visible lines
}

/** SECAM related constants. All others are the same as in PAL mode.
 */
namespace SECAM {

static constexpr isize CPU_FREQUENCY        = 1187500;  ///< CPU clock frequency in Hz
}

/** Emulator texture parameters
 */
namespace Tex {

/* Height of the emulator texture in texels. Many PAL games draw a few more lines
 * than they should, some up to 341. If the beam reaches the end of the texture,
 * the TIA starts a new frame on its own.
 */
static constexpr long height                = 342;

/// Width of the emulator texture in texels
static constexpr long width                 = TIA_CYCLES_PER_LINE;
}

}
