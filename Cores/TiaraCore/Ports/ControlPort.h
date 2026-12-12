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

namespace tiara {

class ControlPort final : public SubComponent {

    friend class Joystick;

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

    };

    // The connected device
    ControlPortDevice device = ControlPortDevice::NONE;


    //
    // Subcomponents
    //

public:

    Joystick joystick = Joystick(atari, *this);


    //
    // Methods
    //

public:

    ControlPort(Atari &ref, isize id);

    ControlPort& operator= (const ControlPort& other) {

        CLONE(joystick)
        CLONE(device)

        return *this;
    }


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker) { } SERIALIZERS(serialize);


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

    const Options &getOptions() const override { return options; }


    //
    // Emulating
    //

public:

    // Invoked at the end of each frame
    void endFrame();

    // Returns the port bits as seen by the PIA (directions) and the TIA (button)
    u8 getPiaBits() const { return joystick.getPiaBits(); }
    u8 getTiaBits() const { return joystick.getTiaBits(); }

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
