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
/// @file

#pragma once

#include "BasicTypes.h"

namespace tiara {

//
// Structures
//

/// Configuration of the audio port
typedef struct
{
    i64 vol[2];                             ///< Channel volumes (0 ... 100)
    i64 pan[2];                             ///< Channel pan factors (-100 = left, 0 = center, 100 = right)
    i64 volL;                               ///< Master volume (left)
    i64 volR;                               ///< Master volume (right)
    isize bufferSize;                       ///< Capacity of the output buffer
    bool asr;                               ///< Adaptive sample rate
}
AudioPortConfig;

/// Audio statistics
typedef struct
{
    double fillLevel;                       ///< Fill level of the output buffer (0.0 ... 1.0)
    double sampleRateCorrection;            ///< Current correction of the sample rate in Hz
    i64 bufferUnderflows;                   ///< Number of buffer underflows since power up
    i64 bufferOverflows;                    ///< Number of buffer overflows since power up
    i64 producedSamples;                    ///< Number of generated samples
    i64 consumedSamples;                    ///< Number of samples grabbed by the host
}
AudioPortMetrics;

}
