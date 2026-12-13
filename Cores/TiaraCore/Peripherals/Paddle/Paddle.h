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

#include "PaddleTypes.h"
#include "SubComponent.h"

namespace tiara {

/* A pair of paddles
 *
 * Paddles always come in pairs, which are connected to the same port. Each knob
 * is a variable resistor. It determines how fast a capacitor is charged that
 * belongs to one of the inputs INPT0 to INPT3 (see TIA::updatePots()).
 */
class Paddle final : public SubComponent {

    Descriptions descriptions = {
        {
            .type           = Class::Paddle,
            .name           = "Paddle1",
            .description    = "Paddles in Port 1",
            .shell          = "paddle1"
        },
        {
            .type           = Class::Paddle,
            .name           = "Paddle2",
            .description    = "Paddles in Port 2",
            .shell          = "paddle2"
        }
    };

    Options options = {

    };

    // Reference to the control port this device belongs to
    ControlPort &port;

    // Knob positions (-1.0 = left, 1.0 = right)
    double position[2] = { };

    // Fire buttons
    bool button[2] = { };


    //
    // Methods
    //

public:

    Paddle(Atari &ref, ControlPort& pref);

    Paddle& operator= (const Paddle& other) {

        CLONE_ARRAY(position)
        CLONE_ARRAY(button)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    /* The state is not part of a snapshot, because it belongs to the user and
     * not to the machine.
     */
    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;

    // Release the buttons. The knobs stay where they are
    void _didReset(bool hard) override { button[0] = button[1] = false; }
    void _didLoad() override { button[0] = button[1] = false; }


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<PaddleInfo> info = utl::Backed<PaddleInfo>([this] { return cacheInfo(); });

    PaddleInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Using the device
    //

public:

    // Reads the fire buttons (as seen by the PIA)
    u8 getPiaBits() const;

    // Returns the charging rate of a capacitor (see ControlPort)
    i32 getPotRate(isize nr) const;

    // Turns a knob to a certain position or by a certain amount
    void setPosition(isize nr, double value);
    void move(isize nr, double delta) { setPosition(nr, position[nr] + delta); }

    // Presses or releases a fire button
    void setButton(isize nr, bool value);
};

}
