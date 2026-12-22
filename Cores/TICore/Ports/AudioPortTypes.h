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
// Enumerations
//

/// How the samples of the sound card are derived from the channel outputs
enum class SamplingMethod : long
{
    NONE,       ///< Holds the output of the latest audio clock
    NEAREST,    ///< Takes the output of the nearest audio clock
    LINEAR,     ///< Interpolates between the outputs of two audio clocks
    AVERAGE     ///< Averages the output over the duration of a sample
};

struct SamplingMethodEnum : utl::Reflectable<SamplingMethodEnum, SamplingMethod>
{
    static constexpr long minVal = 0;
    static constexpr long maxVal = long(SamplingMethod::AVERAGE);

    static const char *_key(SamplingMethod value)
    {
        switch (value) {

            case SamplingMethod::NONE:      return "NONE";
            case SamplingMethod::NEAREST:   return "NEAREST";
            case SamplingMethod::LINEAR:    return "LINEAR";
            case SamplingMethod::AVERAGE:   return "AVERAGE";
        }
        return "???";
    }
    static const char *help(SamplingMethod value)
    {
        return "";
    }
};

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
    SamplingMethod sampling;                ///< Sampling method
}
AudioPortConfig;

/// State of the audio port
typedef struct
{
    bool isMuted;                           ///< Indicates whether the final volume is zero
}
AudioPortInfo;

/// Audio statistics
typedef struct
{
    double fillLevel;                       ///< Fill level of the output buffer (0.0 ... 1.0)
    double sampleRateCorrection;            ///< Current correction of the sample rate in Hz
    i64 bufferUnderflows;                   ///< Number of buffer underflows since power up
    i64 bufferOverflows;                    ///< Number of buffer overflows since power up
    i64 producedSamples;                    ///< Number of generated samples
    i64 idleSamples;                        ///< Number of samples produced while no audio was playing
    i64 consumedSamples;                    ///< Number of samples grabbed by the host
}
AudioPortMetrics;

}
