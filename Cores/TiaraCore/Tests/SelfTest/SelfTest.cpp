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
#include "Tiara.h"
#include "Emulator.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <set>
#include <thread>

/* Self-test of the core
 *
 * The test brings its own cartridge. It checks the interaction of all parts and
 * some details of the chips. The main test for accuracy is TiaraCompare.
 */

using namespace tiara;
namespace fs = std::filesystem;

int failures = 0;

#define EXPECT(expr) \
do { if (!(expr)) { failures++; printf("    FAILED (line %d): %s\n", __LINE__, #expr); } } while (0)

//
// Test program
//

/* The program shows a new picture in each frame:
 *
 *   $80   Frame counter
 *   $81   Joystick directions
 *   $82   Panel switches
 */
const std::vector<u8> program = {

    0x78,                 // F800         SEI
    0xD8,                 // F801         CLD
    0xA2, 0xFF,           // F802         LDX #$FF
    0x9A,                 // F804         TXS
    0xA9, 0x00,           // F805         LDA #$00
    0x95, 0x00,           // F807  clear: STA $00,X
    0xCA,                 // F809         DEX
    0xD0, 0xFB,           // F80A         BNE clear
    0xE6, 0x80,           // F80C  frame: INC $80
    0xA9, 0x02,           // F80E         LDA #$02
    0x85, 0x00,           // F810         STA VSYNC
    0x85, 0x02,           // F812         STA WSYNC
    0x85, 0x02,           // F814         STA WSYNC
    0x85, 0x02,           // F816         STA WSYNC
    0xA9, 0x00,           // F818         LDA #$00
    0x85, 0x00,           // F81A         STA VSYNC
    0xA9, 0x2B,           // F81C         LDA #43
    0x8D, 0x96, 0x02,     // F81E         STA TIM64T
    0xAD, 0x80, 0x02,     // F821         LDA SWCHA
    0x85, 0x81,           // F824         STA $81
    0xAD, 0x82, 0x02,     // F826         LDA SWCHB
    0x85, 0x82,           // F829         STA $82
    0xAD, 0x84, 0x02,     // F82B  wait:  LDA INTIM
    0xD0, 0xFB,           // F82E         BNE wait
    0x85, 0x02,           // F830         STA WSYNC
    0x85, 0x01,           // F832         STA VBLANK
    0xA2, 0xC0,           // F834         LDX #192
    0x8A,                 // F836  line:  TXA
    0x18,                 // F837         CLC
    0x65, 0x80,           // F838         ADC $80
    0x85, 0x09,           // F83A         STA COLUBK
    0x85, 0x1B,           // F83C         STA GRP0
    0x49, 0xFF,           // F83E         EOR #$FF
    0x85, 0x06,           // F840         STA COLUP0
    0x85, 0x10,           // F842         STA RESP0
    0x85, 0x02,           // F844         STA WSYNC
    0xCA,                 // F846         DEX
    0xD0, 0xED,           // F847         BNE line
    0xA9, 0x02,           // F849         LDA #$02
    0x85, 0x01,           // F84B         STA VBLANK
    0xA2, 0x1E,           // F84D         LDX #30
    0x85, 0x02,           // F84F  over:  STA WSYNC
    0xCA,                 // F851         DEX
    0xD0, 0xFB,           // F852         BNE over
    0x4C, 0x0C, 0xF8      // F854         JMP frame
};

std::vector<u8>
makeRom(isize size)
{
    std::vector<u8> result(size, 0xEA);

    // The program starts at $F800, which is the second half of a 4K cartridge
    std::copy(program.begin(), program.end(), result.end() - 2048);

    for (isize i = 6; i > 0; i -= 2) { result[size - i] = 0x00; result[size - i + 1] = 0xF8; }
    return result;
}

const fs::path folder = fs::temp_directory_path() / "TiaraSelfTest";

//
// Helpers
//

struct Machine {

    Tiara tiara;
    std::stringstream output;

    Machine()
    {
        static auto callback = [](const void *, Message, std::exception_ptr) { };
        tiara.launch(this, callback);
        tiara.setShellStream(output);
        tiara.set(Opt::ATARI_RUN_AHEAD, 0);
    }
    ~Machine() { tiara.halt(); }

    i64 frame() { i64 result = 0; tiara.call([&](Atari &a) { result = a.frame; }); return result; }
    u64 checksum() { u64 result = 0; tiara.call([&](Atari &a) { result = a.checksum(true); }); return result; }
    u8 ram(u16 addr) { u8 result = 0; tiara.call([&](Atari &a) { result = a.mem.spy(addr); }); return result; }

    // Waits for a condition
    bool wait(const std::function<bool()> &func)
    {
        for (int i = 0; i < 500; i++) {

            if (func()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return false;
    }
    bool waitForFrames(i64 count) { auto stop = frame() + count; return wait([&]() { return frame() >= stop; }); }
};

u64
fingerprint(const Texture &texture)
{
    return utl::Hashable::fnv64((const u8 *)texture.pixels.ptr, texture.pixels.size * isize(sizeof(Texel)));
}

// Runs the emulator without a thread
struct Bench {

    Emulator emulator;
    Atari atari = Atari(emulator, 0);

    Bench()
    {
        atari.initialize();
        atari.resetConfig();
        atari.set(Opt::MEM_INIT_PATTERN, i64(RamPattern::ZEROES));
        atari.cartPort.attachCartridge(std::span<const u8>(makeRom(2048)), false, "");
        atari.powerOn();
    }
    void run(isize frames)
    {
        // Execute until the target frame has been reached
        for (auto stop = atari.frame + frames; atari.frame < stop; ) atari.executeCycle();
    }
};

//
// Tests
//

void
testWithoutCartridge()
{
    Machine m;

    EXPECT(m.tiara.isLaunched());
    EXPECT(!m.tiara.isPoweredOn());

    m.tiara.run();
    EXPECT(m.tiara.isPoweredOn());
    EXPECT(m.tiara.isRunning());

    m.tiara.pause();
    EXPECT(m.tiara.isPaused());
    EXPECT(m.tiara.isPoweredOn());

    m.tiara.hardReset();

    // A snapshot brings back the same state
    auto before = m.checksum();
    auto snapshot = m.tiara.takeSnapshot();
    m.tiara.call([](Atari &a) { a.mem.poke(0x80, 0x55); });
    EXPECT(m.checksum() != before);
    m.tiara.loadSnapshot(*snapshot);
    EXPECT(m.checksum() == before);

    m.tiara.powerOff();
    EXPECT(!m.tiara.isPoweredOn());

    // Snapshots can't be taken while the console is off or the file is broken
    m.tiara.powerOn();
    auto broken = *m.tiara.takeSnapshot();
    broken.data.ptr[0] = '?';
    bool thrown = false;
    try { m.tiara.loadSnapshot(broken); } catch (std::exception &) { thrown = true; }
    EXPECT(thrown);
}

void
testRunPause()
{
    for (isize size : { 2048, 4096 }) {

        Machine m;
        auto path = folder / ("test" + std::to_string(size) + ".a26");
        auto rom = makeRom(size);
        std::ofstream(path, std::ios::binary).write((const char *)rom.data(), size);

        m.tiara.attachCartridge(path);
        m.tiara.run();
        EXPECT(m.waitForFrames(20));
        EXPECT(m.ram(0x80) > 0);

        m.tiara.pause();
        auto frame = m.frame();
        auto checksum = m.checksum();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        EXPECT(m.frame() == frame);
        EXPECT(m.checksum() == checksum);

        m.tiara.run();
        EXPECT(m.waitForFrames(5));

        m.tiara.detachCartridge();
        m.tiara.powerOff();
    }
}

void
testPicture()
{
    Bench b;

    // Each frame looks different
    std::set<u64> pictures;
    b.run(5);
    for (isize i = 0; i < 10; i++) {

        auto counter = b.atari.mem.spy(0x80);
        b.run(1);
        EXPECT(b.atari.mem.spy(0x80) == u8(counter + 1));
        pictures.insert(fingerprint(b.atari.tia.getStableBuffer()));
    }
    EXPECT(pictures.size() == 10);

    // A frame consists of 261 lines with 76 cycles each
    auto clock = b.atari.cpu.clock;
    b.run(10);
    EXPECT(b.atari.cpu.clock - clock == 10 * 261 * 76);
}

void
testChips()
{
    Bench b;
    auto &a = b.atari;
    auto &tia = a.tia;
    auto &mem = a.mem;

    auto poke = [&](TIARegister reg, u8 value) { mem.poke(u16(reg), value); tia.execute(); };
    auto lines = [&](isize count) { for (isize i = 0; i < count * 76; i++) tia.execute(); };

    b.run(2);

    // The TIA only drives the upper two bits. The others keep their value.
    mem.poke(0x90, 0x55);
    EXPECT(mem.peek(0x90) == 0x55);
    EXPECT((mem.peek(0x08) & 0x3F) == 0x15);
    mem.poke(0x90, 0xFF);
    EXPECT(mem.peek(0x0E) == 0x3F);

    // Reading INSTAT does not clear the timer flag, but reading INTIM does
    mem.poke(0x294, 0x01);
    for (isize i = 0; i < 4; i++) a.pia.execute();
    EXPECT(mem.peek(0x285) & 0x80);
    EXPECT(mem.peek(0x285) & 0x80);
    mem.peek(0x284);
    EXPECT(!(mem.peek(0x285) & 0x80));

    // Graphics data reaches the player with a delay
    poke(TIA_GRP0, 0x12);
    mem.poke(TIA_GRP0, 0x34);
    EXPECT(tia.spy(TIA_GRP0) == 0x12);
    tia.execute();
    EXPECT(tia.spy(TIA_GRP0) == 0x34);

    // RSYNC starts a new line
    while (tia.getX() < 100 || tia.getX() > 110) tia.execute();
    auto y = tia.getY();
    poke(TIA_RSYNC, 0);
    tia.execute();
    EXPECT(tia.getX() < 10);
    EXPECT(tia.getY() == y + 1);

    // In score mode, both halves of the playfield use the colors of the players
    auto color = [&](isize x) {

        lines(2);
        return tia.getWorkingBuffer().pixels.ptr[(tia.getY() - 1) * Texture::width + x];
    };

    for (auto reg : { TIA_VBLANK, TIA_GRP0, TIA_GRP1, TIA_VDELP0, TIA_VDELP1 }) poke(reg, 0);
    for (auto reg : { TIA_PF0, TIA_PF1, TIA_PF2 }) poke(reg, 0xFF);
    poke(TIA_COLUP0, 0x24);
    poke(TIA_COLUP1, 0x46);
    poke(TIA_COLUPF, 0x68);

    poke(TIA_CTRLPF, 0x02);
    EXPECT(color(100) == a.monitor.getColor(0x24 >> 1));
    EXPECT(color(200) == a.monitor.getColor(0x46 >> 1));

    // The priority bit overrides the score mode
    poke(TIA_CTRLPF, 0x06);
    EXPECT(color(100) == a.monitor.getColor(0x68 >> 1));
    EXPECT(color(200) == a.monitor.getColor(0x68 >> 1));
}

void
testSnapshots()
{
    Machine m;
    auto rom = makeRom(2048);
    auto path = folder / "snapshot.a26";
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), 2048);

    m.tiara.attachCartridge(path);
    m.tiara.run();
    EXPECT(m.waitForFrames(10));
    m.tiara.pause();

    auto frame = m.frame();
    auto checksum = m.checksum();

    for (auto compressor : { Compressor::NONE, Compressor::GZIP, Compressor::RLE2, Compressor::RLE3, Compressor::LZ4 }) {

        // Save the snapshot to disk
        auto file = folder / "test.TIASNAP";
        fs::remove(file);
        m.tiara.takeSnapshot(compressor)->writeToFile(file);

        m.tiara.run();
        EXPECT(m.waitForFrames(5));
        m.tiara.pause();
        EXPECT(m.checksum() != checksum);

        // Load it into the same machine
        m.tiara.loadSnapshot(Snapshot(file));
        EXPECT(m.frame() == frame);
        EXPECT(m.checksum() == checksum);

        // Load it into a machine without a cartridge
        Machine other;
        other.tiara.powerOn();
        other.tiara.loadSnapshot(Snapshot(file));
        EXPECT(other.checksum() == checksum);
        other.tiara.run();
        EXPECT(other.waitForFrames(5));
    }
}

void
testDeterminism()
{
    // Cloned and restored machines behave exactly like the original
    Bench a, b, c;

    a.run(20);
    b.atari = a.atari;
    EXPECT(b.atari == a.atari);

    c.run(3);
    c.atari.loadSnapshot(*a.atari.takeSnapshot(Compressor::NONE));
    EXPECT(c.atari == a.atari);

    for (isize i = 0; i < 20; i++) {

        // Stop in the middle of a frame from time to time
        for (isize j = 0; j < i * 777; j++) {

            a.atari.executeCycle();
            b.atari.executeCycle();
            c.atari.executeCycle();
        }
        a.run(1); b.run(1); c.run(1);

        EXPECT(b.atari == a.atari);
        EXPECT(c.atari == a.atari);
        EXPECT(fingerprint(b.atari.tia.getStableBuffer()) == fingerprint(a.atari.tia.getStableBuffer()));
        EXPECT(fingerprint(c.atari.tia.getStableBuffer()) == fingerprint(a.atari.tia.getStableBuffer()));
    }
}

void
testInput()
{
    Machine m;
    auto rom = makeRom(2048);
    auto path = folder / "input.a26";
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), 2048);

    m.tiara.attachCartridge(path);
    m.tiara.run();
    EXPECT(m.wait([&]() { return m.ram(0x81) == 0xFF; }));

    // The left joystick uses the upper four bits (right, left, down, up)
    m.tiara.joystickAsync(PORT_1, GamePadAction::PULL_UP);
    EXPECT(m.wait([&]() { return m.ram(0x81) == 0xEF; }));
    m.tiara.joystickAsync(PORT_1, GamePadAction::RELEASE_XY);
    m.tiara.joystickAsync(PORT_2, GamePadAction::PULL_RIGHT);
    EXPECT(m.wait([&]() { return m.ram(0x81) == 0xF7; }));
    m.tiara.joystickAsync(PORT_2, GamePadAction::RELEASE_XY);
    EXPECT(m.wait([&]() { return m.ram(0x81) == 0xFF; }));

    auto switches = m.ram(0x82);
    m.tiara.setSwitchAsync(PanelSwitch::SELECT, true);
    EXPECT(m.wait([&]() { return m.ram(0x82) == (switches & ~0x02); }));
    m.tiara.setSwitchAsync(PanelSwitch::SELECT, false);
    EXPECT(m.wait([&]() { return m.ram(0x82) == switches; }));
}

void
testRunAhead()
{
#ifndef NDEBUG
    // Let the emulator compare both instances after each cloning
    RUA_CHECKSUM = true;
    RUA_ON_STEROIDS = true;
#endif

    Machine m;
    auto rom = makeRom(2048);
    auto path = folder / "runahead.a26";
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), 2048);

    m.tiara.attachCartridge(path);

    for (isize frames : { 1, 3, 0, -2 }) {

        m.tiara.set(Opt::ATARI_RUN_AHEAD, frames);
        m.tiara.run();
        EXPECT(m.waitForFrames(20));
        EXPECT(m.tiara.isRunning());
        m.tiara.pause();
    }

#ifndef NDEBUG
    RUA_CHECKSUM = false;
    RUA_ON_STEROIDS = false;
#endif
}

int
main()
{
    fs::create_directories(folder);

    auto test = [&](const char *name, void (*func)()) {

        printf("%s\n", name);
        fflush(stdout);

        try { func(); } catch (std::exception &e) {

            failures++;
            printf("    FAILED: %s\n", e.what());
        }
    };

    test("Without a cartridge", testWithoutCartridge);
    test("Run and pause", testRunPause);
    test("Picture", testPicture);
    test("Chips", testChips);
    test("Snapshots", testSnapshots);
    test("Determinism", testDeterminism);
    test("Input", testInput);
    test("Run-ahead", testRunAhead);

    fs::remove_all(folder);

    printf(failures ? "%d checks failed\n" : "All tests passed\n", failures);
    return failures ? 1 : 0;
}
