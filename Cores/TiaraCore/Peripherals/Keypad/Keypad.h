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

#include "KeypadTypes.h"
#include "SubComponent.h"

namespace tiara {

/* A keypad with twelve keys
 *
 * The game selects one or more rows by pulling down output pins of the PIA. A
 * pressed key passes the signal on to its column, which is connected to one of
 * the TIA inputs. The first two columns use the inputs of the paddles, the third
 * one uses the input of the fire button.
 *
 * Atari has sold the same device as "Keyboard Controller", "Kid's Controller",
 * and "Video Touch Pad".
 */
class Keypad final : public SubComponent {

    Descriptions descriptions = {
        {
            .type           = Class::Keypad,
            .name           = "Keypad1",
            .description    = "Keypad in Port 1",
            .shell          = "keypad1"
        },
        {
            .type           = Class::Keypad,
            .name           = "Keypad2",
            .description    = "Keypad in Port 2",
            .shell          = "keypad2"
        }
    };

    Options options = {

    };

    // Reference to the control port this device belongs to
    ControlPort &port;

    // Pressed keys (one bit per key)
    u16 keys = 0;


    //
    // Methods
    //

public:

    Keypad(Atari &ref, ControlPort& pref);

    Keypad& operator= (const Keypad& other) {

        CLONE(keys)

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
    void _didReset(bool hard) override { keys = 0; }
    void _didLoad() override { keys = 0; }


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<KeypadInfo> info = utl::Backed<KeypadInfo>([this] { return cacheInfo(); });

    KeypadInfo cacheInfo() const;


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Using the device
    //

public:

    // Checks if a column is pulled down by a pressed key in a selected row
    bool isPulledDown(isize column) const;

    // Returns the charging rate of a capacitor (see ControlPort)
    i32 getPotRate(isize nr) const;

    // Reads the third column (as seen by the TIA)
    u8 getTiaBits() const { return isPulledDown(2) ? 0x00 : 0x80; }

    // Checks, presses, or releases a key
    bool isPressed(KeypadKey key) const { return GET_BIT(keys, long(key)); }
    void setKey(KeypadKey key, bool value);
};

}
