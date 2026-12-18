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

namespace tiara {

void
AudioPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Config) {

        dumpConfig(os);
    }

    if (category == Category::State) {

        auto metrics = cacheMetrics();

        os << tab("Master volume left");
        os << flt(volL.current) << " (0 ... " << flt(volL.maximum) << ")" << std::endl;
        os << tab("Master volume right");
        os << flt(volR.current) << " (0 ... " << flt(volR.maximum) << ")" << std::endl;
        os << tab("Muted");
        os << bol(isMuted()) << std::endl;
        os << tab("Cycles per frame");
        os << flt(cyclesPerFrame) << std::endl;
        os << tab("Sample rate correction");
        os << flt(metrics.sampleRateCorrection) << " Hz" << std::endl;
        os << tab("Fill level");
        os << flt(metrics.fillLevel) << std::endl;
        os << tab("Buffer underflows");
        os << dec(metrics.bufferUnderflows) << std::endl;
        os << tab("Buffer overflows");
        os << dec(metrics.bufferOverflows) << std::endl;
    }
}

AudioPortMetrics
AudioPort::cacheMetrics() const
{
    // The statistics are also updated by the audio thread
    utl::AutoMutex lock(stream.mutex);

    auto result = stats;
    result.fillLevel = stream.fillLevel();
    result.sampleRateCorrection = sampleRateCorrection;

    return result;
}

bool
AudioPort::isMuted() const
{
    if (volL.isFading() || volR.isFading()) return false;
    return volL + volR == 0.0f || config.vol[0] + config.vol[1] == 0;
}

void
AudioPort::_didLoad()
{
    restart();
}

void
AudioPort::_didReset(bool hard)
{
    if (!hard) return;

    restart();

    utl::AutoMutex lock(stream.mutex);

    stats = { };
    stream.wipeOut();
    stream.alignWritePtr();
}

void
AudioPort::_run()
{
    if (!emulator.isWarping()) unmute(10000);
}

void
AudioPort::_pause()
{
    silence();
}

void
AudioPort::_warpOn()
{
    silence();
}

void
AudioPort::_warpOff()
{
    if (emulator.isRunning()) unmute(10000);
}

void
AudioPort::_focus()
{
    if (emulator.isRunning() && !emulator.isWarping()) unmute(100000);
}

void
AudioPort::_unfocus()
{
    mute(100000);
}

i64
AudioPort::getOption(Opt option) const
{
    switch (option) {

        case Opt::AUD_VOL0:         return config.vol[0];
        case Opt::AUD_VOL1:         return config.vol[1];
        case Opt::AUD_PAN0:         return config.pan[0];
        case Opt::AUD_PAN1:         return config.pan[1];
        case Opt::AUD_VOL_L:        return config.volL;
        case Opt::AUD_VOL_R:        return config.volR;
        case Opt::AUD_BUFFER_SIZE:  return i64(config.bufferSize);
        case Opt::AUD_ASR:          return i64(config.asr);
        case Opt::AUD_SAMPLING:     return i64(config.sampling);

        default:
            fatalError;
    }
}

void
AudioPort::checkOption(Opt opt, i64 value)
{
    switch (opt) {

        case Opt::AUD_VOL0:
        case Opt::AUD_VOL1:
        case Opt::AUD_VOL_L:
        case Opt::AUD_VOL_R:

            if (value < 0 || value > 100) {
                throw CoreError(CoreError::OPT_INV_ARG, "0...100");
            }
            return;

        case Opt::AUD_PAN0:
        case Opt::AUD_PAN1:

            if (value < -100 || value > 100) {
                throw CoreError(CoreError::OPT_INV_ARG, "-100...100");
            }
            return;

        case Opt::AUD_BUFFER_SIZE:

            if (value < 1024 || value > 65536) {
                throw CoreError(CoreError::OPT_INV_ARG, "1024...65536");
            }
            return;

        case Opt::AUD_ASR:

            return;

        case Opt::AUD_SAMPLING:

            if (!SamplingMethodEnum::isValid(value)) {
                throw CoreError(CoreError::OPT_INV_ARG, SamplingMethodEnum::keyList());
            }
            return;

        default:
            throw CoreError(CoreError::OPT_UNSUPPORTED);
    }
}

