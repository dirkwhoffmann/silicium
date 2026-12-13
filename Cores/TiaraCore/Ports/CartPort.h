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

#include "CartPortTypes.h"
#include "SubComponent.h"
#include "Cartridge.h"

namespace tiara {

class CartPort final : public SubComponent {

    Descriptions descriptions = {{

        .type           = Class::CartPort,
        .name           = "CartPort",
        .description    = "Cartridge port",
        .shell          = "cartridge"
    }};

    Options options = {

    };

    // The attached cartridge (if any)
    std::unique_ptr<Cartridge> cartridge;

    // Describes the attached cartridge
    CartPortInfo traits;


    //
    // Methods
    //

public:

    CartPort(Atari &ref) : SubComponent(ref) { }

    CartPort& operator= (const CartPort& other);


    //
    // Methods from Serializable
    //

public:

    template <class T> void serialize(T& worker)
    {
        if (isResetter(worker)) return;

        worker

        << traits.type
        << traits.sha1
        << traits.title
        << traits.video
        << traits.controller;
    }

    void operator << (SerChecker &worker) override { serialize(worker); if (cartridge) *cartridge << worker; }
    void operator << (SerCounter &worker) override { serialize(worker); if (cartridge) *cartridge << worker; }
    void operator << (SerResetter &worker) override { serialize(worker); if (cartridge) *cartridge << worker; }
    void operator << (SerWriter &worker) override { serialize(worker); if (cartridge) *cartridge << worker; }
    void operator << (SerReader &worker) override;


    //
    // Methods from CoreComponent
    //

public:

    const Descriptions &getDescriptions() const override { return descriptions; }
    void _dump(Category category, std::ostream &os) const override;
    void _didReset(bool hard) override;


    //
    // Analyzing
    //

public:

    // Result of the latest inspection
    utl::Backed<CartPortInfo> info = utl::Backed<CartPortInfo>([this] { return cacheInfo(); });

    CartPortInfo cacheInfo() const;

    // Returns information about the attached cartridge
    const CartPortInfo &getTraits() const { return traits; }


    //
    // Methods from Configurable
    //

public:

    const Options &getOptions() const override { return options; }


    //
    // Managing the cartridge
    //

public:

    bool hasCartridge() const { return cartridge != nullptr; }

    /* Attaches a cartridge. The type is determined by the CartManager. If
     * 'reset' is set, the console is switched off and on again.
     */
    void attachCartridge(const fs::path &path, bool reset = true);
    void attachCartridge(std::span<const u8> image, bool reset = true, const fs::path &path = {});

    // Attaches the built-in test cartridge (see TestCartridge.h)
    void attachTestCartridge();

    // Removes the cartridge
    void detachCartridge();

    /* Writes the image file of the cartridge into a folder and returns the name
     * of the file. For cartridges that aren't listed in the database, the name
     * carries what is known: the title, the TV standard, and the type.
     */
    string exportCartridge(const fs::path &folder) const;

private:

    // Selects the video standard and the controllers that match the cartridge
    void configureConsole();


    //
    // Accessing
    //

public:

    // Returns the number of the selected bank
    isize getBank() const { return cartridge ? cartridge->getBank() : 0; }

    u8 peek(u16 addr);
    u8 spy(u16 addr) const;
    void poke(u16 addr, u8 value) { if (cartridge) cartridge->poke(addr, value); }

    // Lets the cartridge see all accesses, including the ones it is not part of
    void snoop(u16 addr, u8 value, bool write) { if (cartridge) cartridge->snoop(addr, value, write); }
};

}
