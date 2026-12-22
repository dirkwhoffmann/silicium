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

#include <atomic>

#include "AudioPortTypes.h"
#include "AudioStream.h"
#include "SubComponent.h"
#include "utl/chrono.h"
#include "utl/wrappers/Animated.h"
#include <vector>

namespace tiara {

/* Converts the output of the TIA into samples for the host
 *
 * In each CPU cycle, the TIA hands over the levels of both channels. The audio
 * port adds them up and emits the average whenever the time for a new sample has
 * come. This way, level changes between two samples are not lost, which matters
 * for games that play back digitized sound by writing to AUDV.
 *
 * At the end of each frame, the collected samples are mixed and written into the
 * output buffer, where the audio thread of the host picks them up.
 */
class AudioPort final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::AudioPort,
        .name           = "Audio",
        .description    = "Audio port",
        .shell          = "audio"
    }};

    Options options = {

        Opt::AUD_VOL0,
        Opt::AUD_VOL1,
        Opt::AUD_PAN0,
        Opt::AUD_PAN1,
        Opt::AUD_VOL_L,
        Opt::AUD_VOL_R,
        Opt::AUD_BUFFER_SIZE,
        Opt::AUD_ASR,
        Opt::AUD_SAMPLING
    };

    // Current configuration
    AudioPortConfig config = { };

    //
    // Common state
    //

    // Current sample rate
    std::atomic<double> sampleRate { 44100.0 };

    // Correction of the sample rate (ASR, adaptive sample rate)
    std::atomic<double> sampleRateCorrection { 0.0 };

    // Time stamp of the last write pointer alignment
    utl::Time lastAlignment = utl::Time::now();

    // Channel volumes
    float vol[2] = { };

    // Panning factors
    float pan[2] = { };

    // Master volumes (fadable)
    utl::Animated<float> volL;
    utl::Animated<float> volR;

    // Used to determine if Msg::MUTE should be sent
    bool wasMuted = false;

    // Statistics (protected by the mutex of the output buffer)
    AudioPortMetrics stats = { };


    //
    // Collecting samples
    //

    // Sum of all levels since the last sample
    isize sum[2] = { };
    isize cycles = 0;

    // Position between two samples and the distance covered by a CPU cycle
    double position = 0.0;
    double step = 0.0;

    /* All methods except AVERAGE: The number of CPU cycles, the levels of the
     * latest audio clock and the cycle it was seen in. NEAREST and LINEAR
     * can't compute a sample before the next audio clock is known. Until then,
     * the point in time of the sample is kept in 'pending'.
     */
    i64 now = 0;
    i64 lastTick = 0;
    u8 level[2] = { };
    std::vector<double> pending;

    // Samples of the current frame (levels of both channels, 0 ... 1)
    std::vector<SamplePair> collected;

    // Average number of CPU cycles per frame and the start of the current frame
    double cyclesPerFrame = 0.0;
    i64 frameStart = 0;


    // High-pass filter, removes the direct component
    struct { float x, y; } filter[2] = { };


    //
    // Subcomponents
    //

public:

    // Output buffer
    AudioStream stream = AudioStream(4096);

    // Recent output of both channels, recorded for the inspectors
    AudioStream channels = AudioStream(4096);


    //
    // Methods
    //

public:

    AudioPort(Atari &ref) : SubComponent(ref) { }

    AudioPort& operator= (const AudioPort& other) {

        // The run-ahead instance is silent
        CLONE(config)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    /* Neither the settings nor the buffers are part of a snapshot, because they
     * belong to the user and the host, and not to the machine.
     */
    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didLoad() override;
    void _didReset(bool hard) override;
    void _run() override;
    void _pause() override;
    void _warpOn() override;
    void _warpOff() override;
    void _focus() override;
    void _unfocus() override;


    //
    // Methods from Configurable
    //

public:

    const AudioPortConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;

    void setSampleRate(double hz);

private:

    // Smallest supported size of the output buffer
    static isize minBufferSize();

    // Translates a channel volume (0 ... 100) into a mixing factor
    static float channelGain(i64 volume);

    // Translates a pan value into the share of the right output
    static float panFactor(i64 pan);

    // Applies a new master volume (0 ... 100)
    void setMasterVolume(utl::Animated<float> &volume, i64 value);


    //
    // Analyzing
    //

public:

    // State and metrics
    utl::Backed<AudioPortInfo> info = utl::Backed<AudioPortInfo>([this] { return cacheInfo(); });
    utl::Backed<AudioPortMetrics> metrics = utl::Backed<AudioPortMetrics>([this] { return cacheMetrics(); });

    AudioPortInfo cacheInfo() const;
    AudioPortMetrics cacheMetrics() const;

private:

    // Returns true if the output volume is zero
    bool isMuted() const;


    //
    // Generating samples
    //

public:

    // Takes over the levels of both channels (called in each CPU cycle)
    void execute(u8 channel0, u8 channel1)
    {
        if (config.sampling == SamplingMethod::AVERAGE) {

            sum[0] += channel0;
            sum[1] += channel1;
            cycles++;

            if ((position += step) >= 1.0) collect();

        } else {

            now++;
            if ((position += step) >= 1.0) request();
        }
    }

    // Takes over the levels of both channels (called after each audio clock)
    void tick(u8 channel0, u8 channel1)
    {
        if (!pending.empty()) resolve(channel0, channel1);

        level[0] = channel0;
        level[1] = channel1;
        lastTick = now;
    }

    // Invoked at the end of each frame
    void endFrame();

private:

    // Resets the sample collector
    void restart();

    // Stores the average of the recent levels as a new sample
    void collect();

    // Requests a sample (all methods except AVERAGE)
    void request();

    // Computes the pending samples (NEAREST and LINEAR)
    void resolve(u8 channel0, u8 channel1);

    // Discards all partially collected samples
    void resetCollector();

    // Computes the distance between two samples
    void updateStep();

    // Writes the collected samples into the output buffer
    void generateSamples();


    //
    // Visualizing
    //

public:

    /* Plots the waveform of the left (0) or the right (1) output, or the one of
     * the first (2) or the second (3) sound channel (see AudioStream)
     */
    float drawWaveform(u32 *buffer, isize width, isize height, float highest, u32 color, isize channel) const;


    //
    // Managing the output buffer
    //

private:

    // Runs the ASR algorithm (adaptive sample rate)
    void updateSampleRateCorrection();

    // Handles a buffer underflow or overflow condition
    void handleBufferUnderflow();
    void handleBufferOverflow();

public:

    // Wipes out the output buffer
    void clear();


    //
    // Controlling the volume
    //

public:

    // Rescale the existing samples to gradually fade out (to avoid cracks)
    void eliminateCracks();

    // Gradually decrease the master volume to zero
    void mute(isize steps = 0) { volL.fadeOut(steps); volR.fadeOut(steps); }

    // Gradually increase the master volume to max
    void unmute(isize steps = 0) { volL.fadeIn(steps); volR.fadeIn(steps); }


    //
    // Reading samples (called by the audio thread)
    //

public:

    /* Copies n audio samples into a buffer of the host. These functions mark
     * the final step in the audio pipeline. They return the number of samples
     * that have been available.
     */
    isize copyMono(float *buffer, isize n);
    isize copyStereo(float *left, float *right, isize n);
    isize copyInterleaved(float *buffer, isize n);
};

}
