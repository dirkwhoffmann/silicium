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

#include "Cloneable.h"
#include "utl/abilities/Serializable.h"

namespace tiara {

/* One of the two sound channels
 *
 * A channel is clocked twice per scanline. A divider (AUDF) reduces this rate.
 * Its output drives two shift registers. The first one has five, the second one
 * four bits. AUDC selects how they are fed and when the second one is clocked.
 * The last bit of the second register switches the volume (AUDV) on and off.
 *
 * If the lower two bits of AUDC are cleared, both registers form a single one
 * with nine bits.
 *
 * Adapted from Jigo2600, Copyright 2018 The Jigo2600 Team, which is published
 * under the BSD license (see Tests/ThirdParty/Jigo2600/COPYING).
 */
class AudioChannel : public Streamable {

    // Registers (AUDC, AUDF, AUDV)
    u8 audc = 0;
    u8 audf = 0;
    u8 audv = 0;

    // Frequency divider
    u8 divider = 0;

    // Shift registers
    u8 poly5 = 0x1F;
    u8 poly4 = 0x0F;

public:

    AudioChannel& operator= (const AudioChannel& other) {

        CLONE(audc)
        CLONE(audf)
        CLONE(audv)
        CLONE(divider)
        CLONE(poly5)
        CLONE(poly4)

        return *this;
    }

    template <class W>
    void operator<<(W& worker)
    {
        worker

        << audc
        << audf
        << audv
        << divider
        << poly5
        << poly4;
    }

    void reset() { *this = AudioChannel(); }

    // Accesses the registers
    u8 getAUDC() const { return audc; }
    u8 getAUDF() const { return audf; }
    u8 getAUDV() const { return audv; }
    void setAUDC(u8 value) { audc = value & 0x0F; }
    void setAUDF(u8 value) { audf = value & 0x1F; }
    void setAUDV(u8 value) { audv = value & 0x0F; }

    // Returns the shift registers (new bits enter at bit 0)
    u8 getPoly5() const { return poly5; }
    u8 getPoly4() const { return poly4; }

    // Returns the current output (0 ... 15)
    u8 get() const { return (poly4 & 0x08) ? audv : 0; }

    // Emulates a cycle of the audio clock
    void execute()
    {
        if (divider == audf) {

            divider = 0;
            shift();

        } else {

            divider = (divider + 1) & 0x1F;
        }
    }

private:

    // Clocks the shift registers
    void shift()
    {
        // The output of this mode is constant
        if (audc == 0) {

            shift4(true);
            shift5(true);
            return;
        }

        auto last5 = bool(poly5 & 0x10);

        if (audc & 0x03) {
            shift5((last5 != bool(poly5 & 0x04)) || poly5 == 0);
        } else {
            shift5((last5 != bool(poly4 & 0x08)) || (poly5 == 0 && poly4 == 0));
        }

        // Check if the second register is clocked, too
        if ((audc & 0x03) == 2 && (poly5 & 0x1E) != 0x10) return;
        if ((audc & 0x03) == 3 && !last5) return;

        switch (audc >> 2) {

            case 0: // Noise

                shift4((bool(poly4 & 0x04) != bool(poly4 & 0x08)) || poly4 == 0);
                break;

            case 1: // Square wave

                shift4(!(poly4 & 0x01));
                break;

            case 2: // Takes over the output of the first register

                shift4(last5);
                break;

            case 3: // Square wave, divided by three

                shift4((poly4 & 0x07) == 0x05 || !(poly4 & 0x04));
                break;
        }
    }

    void shift5(bool bit) { poly5 = u8((poly5 << 1 | u8(bit)) & 0x1F); }
    void shift4(bool bit) { poly4 = u8((poly4 << 1 | u8(bit)) & 0x0F); }
};

}
