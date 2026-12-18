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

#include "JigoMachine.h"
#include "Atari2600.hpp"
#include <map>

using jigo::Atari2600;

struct JigoImpl { Atari2600 atari; };

JigoMachine::JigoMachine() : impl(std::make_unique<JigoImpl>()) { }
JigoMachine::~JigoMachine() = default;

bool
JigoMachine::insert(const std::vector<uint8_t> &rom, const std::string &type, int bank)
{
    using Type = jigo::Atari2600Cartridge::Type;

    static const std::map<std::string, Type> types = {

        { "2K", Type::S2K }, { "4K", Type::S4K }, { "4KSC", Type::S4K128R },
        { "F8", Type::S8K }, { "F8SC", Type::S8K128R },
        { "F6", Type::S16K }, { "F6SC", Type::S16K128R },
        { "F4", Type::S32K }, { "F4SC", Type::S32K128R },
        { "F0", Type::F0 }, { "E0", Type::E0 }, { "FE", Type::FE }
    };

    auto it = types.find(type);
    if (it == types.end()) return false;

    auto cart = jigo::makeCartridgeFromBytes(std::vector<char>(rom.begin(), rom.end()), it->second);
    if (!cart) return false;

    impl->atari.setCartridge(cart);
    cart->setBank(bank);
    impl->atari.setPanel({ });
    return true;
}

void
JigoMachine::execute()
{
    auto &cpu = *impl->atari.getCpu();
    auto &tia = *impl->atari.getTia();

    // RDY does not stop write accesses. Hence, a read that follows is a new one.
    stalled = !tia.RDY && !write;

    size_t cycles = 1;
    impl->atari.cycle(cycles);

    addr = cpu.getAddressBus() & 0x1FFF;
    data = cpu.getDataBus();
    write = !cpu.getRW();
    stalled &= !write;

    for (int i = 0; i < 3; i++) pixels[i] = uint8_t(tia.output[i]);
}

int
JigoMachine::getX() const
{
    return impl->atari.getTia()->beamX;
}

void
JigoMachine::getRegisters(uint8_t (&regs)[5]) const
{
    auto &cpu = *impl->atari.getCpu();

    regs[0] = cpu.getA();
    regs[1] = cpu.getX();
    regs[2] = cpu.getY();
    regs[3] = cpu.getS();
    regs[4] = cpu.getP();
}

void
JigoMachine::getTimer(uint8_t &value, int &counter, int &interval, bool &expired) const
{
    auto &pia = *impl->atari.getPia();

    value = pia.INTIM;
    counter = int(pia.timerCounter % 1024);
    interval = pia.timerInterval;
    expired = pia.timerInterrupt;
}

uint8_t
JigoMachine::getSound(int channel) const
{
    return impl->atari.getTia()->soundOutput[channel];
}

void
JigoMachine::setInput(const Input &input)
{
    Atari2600::Panel panel;
    panel.set(Atari2600::Panel::reset, input.reset);
    panel.set(Atari2600::Panel::select, input.select);
    panel.set(Atari2600::Panel::colorMode, input.blackWhite);
    panel.set(Atari2600::Panel::difficultyLeft, input.easy[0]);
    panel.set(Atari2600::Panel::difficultyRight, input.easy[1]);
    impl->atari.setPanel(panel);

    switch (input.type) {

        case Controllers::PADDLES:

            for (int i = 0; i < 4; i++) {

                // See Atari2600::syncPorts for the meaning of the angle
                auto angle = float(input.lines[i] * 270.0 / 380.0 - 135.1);
                impl->atari.setPaddle(i, Atari2600::Paddle(input.button[i], angle));
            }
            break;

        case Controllers::KEYPADS:

            for (int i = 0; i < 2; i++) impl->atari.setKeyboard(i, Atari2600::Keyboard(input.keys[i]));
            break;

        default:

            for (int i = 0; i < 2; i++) {

                Atari2600::Joystick stick;
                stick.set(Atari2600::Joystick::up, input.joystick[i][0]);
                stick.set(Atari2600::Joystick::down, input.joystick[i][1]);
                stick.set(Atari2600::Joystick::left, input.joystick[i][2]);
                stick.set(Atari2600::Joystick::right, input.joystick[i][3]);
                stick.set(Atari2600::Joystick::fire, input.joystick[i][4]);
                impl->atari.setJoystick(i, stick);
            }
            break;
    }
}
