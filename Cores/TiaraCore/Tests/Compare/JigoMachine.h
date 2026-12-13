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

/* Provides access to Jigo2600
 *
 * The wrapper keeps both emulators apart, because their header files can't be
 * included at the same time.
 */
class JigoMachine {

    std::unique_ptr<struct JigoImpl> impl;

public:

    // Bus access of the most recent cycle
    uint16_t addr = 0;
    uint8_t data = 0;
    bool write = false;

    // Indicates that the CPU repeated the previous read, because RDY was low
    bool stalled = false;

    // Colors drawn in the most recent cycle (0 ... 127)
    uint8_t pixels[3] = { };

    JigoMachine();
    ~JigoMachine();

    /* Inserts a cartridge and performs a reset (fails for unsupported types).
     * 'bank' is the bank the program starts in.
     */
    bool insert(const std::vector<uint8_t> &rom, const std::string &type, int bank);

    // Emulates a single CPU cycle
    void execute();

    // Returns the horizontal beam position
    int getX() const;

    // Returns the registers (A, X, Y, SP, P)
    void getRegisters(uint8_t (&regs)[5]) const;

    // Returns the state of the interval timer
    void getTimer(uint8_t &value, int &counter, int &interval, bool &expired) const;

    // Returns the output of a sound channel
    uint8_t getSound(int channel) const;

    // Operates the console switches and the controllers
    void setInput(const Input &input);
};
