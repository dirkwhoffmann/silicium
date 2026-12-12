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
#include "TiaraMachine.h"
#include "Emulator.h"
#include <cstring>

using namespace tiara;

struct TiaraImpl {

    Emulator emulator;
    Atari atari = Atari(emulator, 0);

    // Maps texels back to color numbers
    std::map<u32, u8> colors;
};

TiaraMachine::TiaraMachine() : impl(std::make_unique<TiaraImpl>())
{
    auto &atari = impl->atari;

    atari.initialize();
    atari.resetConfig();

    // Both emulators have to start with the same memory contents
    atari.set(Opt::MEM_INIT_PATTERN, i64(RamPattern::ZEROES));

    // The colors have to be unique to tell them apart
    atari.set(Opt::TIA_AUTO_DETECT, false);
    atari.set(Opt::MON_CONTRAST, 100);

    for (isize i = 127; i >= 0; i--) impl->colors[atari.monitor.getColor(i)] = u8(i);
    impl->colors[Texture::black] = 0;
    assert(impl->colors.size() == 128);
}

TiaraMachine::~TiaraMachine() = default;

bool
TiaraMachine::insert(const std::vector<uint8_t> &rom, const std::string &path)
{
    auto &atari = impl->atari;

    try {
        atari.cartPort.attachCartridge(std::span<const u8>(rom), false, path);
    } catch (...) {
        return false;
    }

    // Switches the console on, which includes a hard reset
    atari.powerOn();
    return true;
}

void
TiaraMachine::execute()
{
    auto &atari = impl->atari;
    auto &texture = atari.tia.getWorkingBuffer();

    x = int(atari.tia.getX()) % int(Texture::width);
    y = int(atari.tia.getY()) + (atari.tia.getX() == Texture::width);
    pc = atari.cpu.reg.pc0;

    /* This is what Atari::executeCycle() does, interrupted after the CPU to
     * look at the bus. Reading INSTAT has a side effect, so the value has to be
     * taken before.
     */
    constexpr u16 none = 0xFFFF;
    atari.addrBus = none;

    ++atari.cpu.clock;
    atari.pia.execute();
    auto instat = atari.pia.spyReg(0x05);
    atari.cpu.phi2<CPUModel::MOS_6507>();

    stalled = atari.addrBus == none;

    if (!stalled) {

        addr = atari.addrBus;
        write = !atari.rw;
        bool isINSTAT = Memory::decode(addr) == MemType::PIA && (addr & 0x05) == 0x05;
        data = write ? atari.dataBus : isINSTAT ? instat : atari.mem.spy(addr);
    }

    atari.tia.execute();

    for (int i = 0; i < 3; i++) {

        auto row = y + (x + i) / Texture::width;
        auto col = (x + i) % Texture::width;

        pixels[i] = impl->colors[texture.pixels.ptr[(row % Texture::height) * Texture::width + col]];
    }
}

void
TiaraMachine::executeTIA()
{
    impl->atari.tia.execute();
}

int
TiaraMachine::getX() const
{
    return int(impl->atari.tia.getX());
}

long
TiaraMachine::getFrame() const
{
    return long(impl->atari.frame);
}

void
TiaraMachine::setRegisters(const uint8_t (&regs)[5])
{
    auto &cpu = impl->atari.cpu;

    cpu.reg.a = regs[0];
    cpu.reg.x = regs[1];
    cpu.reg.y = regs[2];
    cpu.reg.sp = regs[3];
    cpu.setP(regs[4] | 0x30);
}

void
TiaraMachine::setTimer(uint8_t value, int counter, int interval, bool expired)
{
    impl->atari.pia.setTimer(value, counter, interval, expired);
}

void
TiaraMachine::setInput(bool reset, const bool (&joystick)[5])
{
    auto &atari = impl->atari;
    auto trigger = [&](GamePadAction action) { atari.port1.joystick.trigger(action); };

    atari.setSwitch(PanelSwitch::RESET, reset);

    trigger(joystick[0] ? GamePadAction::PULL_UP : joystick[1] ? GamePadAction::PULL_DOWN : GamePadAction::RELEASE_Y);
    trigger(joystick[2] ? GamePadAction::PULL_LEFT : joystick[3] ? GamePadAction::PULL_RIGHT : GamePadAction::RELEASE_X);
    trigger(joystick[4] ? GamePadAction::PRESS_FIRE : GamePadAction::RELEASE_FIRE);
}

std::string
TiaraMachine::disassemble(uint16_t addr) const
{
    std::stringstream ss;
    impl->atari.cpu.debugger.disassembleRange(ss, addr, 1);

    auto result = ss.str();
    while (!result.empty() && std::isspace(u8(result.back()))) result.pop_back();
    return result;
}
