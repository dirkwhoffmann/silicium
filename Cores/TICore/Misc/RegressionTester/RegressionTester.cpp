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
#include "RegressionTester.h"
#include "Atari.h"
#include "Emulator.h"
#include <fstream>

namespace tiara {

void
RegressionTester::prepare(RegressionScheme scheme)
{
    RegressionSchemeEnum::validate(scheme);

    // Start from the factory settings. This powers the emulator off.
    emulator.revertToDefaultConfig();

    // The fixture decides the video standard, not the cartridge
    emulator.set(Opt::TIA_AUTO_DETECT, false);

    switch (scheme) {

        case RegressionScheme::NTSC:   emulator.set(Opt::TIA_REVISION, (i64)TIARevision::NTSC); break;
        case RegressionScheme::PAL:    emulator.set(Opt::TIA_REVISION, (i64)TIARevision::PAL); break;
        case RegressionScheme::SECAM:  emulator.set(Opt::TIA_REVISION, (i64)TIARevision::SECAM); break;

        default:
            fatalError;
    }

    // Make test runs reproducible
    emulator.set(Opt::MEM_INIT_PATTERN, (i64)RamPattern::ZEROES);

    // Choose a warp source that prevents the GUI from disabling warp mode
    constexpr isize warpSource = 1;

    // Run as fast as possible
    emulator.warpOn(warpSource);
}

void
RegressionTester::run(const std::filesystem::path &path)
{
    // Insert the test cartridge
    cartPort.attachCartridge(path);

    // Run the emulator
    emulator.run();
}

void
RegressionTester::dumpTexture(const std::filesystem::path &path)
{
    /* This function is used for automatic regression testing. It dumps the
     * visible portion of the texture into a file and exits the application.
     * The regression test script picks up the texture and compares it against
     * a previously recorded reference image.
     */
    auto filename = path;

    // Add the target directory if the path is relative
    if (!filename.is_absolute()) filename = screenshotPath / filename;

    // Add a filename extension if none is specified
    if (!filename.has_extension()) filename.replace_extension("raw");

    // Open an output stream
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) throw IOError(IOError::FILE_CANT_CREATE, filename);

    // Dump texture
    dumpTexture(file);
    file.close();

    // Ask the GUI to quit
    msgQueue.put(Msg::ABORT, 0);
}

void
RegressionTester::dumpTexture(std::ostream &os) const
{
    const u32 grey2 = 0xFF222222;
    const u32 grey4 = 0xFF444444;

    auto checkerboard = [&](isize y, isize x) {
        return ((y >> 3) & 1) == ((x >> 3) & 1) ? (const char *)&grey2 : (const char *)&grey4;
    };

    auto buffer = (const u32 *)videoPort.getTexture().pixels.ptr;

    for (isize y = Y1; y < Y2; y++) {

        for (isize x = X1; x < X2; x++) {

            auto *cptr = (y >= y1 && y < y2 && x >= x1 && x < x2) ?
            (const char *)(buffer + y * Tex::width + x) : checkerboard(y, x);

            os.write(cptr, 3);
        }
    }
}

void
RegressionTester::setWatchdog(Cycle cycles)
{
    deadline = cycles > 0 ? cpu.getClock() + cycles : 0;
}

void
RegressionTester::endFrame()
{
    // The run-ahead instance must not terminate the application
    if (objid != 0 || deadline == 0 || cpu.getClock() < deadline) return;

    deadline = 0;
    logmsg(LOG_INFO, "Watchdog triggered: Shutting down the emulator\n");
    msgQueue.put(Msg::ABORT, 1);
}

}
