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

#include "SubComponent.h"
#include "CPUTypes.h"
#include "CmdQueueTypes.h"
#include "Peddle.h"

namespace tiara {

/* A beam trap pauses the emulator when the beam reaches a certain position.
 *
 * The emulator can only pause at the end of a CPU cycle, which equals three
 * color clock cycles. A trap pauses it at the end of the cycle in which the
 * observed position has been drawn.
 *
 * The next trap is announced with an event in slot SLOT_BTR. Its trigger cycle
 * is derived from the current beam position. Because the game can cut lines and
 * frames short (RSYNC, VSYNC), the event has to be rescheduled whenever the beam
 * jumps to another position.
 */
class BeamTraps final : public SubComponent {

    Descriptions descriptions = {{

        .name           = "BeamTraps",
        .description    = "Beam Traps",
        .shell          = ""
    }};

    Options options = {

    };

    // The list of traps. Each position is encoded in the address of a guard.
    peddle::Guards guards;


    //
    // Methods
    //

public:

    BeamTraps(Atari &ref);

    // The run-ahead instance has no traps
    BeamTraps& operator= (const BeamTraps& other) { return *this; }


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


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Managing traps
    //

public:

    // Converts a beam position into the address of a guard and back
    static u32 encode(isize v, isize h) { return u32(v) << 16 | u32(h); }
    static isize vpos(u32 addr) { return isize(addr >> 16); }
    static isize hpos(u32 addr) { return isize(addr & 0xFFFF); }

    // Returns the list of all traps
    const peddle::Guards &getGuards() const { return guards; }

    void set(u32 addr, isize ignores = 0);
    void move(isize nr, u32 newAddr);
    void remove(isize nr);
    void removeAll();
    void setEnable(isize nr, bool value);
    void toggle(isize nr) { setEnable(nr, guards.isDisabled(nr)); }

    // Processes a command of type GUARD_xxx
    void processCommand(const Command &cmd);

private:

    // Throws an exception if the argument is invalid
    void checkNr(isize nr) const;
    void checkAddr(u32 addr) const;

    // Called when the list has been modified
    void didChange();


    //
    // Processing events
    //

public:

    /* Schedules the event for the next trap. Traps that are reached in the
     * current CPU cycle fire immediately. The current beam position is drawn
     * the given number of color clock cycles after the start of the current
     * CPU cycle. A value of 3 refers to the beginning of the next one.
     */
    void update(isize clocks = 3);

    // Processes the event (called at the beginning of a CPU cycle)
    void processEvent() { update(0); }
};

}
