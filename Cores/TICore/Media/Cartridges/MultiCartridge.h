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

#include "Cartridge.h"
#include "Carts/CartDetector.h"
#include <bit>

namespace tiara {

/* Cartridge with several independent games
 *
 * A program can't switch between the games. Some cartridges have switches to
 * select a game, others move on to the next one each time the console is
 * switched on. Here, all of them behave like the latter.
 *
 * Games with more than 4 KB switch banks. Such a game is run by a cartridge of
 * its own, whose type is derived from the part of the image it is stored in.
 */
template <isize games>
class MultiCartridge final : public Cartridge {

    // The selected game (only if it has more than 4 KB)
    std::unique_ptr<Cartridge> game;

    isize romSize(isize imageSize) const override
    {
        // The size of a game is a power of two
        auto kb = std::clamp((imageSize / games + 0x200) / 0x400, isize(2), isize(64));
        return games * isize(std::bit_ceil(usize(kb))) * 0x400;
    }
    isize gameSize() const { return rom.size / games; }

    // Creates the cartridge that runs the selected game
    void makeGame()
    {
        game = nullptr;
        if (gameSize() <= 0x1000) return;

        std::span<const u8> image(rom.ptr + bank[0] * gameSize(), usize(gameSize()));
        game = make(retro::vault::CartDetector(image).detect(), image);
    }

public:

    // The first reset selects the first game
    MultiCartridge() { bank[0] = games - 1; }
    MultiCartridge(const MultiCartridge &other) :
    Cartridge(other), game(other.game ? other.game->clone() : nullptr) { }


    //
    // Methods from Cartridge
    //

    void operator << (SerChecker &worker) override { Cartridge::operator<<(worker); if (game) *game << worker; }
    void operator << (SerCounter &worker) override { Cartridge::operator<<(worker); if (game) *game << worker; }
    void operator << (SerResetter &worker) override { Cartridge::operator<<(worker); if (game) *game << worker; }
    void operator << (SerWriter &worker) override { Cartridge::operator<<(worker); if (game) *game << worker; }
    void operator << (SerReader &worker) override
    {
        Cartridge::operator<<(worker);

        bank[0] = std::clamp(bank[0], isize(0), games - 1);
        makeGame();
        if (game) *game << worker;
    }

    std::unique_ptr<Cartridge> clone() const override { return std::make_unique<MultiCartridge>(*this); }

    void cloneState(const Cartridge &other) override
    {
        auto &multi = dynamic_cast<const MultiCartridge &>(other);
        auto sameGame = bank[0] == multi.bank[0];

        Cartridge::cloneState(other);

        if (sameGame && game && multi.game) {
            game->cloneState(*multi.game);
        } else {
            game = multi.game ? multi.game->clone() : nullptr;
        }
    }

    void reset() override
    {
        bank[0] = (bank[0] + 1) % games;
        makeGame();
        if (game) game->reset();
    }

    u8 peek(u16 addr, u8 bus) override
    {
        if (!game) return spy(addr);

        game->setClock(cycle, cpuFrequency);
        return game->peek(addr, bus);
    }

    u8 spy(u16 addr) const override
    {
        return game ? game->spy(addr) : readRom(bank[0], gameSize(), addr & 0xFFF);
    }

    void poke(u16 addr, u8 value) override
    {
        if (!game) return;

        game->setClock(cycle, cpuFrequency);
        game->poke(addr, value);
    }

    void snoop(u16 addr, u8 value, bool write) override
    {
        if (game) game->snoop(addr, value, write);
    }
};

}