void
AudioPort::setOption(Opt opt, i64 value)
{
    checkOption(opt, value);

    auto setVolume = [&](utl::Animated<float> &vol, i64 value) {

        vol.maximum = std::pow(double(value) / 50.0, 1.4);
        emulator.isRunning() && !emulator.isWarping() ? vol.fadeIn(0) : vol.fadeOut(0);
    };

    switch (opt) {

        case Opt::AUD_VOL0:

            config.vol[0] = value;
            updateGain();
            return;

        case Opt::AUD_VOL1:

            config.vol[1] = value;
            updateGain();
            return;

        case Opt::AUD_PAN0:

            config.pan[0] = value;
            updateGain();
            return;

        case Opt::AUD_PAN1:

            config.pan[1] = value;
            updateGain();
            return;

        case Opt::AUD_VOL_L:

            config.volL = value;
            setVolume(volL, value);
            return;

        case Opt::AUD_VOL_R:

            config.volR = value;
            setVolume(volR, value);
            return;

        case Opt::AUD_BUFFER_SIZE:
        {
            config.bufferSize = isize(value);

            utl::AutoMutex lock(stream.mutex);
            stream.resize(config.bufferSize);
            stream.wipeOut();
            stream.alignWritePtr();
            return;
        }

        case Opt::AUD_ASR:

            config.asr = bool(value);
            return;

        case Opt::AUD_SAMPLING:

            config.sampling = SamplingMethod(value);
            resetCollector();
            return;

        default:
            fatalError;
    }
}

void
AudioPort::updateGain()
{
    for (isize i = 0; i < 2; i++) {

        auto vol = float(std::pow(double(config.vol[i]) / 100.0, 1.4));
        auto pan = float(0.5 * (std::sin(double(config.pan[i]) * std::numbers::pi / 200.0) + 1.0));

        gain[i][0] = vol * (1.0f - pan);
        gain[i][1] = vol * pan;
    }
}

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
    auto sampleRate = double(host.getConfig().sampleRate) + sampleRateCorrection;
    step = std::clamp(sampleRate / (cyclesPerFrame * atari.refreshRate()), 0.0, 1.0);
}

void
AudioPort::updateSampleRateCorrection()
{
    // Compute the difference between the ideal and the current fill level
    auto error = config.asr ? 0.5 - stream.fillLevel() : 0.0;

    // Derive the correction and smooth it out
    sampleRateCorrection = 0.75 * sampleRateCorrection + 0.25 * 4000.0 * error;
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

        if (!emulator.isWarping()) {

            stats.bufferOverflows++;
            logmsg(LOG_AUD, "Audio buffer overflow\n");
        }
        stream.alignWritePtr();
        count = std::min(count, stream.free());
    }

    auto decay = float(1.0 - 2.0 * std::numbers::pi * cutoff / double(host.getConfig().sampleRate));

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

        l = std::clamp(l * amplitude * volL.current, -1.0, 1.0);
        r = std::clamp(r * amplitude * volR.current, -1.0, 1.0);

        stream.write(SamplePair { l, r });
    }
    collected.clear();

    updateSampleRateCorrection();
}

void
AudioPort::silence()
{
    stream.eliminateCracks();
    mute(0);
}

isize
AudioPort::copyMono(float *buffer, isize n)
{
    utl::AutoMutex lock(stream.mutex);
    return didCopy(stream.copyMono(buffer, n), n);
}

isize
AudioPort::copyStereo(float *left, float *right, isize n)
{
    utl::AutoMutex lock(stream.mutex);
    return didCopy(stream.copyStereo(left, right, n), n);
}

isize
AudioPort::copyInterleaved(float *buffer, isize n)
{
    utl::AutoMutex lock(stream.mutex);
    return didCopy(stream.copyInterleaved(buffer, n), n);
}

float
AudioPort::drawWaveform(u32 *buffer, isize width, isize height, float highest, u32 color, isize channel) const
{
    auto &source = channel < 2 ? stream : channels;

    return channel % 2 == 0 ?
    source.drawL(buffer, width, height, highest, color) :
    source.drawR(buffer, width, height, highest, color);
}

isize
AudioPort::didCopy(isize count, isize requested)
{
    stats.consumedSamples += count;

    if (count < requested) {

        // Give the emulator a head start
        stream.wipeOut();
        stream.alignWritePtr();

        // While the emulator is paused or warping, this is expected to happen
        if (emulator.isRunning() && !emulator.isWarping()) {

            stats.bufferUnderflows++;
            logmsg(LOG_AUD, "Audio buffer underflow\n");
        }
    }

    return count;
}

}
