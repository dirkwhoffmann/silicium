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
#include "tiaraconfig.h"
#include "AudioPort.h"
#include "Atari.h"
#include "Emulator.h"
#include <algorithm>
#include <cmath>
#include <numbers>

// This file generates the samples. All other parts are found in AudioPortBase.cpp

namespace tiara {

void
AudioPort::restart()
{
    resetCollector();
    position = 0.0;
    collected.clear();

    cyclesPerFrame = double(atari.nativeClockFrequency()) / atari.nativeRefreshRate();
    frameStart = cpu.clock;
    updateStep();
}

void
AudioPort::collect()
{
    auto average = [&](isize i) { return float(sum[i]) / float(15 * cycles); };

    collected.push_back(SamplePair { average(0), average(1) });

    sum[0] = sum[1] = cycles = 0;
    position -= 1.0;
}

void
AudioPort::request()
{
    position -= 1.0;

    if (config.sampling == SamplingMethod::NONE) {

        collected.push_back(SamplePair { level[0] / 15.0f, level[1] / 15.0f });

    } else {

        // The sample is due a little earlier than the current cycle
        pending.push_back(double(now) - position / step);
    }
}

void
AudioPort::resolve(u8 channel0, u8 channel1)
{
    auto distance = double(now - lastTick);

    for (auto &time : pending) {

        auto w = distance > 0 ? std::clamp((time - double(lastTick)) / distance, 0.0, 1.0) : 1.0;
        if (config.sampling == SamplingMethod::NEAREST) w = w < 0.5 ? 0.0 : 1.0;

        auto mix = [&](double a, double b) { return float((a + w * (b - a)) / 15.0); };

        collected.push_back(SamplePair { mix(level[0], channel0), mix(level[1], channel1) });
    }
    pending.clear();
}

void
AudioPort::resetCollector()
{
    sum[0] = sum[1] = cycles = 0;
    pending.clear();
    lastTick = now;
}

void
AudioPort::updateStep()
{
    /* The length of a frame is under the control of the game, but the emulator
     * runs at a fixed number of frames per second. Hence, the real speed of the
     * emulated CPU has to be derived from the length of the frames.
     */
    auto rate = sampleRate + sampleRateCorrection;
    step = std::clamp(rate / (cyclesPerFrame * atari.refreshRate()), 0.0, 1.0);
}

void
AudioPort::endFrame()
{
    // Nobody listens to the run-ahead instance
    if (isRunAheadInstance()) { collected.clear(); return; }

    // Measure the length of the frame
    cyclesPerFrame += (double(cpu.clock - frameStart) - cyclesPerFrame) / 32.0;
    frameStart = cpu.clock;

    generateSamples();
    updateStep();
}

void
AudioPort::generateSamples()
{
    // Amplitude of the loudest signal at a master volume of 50%
    constexpr float amplitude = 0.3f;

    // Cutoff frequency of the high-pass filter in Hz
    constexpr double cutoff = 10.0;

    // Inform the GUI if the sound goes on or off
    auto muted = isMuted();
    if (muted != wasMuted) msgQueue.put(Msg::MUTE, wasMuted = muted);

    // Record the output of both channels for the inspectors
    {   utl::AutoMutex lock(channels.mutex);

        for (auto &sample : collected) channels.put(sample);
    }

    utl::AutoMutex lock(stream.mutex);

    auto count = isize(collected.size());
    stats.producedSamples += count;

    // Check for a buffer overflow
    if (stream.free() < count) {

        handleBufferOverflow();
        count = std::min(count, stream.free());
    }

    auto decay = float(1.0 - 2.0 * std::numbers::pi * cutoff / double(sampleRate));

    // Share of each channel in the left and the right output
    const float gain[2][2] = {

        { vol[0] * (1.0f - pan[0]), vol[0] * pan[0] },
        { vol[1] * (1.0f - pan[1]), vol[1] * pan[1] }
    };

    auto process = [&](isize side, const SamplePair &sample) {

        // Mix both channels
        auto x = sample.l * gain[0][side] + sample.r * gain[1][side];

        /* The outputs of both channels are connected. Together with a resistor
         * on the main board, they form a voltage divider. That's why two
         * channels are less than twice as loud as a single one.
         */
        x = 2.0f * x / (1.0f + x);

        // Remove the direct component
        auto &f = filter[side];
        f.y = x - f.x + decay * f.y;
        f.x = x;
        return f.y;
    };

    for (isize i = 0; i < count; i++) {

        auto l = process(0, collected[i]);
        auto r = process(1, collected[i]);

        volL.shift();
        volR.shift();

        l = float(std::clamp(l * amplitude * volL.current, -1.0, 1.0));
        r = float(std::clamp(r * amplitude * volR.current, -1.0, 1.0));

        stream.write(SamplePair { l, r });
    }
    collected.clear();

    updateSampleRateCorrection();
}

float
AudioPort::drawWaveform(u32 *buffer, isize width, isize height, float highest, u32 color, isize channel) const
{
    auto &source = channel < 2 ? stream : channels;

    return channel % 2 == 0 ?
    source.drawL(buffer, width, height, highest, color) :
    source.drawR(buffer, width, height, highest, color);
}

}
