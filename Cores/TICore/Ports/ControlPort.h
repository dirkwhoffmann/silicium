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

#include "ControlPortTypes.h"
#include "CmdQueueTypes.h"
#include "SubComponent.h"
#include "Joystick.h"
#include "Keypad.h"
#include "Paddle.h"

namespace tiara {

class ControlPort final : public SubComponent {

    Descriptions descriptions = {
        {
            .type           = Class::ControlPort,
            .name           = "Port1",
            .description    = "Control Port 1",
            .shell          = "port1"
        },
        {
            .type           = Class::ControlPort,
            .name           = "Port2",
            .description    = "Control Port 2",
            .shell          = "port2"
        }
    };

    Options options = {

        Opt::PORT_DEVICE,
        Opt::PORT_AUTO_DETECT
    };

    // Current configuration
    ControlPortConfig config = { };


    //
    // Subcomponents
    //

public:

    Joystick joystick = Joystick(atari, *this);
    Paddle paddle = Paddle(atari, *this);
    Keypad keypad = Keypad(atari, *this);


    //
    // Methods
    //

public:

    ControlPort(Atari &ref, isize id);

    ControlPort& operator= (const ControlPort& other) {

        CLONE(joystick)
        CLONE(paddle)
        CLONE(keypad)
        CLONE(config)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) {

        if (isResetter(worker)) return;

        // The game may depend on the device
        worker << config.device;

    } SERIALIZERS(serialize);


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }

private:

    void _dump(Category category, std::ostream &os) const override;
    void _didLoad() override { update(); }


    //
    // Methods from Configurable
    //

public:

    const ControlPortConfig &getConfig() const { return config; }
    const Options &getOptions() const override { return options; }
    i64 getOption(Opt opt) const override;
    void checkOption(Opt opt, i64 value) override;
    void setOption(Opt opt, i64 value) override;


    //
    // Emulating
    //

public:

    // Invoked at the end of each frame
    void endFrame();

    // Returns the port bits as seen by the PIA (port A) and the TIA (INPT4, INPT5)
    u8 getPiaBits() const;
    u8 getTiaBits() const;

    /* Returns the charging rate of one of the two capacitors that are connected
     * to INPT0 and INPT1 (first port) or INPT2 and INPT3 (second port). The rate
     * is added to the charge once per scanline. It is 0 if nothing is connected.
     */
    i32 getPotRate(isize nr) const;

    // Informs the connected chips about a change of the port bits
    void update();


    //
    // Processing commands and events
    //

public:

    // Processes a command from the command queue
    void processCommand(const Command &cmd);
};

}
