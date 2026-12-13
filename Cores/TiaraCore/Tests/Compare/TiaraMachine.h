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

#include "Input.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

/* Provides access to Tiara
 *
 * The console is used without an emulator thread and advances in CPU cycles.
 */
class TiaraMachine {

    std::unique_ptr<struct TiaraImpl> impl;

public:

    // Bus access of the most recent cycle
    uint16_t addr = 0;
    uint8_t data = 0;
    bool write = false;

    // Indicates that the CPU did not access the bus, because RDY was low
    bool stalled = false;

    // Colors drawn in the most recent cycle (0 ... 127)
    uint8_t pixels[3] = { };

    // Position of the first of these pixels
    int x = 0;
    int y = 0;

    // Address of the current instruction
    uint16_t pc = 0;

    // Type of the cartridge (also set if the type is unsupported)
    std::string type;

    // Bank the program starts in
    int bank = 0;

    TiaraMachine();
    ~TiaraMachine();

    // Inserts a cartridge and performs a reset (fails for unsupported types)
    bool insert(const std::vector<uint8_t> &rom, const std::string &path);

    // Indicates whether the CPU has run into an instruction that halts it
    bool isJammed() const;

    // Returns the RGB value (red in the lowest byte) of a color
    uint32_t getRGB(uint8_t color) const;

    // Emulates a single CPU cycle
    void execute();

    // Lets the video chip run for one CPU cycle while all others stand still
    void executeTIA();

    // Returns the horizontal beam position
    int getX() const;

    // Returns the number of completed frames
    long getFrame() const;

    // Sets the registers (A, X, Y, SP, P)
    void setRegisters(const uint8_t (&regs)[5]);

    // Sets the state of the interval timer
    void setTimer(uint8_t value, int counter, int interval, bool expired);

    // Returns the output of a sound channel
    uint8_t getSound(int channel) const;

    // Returns the controllers that match the game
    Controllers getControllers() const;

    // Operates the console switches and the controllers
    void setInput(const Input &input);

    // Disassembles the instruction at an address
    std::string disassemble(uint16_t addr) const;
};
