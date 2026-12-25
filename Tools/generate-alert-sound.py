#!/usr/bin/env python3
# -----------------------------------------------------------------------------
# This file is part of Silicium
#
# Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
# Licensed under the GNU General Public License v3
#
# See https://www.gnu.org for license information
# -----------------------------------------------------------------------------

"""Generates the alert sound of the dialogs: two soft bell tones.

    generate-alert-sound.py ../Sulfur/resources/sounds/alert.wav
"""

import math
import struct
import sys
import wave

RATE = 44100
DURATION = 1.1
PEAK = 0.6

# Start time in seconds, frequency in Hz, volume
NOTES = [(0.00, 880.00, 1.0), (0.13, 659.26, 0.9)]

# Multiple of the frequency, volume, decay time in seconds
PARTIALS = [(1.0, 1.0, 0.28), (2.0, 0.35, 0.16), (3.0, 0.12, 0.08), (4.2, 0.05, 0.04)]


def sample(t):

    value = 0.0

    for start, freq, volume in NOTES:

        s = t - start
        if s < 0: continue
        attack = min(s / 0.004, 1.0)
        value += volume * attack * sum(
            v * math.exp(-s / decay) * math.sin(2 * math.pi * freq * m * s) for m, v, decay in PARTIALS)

    # Fade out to avoid a click at the end
    return value * min((DURATION - t) / 0.05, 1.0)


data = [sample(i / RATE) for i in range(int(RATE * DURATION))]
scale = PEAK * 32767 / max(abs(x) for x in data)

with wave.open(sys.argv[1], 'wb') as f:

    f.setnchannels(1)
    f.setsampwidth(2)
    f.setframerate(RATE)
    f.writeframes(b''.join(struct.pack('<h', round(x * scale)) for x in data))
