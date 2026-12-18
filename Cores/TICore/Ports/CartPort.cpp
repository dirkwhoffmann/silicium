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
#include "CartPort.h"
#include "Atari.h"
#include "MediaError.h"
#include "TestCartridge.h"
#include "Carts/CartManager.h"
#include <fstream>

namespace tiara {

using retro::vault::CartManager;

CartPort&
CartPort::operator= (const CartPort& other)
{
    // Avoid to copy the Rom if both instances have the same cartridge attached
    if (traits.type == other.traits.type && traits.sha1 == other.traits.sha1) {

        if (cartridge) cartridge->cloneState(*other.cartridge);

    } else {

        cartridge = other.cartridge ? other.cartridge->clone() : nullptr;
        traits = other.traits;
    }

    return *this;
}

void
CartPort::operator << (SerReader &worker)
{
    serialize(worker);

    cartridge = Cartridge::make(traits.type);

    if (cartridge) {
        *cartridge << worker;
    } else if (traits.type != CartType::UNKNOWN) {
        throw MediaError(MediaError::SNAP_CORRUPTED);
    }
}

void
CartPort::_didReset(bool hard)
{
    if (hard && cartridge) cartridge->reset();
}

void
CartPort::_dump(Category category, std::ostream &os) const
{
    using namespace utl;

    if (category == Category::State) {

        os << tab("Cartridge");
        os << (cartridge ? traits.title : "none") << std::endl;

        if (cartridge) {

            os << tab("Type");
            os << CartTypeEnum::key(traits.type) << std::endl;
            os << tab("TV standard");
            os << CartVideoEnum::key(traits.video) << std::endl;
            os << tab("Controller");
            os << CartControllerEnum::key(traits.controller) << std::endl;
            os << tab("SHA-1");
            os << traits.sha1 << std::endl;
        }
    }

    if (category == Category::Summary) {

        os << tab("Cartridge");
        os << (cartridge ? traits.title + " (" + CartTypeEnum::key(traits.type) + ")" : "none") << std::endl;
    }
}

CartPortInfo
CartPort::cacheInfo() const
{
    {   SYNCHRONIZED

        return traits;
    }
}

void
CartPort::attachCartridge(const fs::path &path, bool reset)
{
    try {

        utl::Buffer<u8> buffer;
        buffer.init(path);
        attachCartridge(std::span<const u8>(buffer.ptr, buffer.size), reset, path);

    } catch (...) {

        // Inform the GUI (the exception is also passed on to the caller)
        msgQueue.put(Msg::CRT_ATTACHED, std::current_exception());
        throw;
    }
}

void
CartPort::attachCartridge(std::span<const u8> image, bool reset, const fs::path &path)
{
    auto info = CartManager::identify(image, path);

    if (!info || info->type == CartType::UNKNOWN || CRT_UNKNOWN)
        throw MediaError(MediaError::CRT_UNKNOWN);

    auto cart = Cartridge::make(info->type, image);

    if (!cart || CRT_UNSUPPORTED)
        throw MediaError(MediaError::CRT_UNSUPPORTED, CartTypeEnum::key(info->type));

    cartridge = std::move(cart);
    traits = CartPortInfo {

        .type       = info->type,
        .sha1       = info->sha1,
        .title      = info->title,
        .video      = info->video,
        .controller = info->controller
    };

    configureConsole();

    if (reset) atari.hardReset();

    msgQueue.put(Msg::CRT_ATTACHED, 1);
    logmsg(LOG_CRT, "Cartridge attached: %s\n", traits.title.c_str());
}

void
CartPort::attachTestCartridge()
{
    attachCartridge(std::span<const u8>(testbr_v1_0));
}

void
CartPort::configureConsole()
{
    /* The choice is preliminary if the standard is unknown. The video port
     * corrects it as soon as it has seen enough frames (see VideoPort::predict).
     */
    if (tia.getConfig().autoDetect) {

        auto revision =
        traits.video == CartVideo::PAL ? TIARevision::PAL :
        traits.video == CartVideo::SECAM ? TIARevision::SECAM : TIARevision::NTSC;

        tia.setOption(Opt::TIA_REVISION, i64(revision));
    }

    for (auto *port : { &port1, &port2 }) {

        if (port->getConfig().autoDetect) {

            auto device =
            traits.controller == CartController::PADDLE ? ControlPortDevice::PADDLES :
            traits.controller == CartController::KEYPAD ? ControlPortDevice::KEYPAD : ControlPortDevice::JOYSTICK;

            port->setOption(Opt::PORT_DEVICE, i64(device));
        }
    }
}

void
CartPort::detachCartridge()
{
    if (cartridge) {

        cartridge = nullptr;
        traits = { };

        msgQueue.put(Msg::CRT_ATTACHED, 0);
        logmsg(LOG_CRT, "Cartridge detached\n");
    }
}

string
CartPort::exportCartridge(const fs::path &folder) const
{
    assert(cartridge);

    // Replace everything that has a meaning in paths or in RetroShell scripts
    auto name = traits.title.empty() ? string("Cartridge") : traits.title;
    for (auto &c : name) if (u8(c) < 32 || string("/\\:*?\"<>|{}#").find(c) != string::npos) c = '_';

    if (traits.video != CartVideo::UNKNOWN) name += string(" (") + CartVideoEnum::key(traits.video) + ")";
    name += string(".") + utl::lowercased(CartTypeEnum::key(traits.type));

    auto &rom = cartridge->getRom();
    std::ofstream file(folder / name, std::ios::binary);
    file.write((const char *)rom.ptr, rom.size);
    if (!file) throw IOError(IOError::FILE_CANT_WRITE, folder / name);

    return name;
}

u8
CartPort::peek(u16 addr)
{
    /* The value is undefined if no cartridge is present. 0 lets the CPU run in
     * circles (BRK), whereas a random value could jam it.
     */
    if (!cartridge) return 0;

    cartridge->setClock(cpu.clock, tia.getTraits().cpuFrequency);
    return cartridge->peek(addr, atari.dataBus);
}

void
CartPort::poke(u16 addr, u8 value)
{
    if (!cartridge) return;

    cartridge->setClock(cpu.clock, tia.getTraits().cpuFrequency);
    cartridge->poke(addr, value);
}

u8
CartPort::spy(u16 addr) const
{
    return cartridge ? cartridge->spy(addr) : 0;
}

}
