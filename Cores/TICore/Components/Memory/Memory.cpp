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
#include "Memory.h"
#include "Atari.h"

namespace tiara {

Memory::Memory(Atari &ref) : SubComponent(ref)
{
    subComponents = std::vector<CoreComponent *> {

        &debugger
    };
}

u8
Memory::peek(u16 addr)
{
    addr &= 0x1FFF;
    atari.addrBus = addr;
    atari.rw = true;

    if (config.heatmap) stats->reads[addr]++;

    u8 result;

    switch (decode(addr)) {

        case MemType::TIA:  result = tia.peek(addr); break;
        case MemType::PIA:  result = pia.peekReg(addr); break;
        case MemType::RAM:  result = pia.peekRam(addr); break;
        case MemType::CART: result = cartPort.peek(addr); break;

        default:
            fatalError;
    }

    // The bus keeps this value until the next access (see TIA::spy)
    atari.dataBus = result;

    cartPort.snoop(addr, result, false);
    return result;
}

u8
Memory::spy(u16 addr, MemType source) const
{
    addr &= 0x1FFF;

    switch (source) {

        case MemType::TIA:  return tia.spy(addr);
        case MemType::PIA:  return pia.spyReg(addr);
        case MemType::RAM:  return pia.spyRam(addr);
        case MemType::CART: return cartPort.spy(addr);

        default:
            return atari.dataBus;
    }
}

void
Memory::poke(u16 addr, u8 value)
{
    addr &= 0x1FFF;
    atari.addrBus = addr;
    atari.dataBus = value;
    atari.rw = false;

    if (config.heatmap) stats->writes[addr]++;

    switch (decode(addr)) {

        case MemType::TIA:  tia.poke(TIARegister(addr & 0x3F), value); break;
        case MemType::PIA:  pia.pokeReg(addr, value); break;
        case MemType::RAM:  pia.pokeRam(addr, value); break;
        case MemType::CART: cartPort.poke(addr, value); break;

        default:
            fatalError;
    }

    cartPort.snoop(addr, value, true);
}

void
Memory::endFrame()
{
    if (config.heatmap) heatmap->update(*this);
}

}
