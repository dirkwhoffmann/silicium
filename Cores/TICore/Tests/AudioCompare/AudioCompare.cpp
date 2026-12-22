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

/* Records the audio output of the core, to verify that a change to the audio
 * code does not alter it:
 *
 *     TiaraAudioCompare <folder> [cartridge ...] (before the change, into "before")
 *     TiaraAudioCompare <folder> [cartridge ...] (after the change, into "after")
 *     diff before/hashes.txt after/hashes.txt
 *
 * Without a cartridge, the built-in test cartridge plays a square wave.
 *
 * Both runs must use the same build type and the same compiler.
 */

#include "tiaraconfig.h"
#include "Tiara.h"
#include "Emulator.h"
#include "AudioRecorder.h"

using namespace tiara;

int main(int argc, char **argv)
{
    if (argc < 2) { printf("Usage: %s <folder> [cartridge ...]\n", argv[0]); return 1; }

    AudioRecorder rec(argv[1]);
    const char *names[] = { "none", "nearest", "linear", "average" };
    const int media = argc > 2 ? argc - 2 : 1;

    for (int method = 0; method < 4; method++) for (int nr = 0; nr < media; nr++) {

        Emulator emu; emu.initialize();
        emu.set(Opt::HOST_SAMPLE_RATE, 48000);
        emu.set(Opt::AUD_ASR, 0);
        emu.set(Opt::AUD_SAMPLING, method);
        emu.set(Opt::AUD_PAN0, -60);
        emu.set(Opt::AUD_PAN1, 80);
        emu.set(Opt::AUD_VOL1, 70);
        emu.set(Opt::MEM_INIT_PATTERN, i64(RamPattern::ZEROES));

        if (argc > 2) {
            emu.main.cartPort.attachCartridge(std::filesystem::path(argv[2 + nr]), false);
        } else {
            emu.main.cartPort.attachTestCartridge();
        }
        emu.main.powerOn(); emu.state = ExecState::RUNNING; emu.main.run();

        if (argc <= 2) {

            rec.frames(emu, 10);
            emu.main.mem.poke(TIA_AUDC0, 4);
            emu.main.mem.poke(TIA_AUDF0, 15);
            emu.main.mem.poke(TIA_AUDV0, 8);
        }

        rec.frames(emu, 200);
        emu.set(Opt::AUD_VOL_L, 90); rec.frames(emu, 60);
        emu.main.unfocus(); rec.frames(emu, 90);
        emu.main.focus(); rec.frames(emu, 90);
        emu.main.warpOn(); rec.frames(emu, 30);
        emu.main.warpOff(); rec.frames(emu, 90);
        rec.save("tiara-" + std::to_string(nr) + "-" + names[method]);
    }
    return 0;
}
