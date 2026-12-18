// -----------------------------------------------------------------------------
// This file is part of Tiara
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#pragma once

#include "BasicTypes.h"
#include "Carts/CartTypes.h"

namespace tiara {

using retro::vault::CartType;
using retro::vault::CartTypeEnum;
using retro::vault::CartVideo;
using retro::vault::CartVideoEnum;
using retro::vault::CartController;
using retro::vault::CartControllerEnum;

/// State of the cartridge port
struct CartPortInfo
{
    CartType type = CartType::UNKNOWN;      ///< Cartridge type (UNKNOWN if no cartridge is attached)
    string sha1;                            ///< Fingerprint of the image file
    string title;                           ///< Title of the cartridge
    CartVideo video = CartVideo::UNKNOWN;   ///< TV standard (if known)
    CartController controller = CartController::UNKNOWN;    ///< Preferred controller (if known)
};

}
