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
#include "BeamTraps.h"
#include "Atari.h"

namespace tiara {

BeamTraps::BeamTraps(Atari &ref) : SubComponent(ref), guards(ref.cpu)
{

}

void
BeamTraps::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::Beamtraps) {

        if (!guards.elements()) os << "No beam traps set" << std::endl;

        for (isize i = 0; i < guards.elements(); i++) {

            auto *guard = guards.guardNr(i);

            os << tab("Beam trap " + std::to_string(i));
            os << "(" << dec(vpos(guard->addr)) << "," << dec(hpos(guard->addr)) << ")";

            if (!guard->enabled) os << " (Disabled)";
            else if (guard->ignore) os << " (Disabled for " << dec(guard->ignore) << " hits)";
            os << std::endl;
        }
    }
}

void
BeamTraps::checkNr(isize nr) const
{
    if (!guards.isSet(nr)) throw CoreError(CoreError::GUARD_NOT_FOUND, nr);
}

void
BeamTraps::checkAddr(u32 addr) const
{
    if (vpos(addr) >= Texture::height || hpos(addr) >= Texture::width) {

        throw CoreError(CoreError::OPT_INV_ARG,
                        "0..." + std::to_string(Texture::height - 1) + ", " +
                        "0..." + std::to_string(Texture::width - 1));
    }
    if (guards.isSetAt(addr)) {

        throw CoreError(CoreError::GUARD_ALREADY_SET,
                        "(" + std::to_string(vpos(addr)) + "," + std::to_string(hpos(addr)) + ")");
    }
}

void
BeamTraps::didChange()
{
    update();
    msgQueue.put(Msg::GUARD_UPDATED, i64(GuardType::BEAMTRAP));
}

void
BeamTraps::set(u32 addr, isize ignores)
{
    checkAddr(addr);
    guards.setAt(addr, ignores);
    didChange();
}

void
BeamTraps::move(isize nr, u32 newAddr)
{
    checkNr(nr);
    if (guards.guardAddr(nr) == newAddr) return;

    checkAddr(newAddr);
    guards.replace(nr, newAddr);
    didChange();
}

void
BeamTraps::remove(isize nr)
{
    checkNr(nr);
    guards.remove(nr);
    didChange();
}

void
BeamTraps::removeAll()
{
    guards.removeAll();
    didChange();
}

void
BeamTraps::setEnable(isize nr, bool value)
{
    checkNr(nr);
    guards.setEnable(nr, value);
    didChange();
}

void
BeamTraps::processCommand(const Command &cmd)
{
    auto &g = cmd.guard;

    // Returns the number of the trap at the requested position
    auto nr = [&]() {

        isize i = 0;
        while (guards.isSet(i) && guards.guardAddr(i) != g.addr) i++;
        return i;
    };

    switch (cmd.type) {

        case Cmd::GUARD_SET_AT:         set(g.addr, g.ignores); break;
        case Cmd::GUARD_MOVE_NR:        move(g.nr, g.addr); break;
        case Cmd::GUARD_REMOVE_NR:      remove(g.nr); break;
        case Cmd::GUARD_REMOVE_AT:      remove(nr()); break;
        case Cmd::GUARD_REMOVE_ALL:     removeAll(); break;
        case Cmd::GUARD_ENABLE_NR:      setEnable(g.nr, true); break;
        case Cmd::GUARD_ENABLE_AT:      setEnable(nr(), true); break;
        case Cmd::GUARD_ENABLE_ALL:     guards.setEnableAll(true); didChange(); break;
        case Cmd::GUARD_DISABLE_NR:     setEnable(g.nr, false); break;
        case Cmd::GUARD_DISABLE_AT:     setEnable(nr(), false); break;
        case Cmd::GUARD_DISABLE_ALL:    guards.setEnableAll(false); didChange(); break;
        case Cmd::GUARD_TOGGLE_NR:      toggle(g.nr); break;

        default:
            fatalError;
    }
}

void
BeamTraps::update(isize clocks)
{
    Cycle next = NEVER;

    for (isize i = 0; i < guards.elements(); i++) {

        auto *guard = guards.guardNr(i);
        if (!guard->enabled) continue;

        // Compute the distance to the trap in color clock cycles
        auto delta = (vpos(guard->addr) - tia.getY()) * Texture::width + hpos(guard->addr) - tia.getX();

        // Traps behind the beam are scheduled when the next frame begins
        if (delta < 0) continue;

        if (auto cycles = (clocks + delta) / 3; cycles > 0) {
            next = std::min(next, cpu.clock + cycles);
        } else if (guard->eval(guard->addr)) {
            atari.signalBeamtrap();
        }
    }

    if (next != NEVER) {
        atari.scheduleAbs<SLOT_BTR>(next, BTR_TRIGGER);
    } else {
        atari.cancel<SLOT_BTR>();
    }
}

}
