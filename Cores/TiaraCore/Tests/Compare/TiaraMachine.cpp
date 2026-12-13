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
#include "Carts/CartManager.h"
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

    // The controllers are connected by setInput()
    atari.set(Opt::PORT_AUTO_DETECT, false);

    for (isize i = 127; i >= 0; i--) impl->colors[atari.monitor.getColor(i)] = u8(i);
    impl->colors[Texture::black] = 0;
    assert(impl->colors.size() == 128);
}

TiaraMachine::~TiaraMachine() = default;

bool
TiaraMachine::insert(const std::vector<uint8_t> &rom, const std::string &path)
{
    auto &atari = impl->atari;

    auto info = retro::vault::CartManager::identify(std::span<const u8>(rom), path);
    type = CartTypeEnum::key(info ? info->type : CartType::UNKNOWN);

    try {
        atari.cartPort.attachCartridge(std::span<const u8>(rom), false, path);
    } catch (...) {
        return false;
    }

    // Switches the console on, which includes a hard reset
    atari.powerOn();
    bank = int(atari.cartPort.getBank());
    return true;
}

bool
TiaraMachine::isJammed() const
{
    return impl->atari.cpu.peddle::Peddle::isHalted();
}

uint32_t
TiaraMachine::getRGB(uint8_t color) const
{
    return impl->atari.monitor.getColor(color);
}

void
TiaraMachine::execute()
{
    auto &atari = impl->atari;
    auto &texture = atari.tia.getWorkingBuffer();

    auto oldX = int(atari.tia.getX());
    auto oldY = int(atari.tia.getY());

    x = oldX % int(Texture::width);
    y = oldY + (oldX == Texture::width);
    pc = atari.cpu.reg.pc0;

    /* This is what Atari::executeCycle() does, interrupted after the CPU to
     * look at the bus.
     */
    constexpr u16 none = 0xFFFF;
    atari.addrBus = none;

    ++atari.cpu.clock;
    atari.pia.execute();
    atari.cpu.phi2<CPUModel::MOS_6507>();

    stalled = atari.addrBus == none;

    if (!stalled) {

        addr = atari.addrBus;
        write = !atari.rw;
        data = atari.dataBus;
    }

    atari.tia.execute();

    // Look up the pixels. RSYNC can start a new line at any position.
    auto newX = int(atari.tia.getX());
    auto newLine = newX != oldX + 3;

    for (int i = 0; i < 3; i++) {

        auto isNew = newLine && i >= 3 - newX;
        auto row = isNew ? (oldY + 1) % int(Texture::height) : oldY;
        auto col = isNew ? i - (3 - newX) : oldX + i;

        pixels[i] = col < Texture::width ? impl->colors[texture.pixels.ptr[row * Texture::width + col]] : 0;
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

uint8_t
TiaraMachine::getSound(int channel) const
{
    return impl->atari.tia.getSound(channel);
}

Controllers
TiaraMachine::getControllers() const
{
    switch (impl->atari.cartPort.getTraits().controller) {

        case CartController::PADDLE:        return Controllers::PADDLES;
        case CartController::KEYPAD:        return Controllers::KEYPADS;

        default:
            return Controllers::JOYSTICKS;
    }
}

void
TiaraMachine::setInput(const Input &input)
{
    auto &atari = impl->atari;

    atari.setSwitch(PanelSwitch::RESET, input.reset);
    atari.setSwitch(PanelSwitch::SELECT, input.select);
    atari.setSwitch(PanelSwitch::COLOR, input.blackWhite);
    atari.setSwitch(PanelSwitch::DIFF_A, input.easy[0]);
    atari.setSwitch(PanelSwitch::DIFF_B, input.easy[1]);

    for (int i = 0; i < 2; i++) {

        auto &port = atari.controlPort(i);

        switch (input.type) {

            case Controllers::PADDLES:

                port.setOption(Opt::PORT_DEVICE, i64(ControlPortDevice::PADDLES));

                for (int k = 0; k < 2; k++) {

                    port.paddle.setPosition(k, 1.0 - 2.0 * input.lines[2 * i + k] / 380.0);
                    port.paddle.setButton(k, input.button[2 * i + k]);
                }
                break;

            case Controllers::KEYPADS:

                port.setOption(Opt::PORT_DEVICE, i64(ControlPortDevice::KEYPAD));
                for (int k = 0; k < 12; k++) port.keypad.setKey(KeypadKey(k), input.keys[i] >> k & 1);
                break;

            default:
            {
                auto &stick = input.joystick[i];
                auto trigger = [&](GamePadAction action) { port.joystick.trigger(action); };

                port.setOption(Opt::PORT_DEVICE, i64(ControlPortDevice::JOYSTICK));
                trigger(stick[0] ? GamePadAction::PULL_UP : stick[1] ? GamePadAction::PULL_DOWN : GamePadAction::RELEASE_Y);
                trigger(stick[2] ? GamePadAction::PULL_LEFT : stick[3] ? GamePadAction::PULL_RIGHT : GamePadAction::RELEASE_X);
                trigger(stick[4] ? GamePadAction::PRESS_FIRE : GamePadAction::RELEASE_FIRE);
                break;
            }
        }
    }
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
