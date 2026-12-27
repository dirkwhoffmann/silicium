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
#include "Carts/CartDetector.h"
#include <chrono>
#include <cmath>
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

// The name is unique, because several test runs may be active at once
const fs::path folder = fs::temp_directory_path() / ("TiaraSelfTest-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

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
    for (isize i = 0; i < 4; i++) a.processEvents(++a.cpu.clock);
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
testCartridges()
{
    std::unique_ptr<Cartridge> cart;

    // Each byte contains the number of the 1 KB block it belongs to
    auto insert = [&](CartType type, isize size) {

        std::vector<u8> rom(size);
        for (isize i = 0; i < size; i++) rom[i] = u8(i >> 10);

        cart = Cartridge::make(type, rom);
        cart->reset();
    };

    // Performs a bus access like class Memory
    auto peek = [&](u16 addr, u8 bus = 0) {

        u8 result = addr & 0x1000 ? cart->peek(addr, bus) : bus;
        cart->snoop(addr, result, false);
        return result;
    };
    auto poke = [&](u16 addr, u8 value) {

        if (addr & 0x1000) cart->poke(addr, value);
        cart->snoop(addr, value, true);
    };

    // Types with 4 KB banks and one hotspot per bank
    struct { CartType type; isize banks; u16 hotspot; isize ram; } list[] = {

        { CartType::A26_4KSC,  1, 0x1FF8, 128 },
        { CartType::A26_F8,    2, 0x1FF8, 0   }, { CartType::A26_F8SC, 2,  0x1FF8, 128 },
        { CartType::A26_FA,    3, 0x1FF8, 256 },
        { CartType::A26_F6,    4, 0x1FF6, 0   }, { CartType::A26_F6SC, 4,  0x1FF6, 128 },
        { CartType::A26_F4,    8, 0x1FF4, 0   }, { CartType::A26_F4SC, 8,  0x1FF4, 128 },
        { CartType::A26_EF,   16, 0x1FE0, 0   }, { CartType::A26_EFSC, 16, 0x1FE0, 128 },
        { CartType::A26_DF,   32, 0x1FC0, 0   }, { CartType::A26_DFSC, 32, 0x1FC0, 128 },
        { CartType::A26_BF,   64, 0x1F80, 0   }, { CartType::A26_BFSC, 64, 0x1F80, 128 }
    };

    for (auto &it : list) {

        insert(it.type, it.banks * 4096);

        for (isize i = it.banks - 1; i >= 0; i--) {

            // Both read and write accesses switch the bank. Looking at it doesn't.
            if (i % 2) peek(u16(it.hotspot + i)); else poke(u16(it.hotspot + i), 0);
            cart->spy(it.hotspot);
            EXPECT(peek(0x1400) == u8(4 * i + 1));
            EXPECT(cart->getBank() == i);
        }
        if (it.ram) {

            // The RAM doesn't depend on the bank
            poke(0x1001, 0x55);
            peek(u16(it.hotspot + it.banks - 1));
            EXPECT(peek(u16(0x1001 + it.ram)) == 0x55);

            // Writing to the area for reading has no effect
            poke(u16(0x1001 + it.ram), 0x66);
            EXPECT(peek(u16(0x1001 + it.ram)) == 0x55);

            // Reading from the area for writing stores the value on the data bus
            peek(0x1001, 0x77);
            EXPECT(peek(u16(0x1001 + it.ram)) == 0x77);
        }
    }

    // Parker Brothers: Four areas with 1 KB
    insert(CartType::A26_E0, 8192);
    peek(0x1FE3); poke(0x1FEC, 0); peek(0x1FF5);
    EXPECT(peek(0x1000) == 3 && peek(0x1400) == 4 && peek(0x1800) == 5 && peek(0x1C00) == 7);

    // M-Network: 2 KB Rom or 1 KB RAM, followed by 256 bytes of RAM
    insert(CartType::A26_E7, 16384);
    peek(0x1FE5);
    EXPECT(peek(0x1000) == 10 && peek(0x1400) == 11 && peek(0x1A00) == 14 && peek(0x1C00) == 15);
    peek(0x1FE7);
    poke(0x13FF, 0x11);
    EXPECT(peek(0x17FF) == 0x11);
    for (u16 i = 0; i < 4; i++) { peek(u16(0x1FE8 + i)); poke(0x1800, u8(0x20 + i)); }
    for (u16 i = 0; i < 4; i++) { peek(u16(0x1FE8 + i)); EXPECT(peek(0x1900) == u8(0x20 + i)); }
    EXPECT(peek(0x17FF) == 0x11);

    // Smaller cartridges lack the first banks
    insert(CartType::A26_E7, 8192);
    EXPECT(peek(0x1000) == 0 && peek(0x1A00) == 6);
    for (u16 i = 0; i < 3; i++) { peek(u16(0x1FE4 + i)); EXPECT(peek(0x1000) == 2 * i); }
    peek(0x1FE1); EXPECT(peek(0x1000) == 4);
    peek(0x1FE7); poke(0x1000, 0x12); EXPECT(peek(0x1400) == 0x12);
    insert(CartType::A26_E7, 12288);
    EXPECT(peek(0x1000) == 0 && peek(0x1A00) == 10);
    for (u16 i = 0; i < 7; i++) { peek(u16(0x1FE0 + i)); EXPECT(peek(0x1000) == 2 * (i < 2 ? i : i - 2)); }

    // Activision: The byte that follows an access to 01FE selects the bank
    insert(CartType::A26_FE, 8192);
    poke(0x01FE, 0x12); peek(0x1000, 0); peek(0x0080, 0xD0);
    EXPECT(peek(0x1400) == 1 + 4);
    peek(0x01FE, 0x12); peek(0x01FF, 0xF0);
    EXPECT(peek(0x1400) == 1);

    // Tigervision: 2 KB banks, selected by writing to a TIA address
    for (isize size : { 8192, 32768 }) {

        insert(CartType::A26_3F, size);
        poke(0x003F, 2);
        peek(0x003F, 1);
        poke(0x0040, 1);
        EXPECT(peek(0x1000) == 4 && peek(0x1800) == u8(size / 1024 - 2));
    }
    insert(CartType::A26_3E, 8192);
    poke(0x003E, 31); poke(0x1400, 0x33);
    poke(0x003E, 0);  poke(0x1400, 0x44);
    poke(0x003E, 31); EXPECT(peek(0x1000) == 0x33);
    poke(0x003F, 1);  EXPECT(peek(0x1000) == 2);

    // 3E+: Four areas with 1 KB Rom or 512 bytes of RAM
    insert(CartType::A26_3EP, 65536);
    EXPECT(peek(0x1000) == 0 && peek(0x1C00) == 0);
    for (isize i = 0; i < 4; i++) poke(0x003F, u8(i << 6 | (60 + i)));
    for (isize i = 0; i < 4; i++) EXPECT(peek(u16(0x1000 + i * 0x400)) == 60 + i);
    for (isize i = 0; i < 4; i++) { poke(0x003E, u8(i << 6 | (10 + i))); poke(u16(0x13FF + i * 0x400), u8(0x80 + i)); }
    for (isize i = 0; i < 4; i++) { poke(0x003E, u8(0x40 | (10 + i))); EXPECT(peek(0x15FF) == 0x80 + i); }
    poke(0x15FF, 0x11); EXPECT(peek(0x15FF) == 0x83);
    peek(0x003F, 0x45); EXPECT(peek(0x15FF) == 0x83);
    poke(0x003F, 0x45); EXPECT(peek(0x15FF) == 5);

    // FA2: 4 KB banks, 256 bytes of RAM, and flash memory
    for (isize size : { 24, 28, 29, 32 }) {

        insert(CartType::A26_FA2, size * 1024);
        const auto first = size > 28 ? 1 : 0;
        for (isize i = size == 24 ? 5 : 6; i >= 0; i--) { peek(u16(0x1FF5 + i)); EXPECT(peek(0x1400) == u8(4 * i + 1 + first)); }
        if (size == 24) { peek(0x1FFB); EXPECT(cart->getBank() == 0); }
    }
    cart->setClock(0, 1000000);
    poke(0x1005, 0x99); poke(0x10FF, 2);
    EXPECT(peek(0x1FF4) & 0x40);
    cart->setClock(100000, 1000000); EXPECT(peek(0x1FF4) & 0x40);
    cart->setClock(101010, 1000000); EXPECT(!(peek(0x1FF4) & 0x40) && peek(0x11FF) == 0);
    cart->reset();
    EXPECT(peek(0x1105) == 0);
    poke(0x10FF, 1); peek(0x1FF4);
    cart->setClock(102000, 1000000); EXPECT(!(peek(0x1FF4) & 0x40) && peek(0x11FF) == 0);
    EXPECT(peek(0x1105) == 0x99);

    // CommaVid: 1 KB RAM and 2 KB Rom
    insert(CartType::A26_CV, 2048);
    poke(0x1402, 0x44);
    EXPECT(peek(0x1002) == 0x44 && peek(0x1802) == 0 && peek(0x1C02) == 1);

    // UA Limited, Digivision (in reverse order), EconoBanking
    insert(CartType::A26_UA, 8192);
    EXPECT(cart->getBank() == 0);
    peek(0x0240); EXPECT(peek(0x1000) == 4);
    peek(0x0220); EXPECT(peek(0x1000) == 0);
    peek(0x02A0); EXPECT(peek(0x1000) == 4);
    peek(0x02C0); EXPECT(peek(0x1000) == 0);
    insert(CartType::A26_0840, 8192);
    poke(0x0840, 0); EXPECT(peek(0x1000) == 4);
    peek(0x0800); EXPECT(peek(0x1000) == 0);
    insert(CartType::A26_0FA0, 8192);
    EXPECT(peek(0x1000) == 4);
    peek(0x0FA0); EXPECT(peek(0x1000) == 0);
    peek(0x1FC0); EXPECT(peek(0x1000) == 0);
    poke(0x0FC0, 0); EXPECT(peek(0x1000) == 4);

    // Megaboy: Each access to the hotspot selects the next bank
    insert(CartType::A26_F0, 65536);
    for (isize i = 1; i <= 16; i++) { peek(0x1FF0); EXPECT(peek(0x1000) == u8(4 * (i % 16))); }

    // 32 in 1: Each reset selects the next game
    insert(CartType::A26_32IN1, 65536);
    for (isize i = 0; i <= 32; i++) { EXPECT(peek(0x1000) == u8(2 * (i % 32))); cart->reset(); }

    // The same applies to all other cartridges with small games
    for (auto &[type, games] : { std::pair { CartType::A26_2IN1, 2 }, { CartType::A26_4IN1, 4 }, { CartType::A26_8IN1, 8 } }) {

        for (isize kb : { 2, 4 }) {

            insert(type, games * kb * 1024);
            for (isize i = 0; i <= games; i++) { EXPECT(peek(0x1000) == u8(kb * (i % games))); cart->reset(); }
        }
    }

    // Large games switch banks. The first one is of type F8, the second one of type 0FA0
    {
        std::vector<u8> rom(16384);
        for (isize i = 0; i < 16384; i++) rom[i] = u8(i >> 10);
        const u8 f8[] = { 0xAD, 0xF8, 0xFF, 0xAD, 0xF9, 0xFF };
        const u8 fa0[] = { 0x2C, 0xA0, 0x0F, 0x2C, 0xC0, 0xEF };
        rom[0x10] = 0xFF; // Rules out a Super Chip
        std::copy(std::begin(f8), std::end(f8), rom.begin() + 0x100);
        std::copy(std::begin(fa0), std::end(fa0), rom.begin() + 0x2100);
        cart = Cartridge::make(CartType::A26_2IN1, rom);

        cart->reset();
        peek(0x1FF8); EXPECT(peek(0x1000) == 0);
        peek(0x1FF9); EXPECT(peek(0x1000) == 4);
        peek(0x0FA0); EXPECT(peek(0x1000) == 4);
        auto copy = cart->clone();
        cart->reset();
        peek(0x0FA0); EXPECT(peek(0x1000) == 8);
        peek(0x0FC0); EXPECT(peek(0x1000) == 12);
        peek(0x1FF8); EXPECT(peek(0x1000) == 12);

        // Copying the state also changes the game
        cart->cloneState(*copy);
        EXPECT(peek(0x1000) == 4);
        peek(0x1FF8); EXPECT(peek(0x1000) == 0);
        EXPECT(copy->spy(0x1000) == 4);
    }

    // Supercharger: Images with two loads, each byte contains the page and the load
    auto insertTape = [&](u8 nr1, u8 nr2) {

        std::vector<u8> rom(2 * 8448);
        for (isize l = 0; l < 2; l++) {

            for (isize i = 0; i < 0x1800; i++) rom[l * 8448 + i] = u8((l + 1) << 5 | i >> 8);

            auto *header = rom.data() + l * 8448 + 0x2000;
            header[0] = u8(0x23 + l);
            header[1] = 0xF1;
            header[2] = 0x0B;
            header[3] = 24;
            header[5] = l ? nr2 : nr1;
            for (isize i = 0; i < 24; i++) header[0x10 + i] = u8(i % 8 << 2 | i / 8);
        }
        cart = Cartridge::make(CartType::A26_AR, rom);
        cart->reset();
    };
    auto control = [&](u8 value) { peek(u16(0x1000 | value)); peek(0x1FF8); };

    // The Rom is visible after switching on. It finds the loads by number.
    insertTape(0, 5);
    EXPECT(peek(0x1FFC) == 0x03 && peek(0x1FFD) == 0xF8);
    EXPECT(peek(0x1909) == 0x80);
    EXPECT(peek(0x1900) == 0x00 && peek(0x1A07) == 0x23 && peek(0x1A08) == 0xF1);
    EXPECT(peek(0x1905) == 0x00 && peek(0x1A07) == 0x24 && peek(0x1A02) == 0x0B);

    // Control register: All combinations of banks (3 = Rom)
    isize lower[] = { 2, 0, 2, 0, 2, 1, 2, 1 }, upper[] = { 3, 3, 0, 2, 3, 3, 1, 2 };
    for (isize i = 0; i < 8; i++) {

        control(u8(i << 2));
        EXPECT(peek(0x1100) == u8(0x41 + 8 * lower[i]));
        EXPECT(peek(0x1D00) == (upper[i] == 3 ? 0x00 : u8(0x45 + 8 * upper[i])));
    }

    // The fifth change of the address writes the data register. Others don't.
    for (isize changes = 3; changes <= 7; changes++) {

        for (bool enabled : { false, true }) {

            insertTape(0, 5);
            peek(0x1900);
            control(enabled ? 0x0E : 0x0C);
            peek(0x1099);
            for (isize i = 1; i < changes; i++) { peek(u16(0x80 + i)); peek(u16(0x80 + i)); }
            peek(0x1234);
            EXPECT(cart->spy(0x1234) == (enabled && changes == 5 ? 0x99 : 0x22));
        }
    }

    // If all parts have the same number, each reset loads the next one
    insertTape(0, 0);
    for (isize i = 0; i < 4; i++) { peek(0x1900); EXPECT(peek(0x1A07) == u8(0x23 + i % 2)); cart->reset(); }

    // The first part loads the second one, which stores a value in console RAM
    {
        std::vector<u8> tape(2 * 8448);
        const u8 part1[] = { 0xCD, 0x00, 0xF0, 0xCD, 0xF8, 0xFF, 0xA9, 0x05, 0x85, 0xFA, 0x4C, 0x00, 0xF8 };
        const u8 part2[] = { 0xA9, 0x42, 0x85, 0xA5, 0x4C, 0x04, 0xF1 };

        for (isize l = 0; l < 2; l++) {

            auto *load = tape.data() + l * 8448, *header = load + 0x2000;
            if (l) std::copy(std::begin(part2), std::end(part2), load);
            else std::copy(std::begin(part1), std::end(part1), load);
            header[1] = 0xF1;
            header[2] = 0x09;
            header[3] = 1;
            header[5] = l ? 5 : 0;
            header[0x10] = 1 << 2 | 2;
        }

        Bench a;
        a.atari.cartPort.attachCartridge(std::span<const u8>(tape), false, "");
        EXPECT(a.atari.cartPort.cacheInfo().type == CartType::A26_AR);
        a.atari.powerOn();
        for (isize i = 0; i < 10000; i++) a.atari.executeCycle();
        EXPECT(a.atari.mem.spy(0xA5) == 0x42);
        EXPECT(a.atari.mem.spy(0x80) == 0x09);

        // Snapshots and clones contain the state of the cartridge
        Bench b;
        auto snapshot = a.atari.takeSnapshot(Compressor::NONE);
        b.atari = a.atari;
        EXPECT(b.atari == a.atari);
        b.atari.hardReset();
        EXPECT(!(b.atari == a.atari));
        b.atari.loadSnapshot(*snapshot);
        EXPECT(b.atari.cartPort == a.atari.cartPort);
    }

    // Snapshots of all new types. The images are distinguished by a program that uses the hotspots
    {
        using retro::vault::CartDetector;

        struct { CartType type; isize kb; std::vector<u8> code; } types[] = {

            { CartType::A26_0FA0, 8,  { 0x2C, 0xA0, 0x0F, 0x2C, 0xC0, 0x0F } },
            { CartType::A26_E7,   8,  { 0xAD, 0xE4, 0xFF, 0xAD, 0xE7, 0xFF } },
            { CartType::A26_E7,   12, { 0xAD, 0xE0, 0xFF, 0xAD, 0xE7, 0xFF, 0xAD, 0xE8, 0xFF } },
            { CartType::A26_FA,   12, { 0xAD, 0xF8, 0xFF, 0xAD, 0xF9, 0xFF } },
            { CartType::A26_3EP,  16, { 'T', 'J', '3', 'E' } },
            { CartType::A26_FA2,  24, { } },
            { CartType::A26_FA2,  28, { } },
            { CartType::A26_FA2,  29, { } },
            { CartType::A26_FA2,  32, { } }
        };

        for (auto &it : types) {

            // Endless loop in each 1 KB block. Everything behind 29 KB is empty
            std::vector<u8> image(it.kb * 1024);
            for (isize i = 0; i < std::min(it.kb, isize(29)); i++) {

                const u8 loop[] = { 0xE6, 0x80, 0x4C, 0x00, 0xF0 }, vector[] = { 0x00, 0xF0 };
                std::copy(std::begin(loop), std::end(loop), image.begin() + i * 1024);
                std::copy(it.code.begin(), it.code.end(), image.begin() + i * 1024 + 0x20);
                std::copy(std::begin(vector), std::end(vector), image.begin() + i * 1024 + 0x3FC);
            }
            EXPECT(CartDetector(image).detect() == it.type);

            Bench a, b;
            a.atari.cartPort.attachCartridge(std::span<const u8>(image), false, "");
            a.atari.powerOn();
            for (isize i = 0; i < 1000; i++) a.atari.executeCycle();

            // Put the cartridge into a state that differs from the initial one
            for (int addr : { 0x003E, 0x0FA0, 0x1000, 0x1FE5, 0x1FE9, 0x1FF6 }) a.atari.mem.poke(u16(addr), 0x41);

            auto snapshot = a.atari.takeSnapshot(Compressor::NONE);
            b.atari.loadSnapshot(*snapshot);
            EXPECT(b.atari.cartPort == a.atari.cartPort);
            b.atari.hardReset();
            EXPECT(!(b.atari.cartPort == a.atari.cartPort));
            b.atari = a.atari;
            EXPECT(b.atari == a.atari);
        }

        // The type of a file with several games is given by the extension
        std::vector<u8> image(16384);
        Bench a, b;
        a.atari.cartPort.attachCartridge(std::span<const u8>(image), true, "test.2in1");
        EXPECT(a.atari.cartPort.cacheInfo().type == CartType::A26_2IN1);
        a.atari.mem.peek(0x1FF8);
        auto snapshot = a.atari.takeSnapshot(Compressor::NONE);
        b.atari.loadSnapshot(*snapshot);
        EXPECT(b.atari.cartPort == a.atari.cartPort);
        b.atari = a.atari;
        EXPECT(b.atari == a.atari);
        b.atari.hardReset();
        EXPECT(!(b.atari.cartPort == a.atari.cartPort));
    }

    // Without a reset vector in the second bank, the program starts in the first
    for (bool second : { false, true }) {

        std::vector<u8> rom(8192, 0xFF);
        rom[0x0FFD] = 0xF0;
        if (second) rom[0x1FFD] = 0xF0;
        cart = Cartridge::make(CartType::A26_F8, rom);
        cart->reset();
        EXPECT(cart->getBank() == isize(second));
    }

    // Snapshots and clones contain the RAM and the selected bank
    std::vector<u8> rom(4096, 0xFF);
    auto half = makeRom(4096);
    rom.insert(rom.end(), half.begin(), half.end());

    Bench a, b;
    for (auto *it : { &a, &b }) {

        auto image = rom;
        it->atari.cartPort.attachCartridge(std::span<const u8>(image), false, "test.f8sc");
        EXPECT(it->atari.cartPort.cacheInfo().type == CartType::A26_F8SC);
        it->atari.powerOn();
        it->run(3);
    }
    EXPECT(a.atari.cartPort.getBank() == 1);
    EXPECT(b.atari == a.atari);

    auto snapshot = a.atari.takeSnapshot(Compressor::NONE);
    a.atari.mem.poke(0x1010, 0x42);
    a.atari.mem.peek(0x1FF8);
    EXPECT(!(b.atari == a.atari));

    b.atari = a.atari;
    EXPECT(b.atari == a.atari);
    EXPECT(b.atari.cartPort.getBank() == 0);
    EXPECT(b.atari.mem.spy(0x1090) == 0x42);

    b.atari.loadSnapshot(*snapshot);
    EXPECT(b.atari.cartPort.getBank() == 1);
    EXPECT(b.atari.mem.spy(0x1090) == 0);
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
testSound()
{
    // Length of the output pattern in audio clock cycles
    constexpr isize periods[16] = { 1, 15, 465, 465, 2, 2, 31, 31, 511, 31, 31, 1, 6, 6, 93, 93 };

    for (u8 audc = 0; audc < 16; audc++) {

        AudioChannel channel;
        channel.setAUDC(audc);
        channel.setAUDV(1);

        // Skip the start and record the output
        std::vector<u8> output;
        for (isize i = 0; i < 1000; i++) channel.execute();
        for (isize i = 0; i < 2000; i++) { channel.execute(); output.push_back(channel.get()); }

        auto hasPeriod = [&](isize p) { return std::equal(output.begin() + p, output.end(), output.begin()); };
        isize period = 1;
        while (period < 1000 && !hasPeriod(period)) period++;

        EXPECT(period == periods[audc]);
    }

    // Play a square wave with a period of 32 cycles on the first channel
    Machine m;
    auto rom = makeRom(2048);
    auto path = folder / "sound.a26";
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), 2048);

    m.tiara.set(Opt::HOST_SAMPLE_RATE, 48000);
    m.tiara.attachCartridge(path);
    m.tiara.run();
    EXPECT(m.waitForFrames(10));
    m.tiara.call([](Atari &a) { a.mem.poke(TIA_AUDC0, 4); a.mem.poke(TIA_AUDF0, 15); a.mem.poke(TIA_AUDV0, 8); });

    // Read the samples in the same way as a sound card
    std::vector<float> left, right;
    auto play = [&](isize blocks) {

        left.clear();
        right.clear();
        auto start = std::chrono::steady_clock::now();

        for (isize i = 1; i <= blocks; i++) {

            float l[480], r[480];
            m.tiara.copyStereo(l, r, 480);
            left.insert(left.end(), l, l + 480);
            right.insert(right.end(), r, r + 480);
            std::this_thread::sleep_until(start + std::chrono::milliseconds(10 * i));
        }
    };
    auto peak = [&]() {

        float result = 0.0f;
        for (auto &it : left) result = std::max(result, std::abs(it));
        return result;
    };

    play(50);
    play(100);

    // Measure the period. The median ignores gaps if the test runs too slowly.
    std::vector<isize> distances;
    for (isize i = 1, last = 0; i < isize(left.size()); i++) {
        if (left[i - 1] < 0 && left[i] >= 0) { distances.push_back(i - last); last = i; }
    }
    EXPECT(distances.size() > 100);
    std::sort(distances.begin(), distances.end());

    // The program draws 261 lines in each of the 60 frames
    auto expected = 48000.0 / (2.0 * 261 * 60 / 32);
    EXPECT(!distances.empty() && std::abs(double(distances[distances.size() / 2]) - expected) <= 2.0);
    EXPECT(left == right);
    EXPECT(peak() > 0.05 && peak() < 0.5);

    // All sampling methods play the same tone
    for (auto method : { SamplingMethod::NONE, SamplingMethod::NEAREST,
                         SamplingMethod::LINEAR, SamplingMethod::AVERAGE }) {

        m.tiara.set(Opt::AUD_SAMPLING, i64(method));
        play(30);
        play(50);

        std::vector<isize> gaps;
        for (isize i = 1, last = 0; i < isize(left.size()); i++) {
            if (left[i - 1] < 0 && left[i] >= 0) { gaps.push_back(i - last); last = i; }
        }
        std::sort(gaps.begin(), gaps.end());

        EXPECT(gaps.size() > 50);
        EXPECT(!gaps.empty() && std::abs(double(gaps[gaps.size() / 2]) - expected) <= 2.0);
        EXPECT(peak() > 0.05 && peak() < 0.5);
    }

    // The inspectors can look at each channel separately
    std::vector<u32> pixels(200 * 100);
    auto amplitude = [&](isize nr) { return m.tiara.drawWaveform(pixels.data(), 200, 100, 1.0f, 0xFFFFFFFF, nr); };
    EXPECT(std::abs(amplitude(2) - 8.0f / 15.0f) < 0.01f);
    EXPECT(amplitude(3) <= 0.001f);

    // Reading the samples may have emptied the output buffer. Let it fill again.
    EXPECT(m.waitForFrames(10));
    EXPECT(amplitude(0) > 0.01f && amplitude(1) > 0.01f);
    for (isize i = 0; i < 20; i++) {

        // In this mode, the second shift register toggles its output
        auto info = m.tiara.getTIAInfo();
        EXPECT(info.poly4[0] == 0b0101 || info.poly4[0] == 0b1010);
        EXPECT(info.poly5[0] < 32 && info.poly4[1] == 0b1111 && info.poly5[1] == 0b11111);
    }

    // The number of samples matches the refresh rate, even with an unusual picture height
    auto samples = m.tiara.getAudioMetrics().producedSamples;
    auto frames = m.frame();
    m.waitForFrames(60);
    samples = m.tiara.getAudioMetrics().producedSamples - samples;
    EXPECT(std::abs(double(samples) / double(m.frame() - frames) - 800.0) < 80.0);

    // A channel can be moved to one side
    m.tiara.set(Opt::AUD_PAN0, -100);
    play(20);
    play(20);
    EXPECT(peak() > 0.05);
    for (auto &it : right) it = std::abs(it);
    EXPECT(*std::max_element(right.begin(), right.end()) < 0.01);

    // There is no sound in warp mode, with a closed volume control, and in pause mode
    m.tiara.set(Opt::AUD_VOL_L, 0);
    play(20);
    play(20);
    EXPECT(peak() == 0);
    m.tiara.set(Opt::AUD_VOL_L, 50);
    play(20);
    EXPECT(peak() > 0);
    m.tiara.set(Opt::ATARI_WARP_MODE, i64(Warp::ALWAYS));
    play(20);
    play(20);
    EXPECT(peak() == 0);
    m.tiara.set(Opt::ATARI_WARP_MODE, i64(Warp::NEVER));
    play(50);
    EXPECT(peak() > 0);
    m.tiara.pause();
    play(20);
    play(20);
    EXPECT(peak() == 0);
}

void
testControllers()
{
    Bench b;
    auto &a = b.atari;

    auto connect = [&](ControlPortDevice device) { a.set(Opt::PORT_DEVICE, i64(device)); };
    auto poke = [&](u16 reg, u8 value) { a.mem.poke(reg, value); a.tia.execute(); };
    auto line = [&]() { for (isize i = 0; i < 76; i++) a.tia.execute(); };
    auto input = [&](isize nr) { return bool(a.tia.spy(TIARegister(TIA_INPT0 + nr)) & 0x80); };

    EXPECT(a.port1.getConfig().device == ControlPortDevice::JOYSTICK);

    // The capacitors are charged via the paddles
    connect(ControlPortDevice::PADDLES);
    double positions[4] = { 1.0, 0.5, 0.0, -1.0 };
    for (isize i = 0; i < 4; i++) a.controlPort(i / 2).paddle.setPosition(i % 2, positions[i]);

    for (isize run = 0; run < 2; run++) {

        // Discharge the capacitors
        poke(TIA_VBLANK, 0x80);
        line(); line();
        for (isize i = 0; i < 4; i++) EXPECT(!input(i));
        poke(TIA_VBLANK, 0x00);

        // Count the lines
        isize lines[4] = { };
        for (isize i = 0; i < 400; i++) { line(); for (isize k = 0; k < 4; k++) lines[k] += !input(k); }
        isize expected[4] = { 0, 95, 190, 380 };
        for (isize i = 0; i < 4; i++) EXPECT(std::abs(lines[i] - expected[i]) <= 2);
    }

    // The fire buttons are connected to the PIA
    for (isize i = 0; i < 4; i++) {

        u8 bits[4] = { 0x80, 0x40, 0x08, 0x04 };
        a.controlPort(i / 2).paddle.setButton(i % 2, true);
        EXPECT(a.pia.getPA() == u8(~bits[i]));
        a.controlPort(i / 2).paddle.setButton(i % 2, false);
        EXPECT(a.pia.getPA() == 0xFF);
    }

    // Keypads: Select one row after the other
    connect(ControlPortDevice::KEYPAD);
    poke(TIA_VBLANK, 0x00);
    a.mem.poke(0x281, 0xFF);

    for (isize port = 0; port < 2; port++) {
        for (isize key = 0; key < 12; key++) {

            a.controlPort(port).keypad.setKey(KeypadKey(key), true);

            for (isize row = 0; row < 4; row++) {

                a.mem.poke(0x280, u8(~((port ? 0x01 : 0x10) << row)));
                line(); line();

                isize columns[3] = { 2 * port, 2 * port + 1, 4 + port };
                for (isize col = 0; col < 3; col++) EXPECT(input(columns[col]) == (key != 3 * row + col));
            }
            a.controlPort(port).keypad.setKey(KeypadKey(key), false);
        }
    }
    a.mem.poke(0x281, 0x00);

    // Nothing happens without a controller
    connect(ControlPortDevice::NONE);
    a.port1.joystick.trigger(GamePadAction::PULL_UP);
    a.port1.joystick.trigger(GamePadAction::PRESS_FIRE);
    EXPECT(a.pia.getPA() == 0xFF);
    EXPECT(input(4));
    connect(ControlPortDevice::JOYSTICK);
    EXPECT(a.pia.getPA() == 0xEF);
    EXPECT(!input(4));
}

void
testVideoStandards()
{
    Bench b;
    auto &a = b.atari;

    // Draws a couple of frames with a certain number of lines
    auto draw = [&](isize lines) {

        for (isize i = 0; i < 80; i++) {

            for (isize k = 0; k < lines * 76; k++) a.tia.execute();
            a.mem.poke(TIA_VSYNC, 0x00);
            a.mem.poke(TIA_VSYNC, 0x02);
        }
        return a.tia.getConfig().revision;
    };
    auto insert = [&](const char *name) {

        auto rom = makeRom(2048);
        rom.front() = u8(strlen(name));
        a.cartPort.attachCartridge(std::span<const u8>(rom), true, name);
        return a.tia.getConfig().revision;
    };

    // Without any information, the number of lines decides
    EXPECT(insert("Game.a26") == TIARevision::NTSC);
    EXPECT(draw(262) == TIARevision::NTSC);
    EXPECT(draw(312) == TIARevision::PAL);
    EXPECT(draw(262) == TIARevision::NTSC);

    // Even if a frame is a bit too long, it is not cut in two parts
    EXPECT(draw(320) == TIARevision::PAL);
    auto frame = a.frame;
    draw(320);
    EXPECT(a.frame - frame == 80);

    // The palette is determined by the cartridge
    EXPECT(insert("Game (PAL).a26") == TIARevision::PAL);
    EXPECT(draw(262) == TIARevision::PAL60);
    EXPECT(draw(312) == TIARevision::PAL);
    EXPECT(insert("Game (SECAM).a26") == TIARevision::SECAM);
    EXPECT(draw(262) == TIARevision::SECAM60);

    // A SECAM console has no switch for black and white
    EXPECT(!(a.pia.spyReg(0x02) & 0x08));
    EXPECT(insert("Game (NTSC).a26") == TIARevision::NTSC);
    EXPECT(a.pia.spyReg(0x02) & 0x08);
    a.setSwitch(PanelSwitch::COLOR, true);
    EXPECT(!(a.pia.spyReg(0x02) & 0x08));

    // Number of different colors
    for (auto [revision, count] : { std::pair(TIARevision::NTSC, 128), std::pair(TIARevision::PAL, 104), std::pair(TIARevision::SECAM, 8) }) {

        a.set(Opt::TIA_REVISION, i64(revision));
        std::set<u32> colors;
        for (isize i = 0; i < 128; i++) colors.insert(a.monitor.getColor(i));
        EXPECT(isize(colors.size()) == count);
    }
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

// Tests the functions the app uses to control and inspect the machine
void
testFrontend()
{
    Machine m;
    auto &t = m.tiara;

    auto path = folder / "frontend.a26";
    auto rom = makeRom(4096);
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), isize(rom.size()));

    auto pc = [&]() { return t.getCPUInfo().pc0; };
    auto breaks = [&]() { return t.getGuards(GuardType::BREAKPOINT); };

    t.attachCartridge(path);
    t.runAsync();
    EXPECT(m.wait([&]() { return t.isRunning(); }));
    EXPECT(m.waitForFrames(5));

    // Breakpoints
    t.setGuardAtAsync(GuardType::BREAKPOINT, 0xF80C);
    EXPECT(m.wait([&]() { return t.isPaused(); }));
    EXPECT(pc() == 0xF80C);
    EXPECT(breaks().size() == 1 && breaks()[0].addr == 0xF80C && breaks()[0].enabled);

    // Record the instructions that are executed from here
    t.trackOnAsync();
    EXPECT(m.wait([&]() { return t.isTracking(); }));
    t.clearTrace();

    // Single steps
    auto step = [&](void (Tiara::*func)(), u16 expected) {

        auto cycle = t.getCPUInfo().cycle;
        (t.*func)();
        EXPECT(m.wait([&]() { return t.isPaused() && t.getCPUInfo().cycle != cycle; }));
        EXPECT(pc() == expected);
    };
    step(&Tiara::stepIntoAsync, 0xF80E);
    step(&Tiara::stepOverAsync, 0xF810);

    auto trace = t.getTrace();
    EXPECT(trace.size() >= 2 && trace[0].addr == 0xF80C);
    EXPECT(trace.size() >= 2 && trace[1].instr.find("LDA") != string::npos);

    auto cycle = t.getCPUInfo().cycle;
    t.stepCycleAsync();
    EXPECT(m.wait([&]() { return t.getCPUInfo().cycle == cycle + 1; }));

    // The pending STA VSYNC starts a new frame, which resets the line counter
    auto frame = t.getAtariInfo().frame;
    t.finishLineAsync();
    EXPECT(m.wait([&]() { return t.isPaused() && t.getAtariInfo().frame == frame + 1; }));

    auto vpos = t.getAtariInfo().vpos;
    t.finishLineAsync();
    EXPECT(m.wait([&]() { return t.isPaused() && t.getAtariInfo().vpos == vpos + 1; }));

    // The breakpoint is located in front of the end of the frame
    t.finishFrameAsync();
    EXPECT(m.wait([&]() { return t.isPaused() && pc() == 0xF80C; }));
    EXPECT(t.getAtariInfo().frame == frame + 1);

    // Disabled breakpoints are ignored
    t.toggleGuardAsync(GuardType::BREAKPOINT, 0);
    EXPECT(m.wait([&]() { return breaks().size() == 1 && !breaks()[0].enabled; }));
    t.runAsync();
    EXPECT(m.waitForFrames(5));
    EXPECT(t.isRunning());

    // Moved ones are not
    t.toggleGuardAsync(GuardType::BREAKPOINT, 0);
    t.moveGuardAsync(GuardType::BREAKPOINT, 0, 0xF84D);
    EXPECT(m.wait([&]() { return t.isPaused() && pc() == 0xF84D; }));
    t.removeGuardAsync(GuardType::BREAKPOINT, 0);
    EXPECT(m.wait([&]() { return breaks().empty(); }));

    // Disassembler and memory
    auto lines = t.disassemble(0xF800, 4);
    EXPECT(lines.size() == 4);
    EXPECT(lines.size() == 4 && lines[2].addr == 0xF802 && lines[3].addr == 0xF804);

    auto bytes = t.readMemory(0xF800, 4);
    EXPECT(bytes.size() == 4 && std::equal(bytes.begin(), bytes.end(), program.begin()));
    auto info = t.getMemInfo();
    EXPECT(info.source[0] == MemType::TIA && info.source[1] == MemType::RAM);
    EXPECT(info.source[5] == MemType::PIA && info.source[63] == MemType::CART);

    // Controllers and switches. The program copies their state into the RAM.
    auto ram = [&](u16 addr) { return t.readMemory(addr, 1)[0]; };

    t.runAsync();
    t.joystickStateAsync(0, 0x01, 0x00);
    EXPECT(m.wait([&]() { return ram(0x81) == 0xEF; }));
    t.joystickStateAsync(0, 0x08, 0x01);
    EXPECT(m.wait([&]() { return ram(0x81) == 0x7F; }));
    t.joystickStateAsync(0, 0x00, 0x08);
    EXPECT(m.wait([&]() { return ram(0x81) == 0xFF; }));
    t.setSwitchAsync(PanelSwitch::RESET, true);
    EXPECT(m.wait([&]() { return !(ram(0x82) & 0x01); }));
    t.setSwitchAsync(PanelSwitch::RESET, false);
    EXPECT(m.wait([&]() { return ram(0x82) & 0x01; }));

    t.setAsync(Opt::PORT_DEVICE, i64(ControlPortDevice::PADDLES), 1);
    t.paddleButtonAsync(1, 0, true);
    EXPECT(m.wait([&]() { return ram(0x81) == 0xF7; }));
    t.paddleButtonAsync(1, 0, false);

    // Snapshot files
    t.pause();
    auto checksum = m.checksum();
    auto file = folder / "frontend.tiasnap";
    t.saveSnapshot(file);
    t.run();
    EXPECT(m.waitForFrames(5));
    t.pause();
    EXPECT(m.checksum() != checksum);
    t.loadSnapshot(file);
    EXPECT(m.checksum() == checksum);

    // Rejected values
    bool thrown = false;
    try { t.check(Opt::TIA_REVISION, 99); } catch (std::exception &) { thrown = true; }
    EXPECT(thrown);

    // RetroShell
    t.pressAsync("help");
    EXPECT(m.wait([&]() { return t.shellText().find("help") != string::npos; }));
    t.execScriptAsync(string("atari set SPEED_BOOST 120"));
    EXPECT(m.wait([&]() { return t.get(Opt::ATARI_SPEED_BOOST) == 120; }));
}

void
testMachineFiles()
{
    auto path = folder / "Machine.rvm";
    auto copy = folder / "Copy.rvm";
    fs::remove_all(path);
    fs::remove_all(copy);

    // The name contains characters with a special meaning in scripts
    auto rom = makeRom(2048);
    auto cart = folder / "My {Game} #1 (PAL).a26";
    std::ofstream(cart, std::ios::binary).write((const char *)rom.data(), 2048);

    u64 checksum = 0;
    CartPortInfo info;
    auto uuid = utl::UUID();

    {   Machine m;
        auto &t = m.tiara;

        // Without an RVM, there is nothing to save into
        EXPECT(!t.getRVMInfo());
        bool thrown = false;
        try { t.hibernate(true, true); } catch (std::exception &) { thrown = true; }
        EXPECT(thrown);

        t.attachCartridge(cart);
        info = t.getCartridgeInfo();
        EXPECT(info.video == CartVideo::PAL);

        // These values deviate from the ones the cartridge asks for
        t.set(Opt::TIA_REVISION, i64(TIARevision::SECAM));
        t.set(Opt::TIA_AUTO_DETECT, false);
        t.set(Opt::PORT_DEVICE, i64(ControlPortDevice::PADDLES), 1);
        t.set(Opt::ATARI_SPEED_BOOST, 130);
        t.setSwitchAsync(PanelSwitch::DIFF_B, true);

        t.run();
        EXPECT(m.waitForFrames(10));

        t.saveVmAs(path);
        EXPECT(t.getRVMInfo() && t.getRVMInfo()->manifest.isAtari2600());
        EXPECT(fs::exists(path / "workspace" / "config.retrosh"));
        EXPECT(fs::exists(path / "workspace" / "preview.png"));

        // Snapshots beyond the limit are deleted
        t.pause();
        t.setSnapshotLimit(2);
        for (int i = 0; i < 3; i++) t.hibernate(false, true);
        EXPECT(t.getRVMInfo()->manifest.numSnapshots() == 2);
        uuid = t.getRVMInfo()->manifest.lookupLatestSnapshot()->uuid;
        checksum = m.checksum();

        // "Save as" takes the snapshots along and refuses to overwrite anything
        t.saveVmAs(copy);
        EXPECT(t.getRVMInfo()->path == copy);
        EXPECT(t.getRVMInfo()->manifest.numSnapshots() == 2);
        thrown = false;
        try { t.saveVmAs(path); } catch (std::exception &) { thrown = true; }
        EXPECT(thrown);
        EXPECT(t.getRVMInfo()->path == copy);
    }
    {   Machine m;
        auto &t = m.tiara;

        // Loading replaces the configuration, but not the one of the servers
        t.set(Opt::AUD_VOL0, 7);
        t.setSwitchAsync(PanelSwitch::COLOR, true);
        t.set(Opt::SRV_VERBOSE, true, isize(ServerType::RPC));
        t.set(Opt::SRV_PORT, 7000, isize(ServerType::MCP));

        t.loadVm(path);
        EXPECT(m.wait([&]() { return t.isRunning(); }));
        EXPECT(t.getCartridgeInfo().type == info.type);
        EXPECT(t.getCartridgeInfo().sha1 == info.sha1);
        EXPECT(t.getCartridgeInfo().video == info.video);
        EXPECT(t.get(Opt::TIA_REVISION) == i64(TIARevision::SECAM));
        EXPECT(t.get(Opt::TIA_AUTO_DETECT) == 0);
        EXPECT(t.get(Opt::PORT_DEVICE, 1) == i64(ControlPortDevice::PADDLES));
        EXPECT(t.get(Opt::ATARI_SPEED_BOOST) == 130);
        EXPECT(t.get(Opt::AUD_VOL0) == 100);
        EXPECT(t.get(Opt::SRV_VERBOSE, isize(ServerType::RPC)) == 1);
        EXPECT(t.get(Opt::SRV_PORT, isize(ServerType::MCP)) == 7000);
        EXPECT(t.getSwitch(PanelSwitch::DIFF_B));
        EXPECT(!t.getSwitch(PanelSwitch::COLOR));
        EXPECT(m.waitForFrames(5));

        // Restore a snapshot by its UUID
        t.pause();
        t.loadSnapshotAsync(uuid);
        EXPECT(m.checksum() == checksum);

        // Delete it
        t.removeSnapshot(uuid);
        EXPECT(t.getRVMInfo()->manifest.numSnapshots() == 1);

        // A machine without anything inside
        fs::remove_all(copy / "workspace");
        t.loadVm(copy);
        EXPECT(m.wait([&]() { return t.isRunning() && t.getCartridgeInfo().type == CartType::UNKNOWN; }));
    }
}

void
testTestCartridge()
{
    Machine m;
    auto &t = m.tiara;

    t.attachTestCartridge();

    auto info = t.getCartridgeInfo();
    EXPECT(info.type == CartType::A26_4K);
    EXPECT(info.title == "TESTBR Test Cartridge");
    EXPECT(info.video == CartVideo::NTSC);
    EXPECT(info.sha1 == "72253f0527156608a6468ebd95e71f7c6d3f37b0");

    t.run();
    EXPECT(m.waitForFrames(20));

    // The cartridge survives in a machine file
    const auto path = folder / "TestCart.rvm";
    t.saveVmAs(path);
    t.detachCartridge();
    EXPECT(m.wait([&]() { return t.getCartridgeInfo().type == CartType::UNKNOWN; }));
    t.loadVm(path);
    EXPECT(m.wait([&]() { return t.getCartridgeInfo().sha1 == info.sha1; }));
    EXPECT(t.getCartridgeInfo().title == info.title);
}

void
testXRay()
{
    Bench a, b;
    auto &tia = b.atari.tia;
    auto &xray = tia.xray;

    auto set = [&](Opt opt, i64 value) { xray.setOption(opt, value); };
    auto emuTexel = [&](isize i) { return tia.getStableBuffer().pixels.ptr[i]; };
    auto xrayTexel = [&](isize i) { return tia.getStableXRayBuffer().pixels.ptr[i]; };
    auto color = [&](isize nr) { return u32(xray.getOption(Opt(long(Opt::XRAY_COLOR0) + nr))); };
    auto effects = [&]() {

        isize result = 0;
        for (isize i = 0; i < Texture::texels; i++) result += xrayTexel(i) != Texture::black;
        return result;
    };

    for (auto bench : { &a, &b }) bench->atari.host.setOption(Opt::HOST_TEX_FORMAT, i64(TexFormat::ABGR));

    // The texture is empty while X-Ray is off
    a.run(5); b.run(5);
    EXPECT(!xray.isActive());
    EXPECT(effects() == 0);

    // X-Ray does not influence the machine
    for (auto mode : { XRayMode::SIGNALS, XRayMode::LAYERS, XRayMode::CROSSHAIRS, XRayMode::SIGNALS }) {

        set(Opt::XRAY_MODE, i64(mode));
        a.run(3); b.run(3);
        EXPECT(a.atari.cpu.clock == b.atari.cpu.clock);
        EXPECT(a.atari.cpu.CoreComponent::checksum(true) == b.atari.cpu.CoreComponent::checksum(true));
        EXPECT(a.atari.mem.checksum(true) == b.atari.mem.checksum(true));
        EXPECT(a.atari.pia.checksum(true) == b.atari.pia.checksum(true));
        EXPECT(a.atari.tia.checksum(false) == b.atari.tia.checksum(false));
        EXPECT(fingerprint(a.atari.tia.getStableBuffer()) == fingerprint(b.atari.tia.getStableBuffer()));
    }

    // Find the register writes in a visible line
    const isize y = 100;
    auto *line = xray.getSignals(y);
    std::vector<TIARegister> regs;
    isize wsync = 0;

    for (isize x = 0; x < Texture::width; x++) {

        EXPECT(line[x].is(XRAY_HBLANK) == (x < 68));
        EXPECT(!line[x].is(XRAY_VBLANK));
        if (line[x].reg == TIA_VOID) continue;

        // A CPU cycle equals three color clock cycles
        if (x == 0 || line[x - 1].reg != line[x].reg) {

            EXPECT(line[x + 1].reg == line[x].reg && line[x + 2].reg == line[x].reg);
            regs.push_back(TIARegister(line[x].reg));
        }
        EXPECT((line[x].addrBus & 0x3F) == line[x].reg);
        if (line[x].reg == TIA_WSYNC) wsync = x;
    }
    EXPECT((regs == std::vector<TIARegister> { TIA_COLUBK, TIA_GRP0, TIA_COLUP0, TIA_RESP0, TIA_WSYNC }));

    // The CPU waits until the line ends
    EXPECT(wsync > 68 && line[wsync - 3].is(XRAY_RDY));
    for (isize x = wsync; x < Texture::width; x++) EXPECT(!line[x].is(XRAY_RDY));

    // Compare the texture with the signals
    for (isize x = 0; x < Texture::width; x++) {

        auto i = y * Texture::width + x;
        if (line[x].reg == TIA_COLUBK) EXPECT(xrayTexel(i) == color(long(XRayChannel::COLORS)));
        if (line[x].reg == TIA_GRP0) EXPECT(xrayTexel(i) == color(long(XRayChannel::PLAYERS)));
        if (x > wsync) EXPECT(xrayTexel(i) == color(long(XRayChannel::WAIT)));
    }

    // The frame starts inside a line, when the game writes into VSYNC
    EXPECT(std::any_of(xray.getSignals(0), xray.getSignals(0) + Texture::width,
                       [](const RecordedSignals &it) { return it.reg == TIA_VSYNC && it.is(XRAY_VSYNC); }));

    // Options take effect without running the machine
    auto count = effects();
    set(Opt::XRAY_CHANNEL6, false);
    EXPECT(effects() < count && effects() > 0);
    set(Opt::XRAY_CHANNEL6, true);
    EXPECT(effects() == count);
    set(Opt::XRAY_COLOR3, 0xFF123456);
    EXPECT(color(3) == 0xFF123456);
    for (isize x = 0; x < Texture::width; x++) {
        if (line[x].reg == TIA_COLUBK) EXPECT(xrayTexel(y * Texture::width + x) == 0xFF123456);
    }

    // Cut out the background
    set(Opt::XRAY_MODE, i64(XRayMode::LAYERS));
    EXPECT(effects() == 0);
    set(Opt::XRAY_CUT_LAYERS, 1 << long(XRayLayer::BACKGROUND));
    isize player = 0;
    for (isize x = 0; x < Texture::width; x++) {

        bool background = XRay::layerOf(line[x]) == XRayLayer::BACKGROUND;
        EXPECT((xrayTexel(y * Texture::width + x) != Texture::black) == (x >= 68 && background));
        if (!background) { EXPECT(XRay::layerOf(line[x]) == XRayLayer::PLAYER0); player++; }
    }
    EXPECT(player > 0);

    // Merge the textures
    set(Opt::XRAY_OVERLAY, true);
    set(Opt::XRAY_OVERLAY_OPACITY, 255);
    a.run(1); b.run(1);
    for (isize i = 0; i < Texture::texels; i++) {

        auto expected = xrayTexel(i) == Texture::black ? a.atari.tia.getStableBuffer().pixels.ptr[i] : xrayTexel(i);
        if (emuTexel(i) != expected) { EXPECT(emuTexel(i) == expected); break; }
    }

    // Leave the merging to the host
    set(Opt::XRAY_COMPOSITOR, i64(XRayCompositor::GPU));
    a.run(1); b.run(1);
    EXPECT(effects() > 0);
    EXPECT(fingerprint(a.atari.tia.getStableBuffer()) == fingerprint(b.atari.tia.getStableBuffer()));

    // Invalid arguments are rejected
    for (auto opt : { Opt::XRAY_MODE, Opt::XRAY_OVERLAY_OPACITY, Opt::XRAY_CUT_LAYERS, Opt::XRAY_COMPOSITOR }) {

        bool thrown = false;
        try { set(opt, 4711); } catch (CoreError &) { thrown = true; }
        EXPECT(thrown);
    }

    // Turning X-Ray off deletes everything
    set(Opt::XRAY_MODE, i64(XRayMode::NONE));
    EXPECT(effects() == 0);

    // Crosshairs show where the emulator has stopped
    Machine m;
    auto rom = makeRom(2048);
    auto path = folder / "xray.a26";
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), 2048);
    m.tiara.attachCartridge(path);
    m.tiara.set(Opt::XRAY_MODE, i64(XRayMode::CROSSHAIRS));
    m.tiara.run();
    EXPECT(m.waitForFrames(5));
    m.tiara.pause();

    auto info = m.tiara.getTIAInfo();
    m.tiara.withXRayTexture([&](const Texture &texture) {

        auto x = std::min(info.posx, isize(Texture::width - 1));
        for (isize i = 0; i < Texture::width; i++) {
            EXPECT(texture.pixels.ptr[info.posy * Texture::width + i] != Texture::black);
        }
        for (isize i = 0; i < Texture::height; i++) {
            EXPECT(texture.pixels.ptr[i * Texture::width + x] != Texture::black);
        }
    });
    EXPECT(m.tiara.getSignals(y).size() == Texture::width);

    // The settings are part of a snapshot, the recording is not
    auto snapshot = m.tiara.takeSnapshot(Compressor::NONE);
    m.tiara.set(Opt::XRAY_MODE, i64(XRayMode::NONE));
    m.tiara.loadSnapshot(*snapshot);
    EXPECT(m.tiara.get(Opt::XRAY_MODE) == i64(XRayMode::CROSSHAIRS));
    EXPECT(m.tiara.getSignals(y)[0].addrBus == 0);

    // Run-ahead mode shows the texture of the second instance
    m.tiara.set(Opt::ATARI_RUN_AHEAD, 1);
    m.tiara.set(Opt::XRAY_MODE, i64(XRayMode::SIGNALS));
    m.tiara.run();
    EXPECT(m.waitForFrames(5));
    EXPECT(m.wait([&]() {

        isize result = 0;
        m.tiara.withXRayTexture([&](const Texture &texture) {
            for (isize i = 0; i < Texture::texels; i++) result += texture.pixels.ptr[i] != Texture::black;
        });
        return result > 0;
    }));
    m.tiara.pause();
}

void
testLogicAnalyzer()
{
    Bench a, b;
    auto &analyzer = b.atari.logicAnalyzer;

    auto set = [&](Opt opt, i64 value) { analyzer.setOption(opt, value); };

    // Nothing is recorded by default
    a.run(5); b.run(5);
    EXPECT(analyzer.getTrace().empty());

    // The analyzer does not influence the machine
    b.atari.tia.xray.setOption(Opt::XRAY_MODE, i64(XRayMode::SIGNALS));
    set(Opt::LA_CONNECT, true);
    set(Opt::LA_PROBE0, i64(Probe::MEMORY));
    set(Opt::LA_ADDR0, 0x284);
    set(Opt::LA_PROBE1, i64(Probe::HBLANK));
    a.run(3); b.run(3);
    EXPECT(a.atari.cpu.clock == b.atari.cpu.clock);
    EXPECT(a.atari.cpu.CoreComponent::checksum(true) == b.atari.cpu.CoreComponent::checksum(true));
    EXPECT(a.atari.mem.checksum(true) == b.atari.mem.checksum(true));
    EXPECT(a.atari.pia.checksum(true) == b.atari.pia.checksum(true));
    EXPECT(a.atari.tia.checksum(false) == b.atari.tia.checksum(false));
    EXPECT(fingerprint(a.atari.tia.getStableBuffer()) == fingerprint(b.atari.tia.getStableBuffer()));

    // The trace has no gaps
    auto trace = analyzer.getTrace();
    EXPECT(trace.size() == 511);
    bool gaps = false, cycles = true;
    for (usize i = 1; i < trace.size(); i++) {

        auto &prev = trace[i - 1], &curr = trace[i];
        bool sameLine = curr.frame == prev.frame && curr.vpos == prev.vpos && curr.hpos == prev.hpos + 1;
        if (!sameLine && curr.hpos != 0 && curr.frame == prev.frame) gaps = true;
        if (i >= 3) cycles &= curr.cycle == trace[i - 3].cycle + 1;
    }
    EXPECT(!gaps);
    EXPECT(cycles);

    // X-Ray has recorded the same signals
    bool equal = true;
    for (auto &it : trace) {

        auto &signals = b.atari.tia.xray.getSignals(it.vpos)[it.hpos];
        equal &= signals.addrBus == it.state.addrBus && signals.dataBus == it.state.dataBus;
        equal &= signals.reg == it.state.reg && signals.flags == it.state.flags;

        // Probes
        equal &= it.values[0] == it.state.intim;
        equal &= it.values[1] == (it.hpos < 68 ? 1 : 0);
        equal &= it.values[2] == -1 && it.values[3] == -1;

        // Only write accesses reach a TIA register
        if (it.state.reg != TIA_VOID) equal &= !it.read;
    }
    EXPECT(equal);

    // The signals of the TIA are available in retrospect, the memory is not
    set(Opt::LA_PROBE0, i64(Probe::RDY));
    set(Opt::LA_PROBE1, i64(Probe::MEMORY));
    set(Opt::LA_PROBE2, i64(Probe::PHI1));
    set(Opt::LA_PROBE3, i64(Probe::PHI2));
    trace = analyzer.getTrace();
    EXPECT(trace.size() == 511);
    isize waiting = 0, phi1 = 0, phi2 = 0;
    for (auto &it : trace) {

        waiting += it.values[0] == 0;
        phi1 += it.values[2]; phi2 += it.values[3];
        EXPECT(it.values[1] == -1);
    }
    EXPECT(waiting > 0 && waiting < 511);
    EXPECT(std::abs(phi1 - 511 / 4) <= 1 && std::abs(phi2 - 511 / 4) <= 1);

    // Invalid arguments are rejected
    for (auto opt : { Opt::LA_PROBE0, Opt::LA_PROBE3, Opt::LA_ADDR0 }) {

        bool thrown = false;
        try { set(opt, 0x10000); } catch (CoreError &) { thrown = true; }
        EXPECT(thrown);
    }

    // Disconnecting deletes the trace
    set(Opt::LA_CONNECT, false);
    EXPECT(analyzer.getTrace().empty());

    // Names
    EXPECT(Tiara::symbolize(0x0009, false) == "COLUBK");
    EXPECT(Tiara::symbolize(0x0007, true) == "CXPPMM");
    EXPECT(Tiara::symbolize(0x0080, true) == "RAM" && Tiara::symbolize(0x01FF, false) == "RAM");
    EXPECT(Tiara::symbolize(0x0284, true) == "INTIM" && Tiara::symbolize(0x0294, true) == "INTIM");
    EXPECT(Tiara::symbolize(0x0296, false) == "TIM64T" && Tiara::symbolize(0x0284, false) == "EDGE");
    EXPECT(Tiara::symbolize(0x0282, true) == "SWCHB");
    EXPECT(Tiara::symbolize(0xFFFC, true) == "ROM");

    // A paused machine shows the cycle it has stopped at
    Machine m;
    auto rom = makeRom(2048);
    auto path = folder / "analyzer.a26";
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), 2048);
    m.tiara.attachCartridge(path);
    m.tiara.set(Opt::LA_CONNECT, true);
    m.tiara.run();
    EXPECT(m.waitForFrames(5));
    m.tiara.pause();
    auto cycle = m.tiara.getCPUInfo().cycle;
    m.tiara.stepCycleAsync();
    EXPECT(m.wait([&]() { return m.tiara.getCPUInfo().cycle == cycle + 1 && m.tiara.isPaused(); }));

    auto info = m.tiara.getTIAInfo();
    trace = m.tiara.getLogicTrace();
    EXPECT(trace.size() == 511);
    if (!trace.empty()) EXPECT(trace.back().vpos == info.posy && trace.back().hpos == info.posx - 1);

    // The settings survive loading a snapshot, the trace does not
    auto snapshot = m.tiara.takeSnapshot(Compressor::NONE);
    m.tiara.loadSnapshot(*snapshot);
    EXPECT(m.tiara.get(Opt::LA_CONNECT) == 1);
    EXPECT(m.tiara.getLogicTrace().empty());
}

void
testEvents()
{
    Bench b;
    auto &a = b.atari;
    auto &mem = a.mem;

    // Compare the interval timer with a model that counts in each cycle
    struct {

        u8 timer; isize interval; isize counter; bool expired;

        void execute() {

            if (expired) { if (timer != 0x80) timer--; }
            else if (counter % interval == 0) { if (timer == 0) expired = true; timer--; }
            counter = (counter + 1) % 1024;
        }
    } model;

    const isize intervals[] = { 1, 8, 64, 1024 };
    isize errors = 0, expirations = 0;

    auto ran = a.random(42);
    auto random = [&](u32 max) { ran = a.random(ran); return isize((ran >> 8) % max); };
    auto write = [&]() {

        auto nr = random(4);
        auto value = u8(random(nr < 2 ? 256 : 8));
        mem.poke(u16(0x294 + nr), value);
        model = { value, intervals[nr], 0, false };
    };

    write();
    for (isize i = 0; i < 2000000; i++) {

        a.processEvents(++a.cpu.clock);
        expirations -= model.expired; model.execute(); expirations += model.expired;

        errors += mem.spy(0x284) != model.timer;
        errors += bool(mem.spy(0x285) & 0x80) != model.expired;

        if (random(3000) == 0) write();
        if (random(500) == 0) {

            errors += mem.peek(0x284) != model.timer;
            if (model.timer != 0xFF) model.expired = false;
        }
    }
    EXPECT(errors == 0);
    EXPECT(expirations > 100);

    // The scheduler predicts when the timer expires
    Bench c;
    c.run(2);
    c.atari.mem.poke(0x295, 0);
    c.atari.executeCycle();
    c.atari.executeCycle();
    EXPECT(c.atari.mem.spy(0x285) & 0x80);

    c.atari.mem.poke(0x296, 1);
    c.atari.executeCycle();
    auto info = c.atari.cacheInfo();
    auto slot = info.slotInfo[SLOT_PIA];
    EXPECT(slot.eventId == PIA_EXPIRE);
    EXPECT(slot.triggerRel == 64);
    while (c.atari.cpu.clock < slot.trigger - 1) c.atari.executeCycle();
    EXPECT(!(c.atari.mem.spy(0x285) & 0x80));
    EXPECT(slot.frameRel == 0 && c.atari.tia.getY() == slot.vpos && c.atari.tia.getX() == slot.hpos);
    c.atari.executeCycle();
    EXPECT(c.atari.mem.spy(0x285) & 0x80);

    // Automatic inspections occupy a slot, but do not influence the machine
    Bench d, e;
    EXPECT(!d.atari.hasEvent<SLOT_INS>());
    e.atari.setAutoInspectionMask(~0ULL);
    EXPECT(e.atari.hasEvent<SLOT_INS>(INS_INSPECT));
    d.run(30); e.run(30);
    EXPECT(e.atari.hasEvent<SLOT_INS>(INS_INSPECT));
    EXPECT(d.atari.cpu.clock == e.atari.cpu.clock);
    EXPECT(d.atari.pia.checksum(true) == e.atari.pia.checksum(true));
    EXPECT(fingerprint(d.atari.tia.getStableBuffer()) == fingerprint(e.atari.tia.getStableBuffer()));
    e.atari.setAutoInspectionMask(0);
    EXPECT(!e.atari.hasEvent<SLOT_INS>());
    EXPECT(d.atari.checksum(true) == e.atari.checksum(true));
}

void
testBeamTraps()
{
    Bench b;
    auto &a = b.atari;
    auto &tia = a.tia;
    auto &traps = tia.beamTraps;

    EXPECT(!a.hasEvent<SLOT_BTR>());

    /* The ignore counters tell when a trap is hit. They are compared with the
     * positions the beam has drawn. Random writes to RSYNC and VSYNC cut lines
     * and frames short.
     */
    constexpr isize ignores = 1LL << 40;

    auto ran = a.random(4711);
    auto random = [&](u32 max) { ran = a.random(ran); return isize((ran >> 8) % max); };

    while (traps.getGuards().elements() < 60) {

        auto addr = BeamTraps::encode(random(100), random(Texture::width));
        if (!traps.getGuards().isSetAt(addr)) traps.set(addr, ignores);
    }
    traps.set(BeamTraps::encode(Texture::height - 1, 227), ignores);
    traps.toggle(0);
    EXPECT(a.hasEvent<SLOT_BTR>(BTR_TRIGGER));

    std::vector<isize> before(61, ignores);
    isize hits = 0, missing = 0, wrong = 0;

    // The first part runs without any disturbances, the last one without VSYNC
    for (isize i = 0; i < 3000000; i++) {

        if (i == 2500000) tia.setOption(Opt::TIA_REG_LOCK, 1 << TIA_VSYNC);
        if (i > 1000000) {

            if (random(400) == 0) tia.poke(TIA_RSYNC, 0);
            if (random(9000) == 0) { tia.poke(TIA_VSYNC, 0); tia.poke(TIA_VSYNC, 2); }
        }

        auto x = tia.getX(), y = tia.getY();
        a.executeCycle();
        auto newX = tia.getX();
        bool wrap = newX < x || (x == Texture::width && newX <= 3);

        for (isize nr = 0; nr < 61; nr++) {

            auto *guard = traps.getGuards().guardNr(nr);
            auto v = BeamTraps::vpos(guard->addr), h = BeamTraps::hpos(guard->addr);

            bool hit = guard->ignore != before[nr];
            before[nr] = guard->ignore;

            // Positions that have been drawn for sure
            auto nextY = y + 1 == Texture::height ? 0 : y + 1;
            bool drawn = wrap ?
            (v == y && h >= x && h < x + 3 - newX) || (v == nextY && h < newX) :
            (v == y && h >= x && h < newX);

            // Positions that may have been cut off in the middle of the cycle
            bool maybe = v == y && h >= x && h < x + 3;

            hits += hit;
            if (nr == 0) { wrong += hit; continue; }
            missing += drawn && !hit;
            wrong += hit && !drawn && !maybe;
        }
    }
    EXPECT(hits > 10000);
    EXPECT(missing == 0);
    EXPECT(wrong == 0);

    // The last line is only reached without VSYNC
    EXPECT(before[60] < ignores);

    // Invalid arguments
    auto fails = [&](const std::function<void()> &func) {
        try { func(); } catch (CoreError &) { return true; }
        return false;
    };
    auto &guards = traps.getGuards();
    EXPECT(fails([&]() { traps.set(BeamTraps::encode(Texture::height, 0)); }));
    EXPECT(fails([&]() { traps.set(BeamTraps::encode(0, Texture::width)); }));
    EXPECT(fails([&]() { traps.set(guards.guardNr(3)->addr); }));
    EXPECT(fails([&]() { traps.move(3, guards.guardNr(4)->addr); }));
    EXPECT(fails([&]() { traps.remove(61); }));
    EXPECT(fails([&]() { traps.remove(-1); }));
    EXPECT(guards.elements() == 61);
    traps.removeAll();
    EXPECT(!a.hasEvent<SLOT_BTR>());

    // The emulator pauses right behind the position, also in run-ahead mode
    Machine m;
    auto &t = m.tiara;
    auto path = folder / "traps.a26";
    auto rom = makeRom(4096);
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), isize(rom.size()));
    t.attachCartridge(path);

    for (isize frames : { 0, 2 }) {

        t.set(Opt::ATARI_RUN_AHEAD, frames);
        t.setGuardAtAsync(GuardType::BEAMTRAP, BeamTraps::encode(100, 0));
        t.setGuardAtAsync(GuardType::BEAMTRAP, BeamTraps::encode(100, 227));

        i64 last = -1;
        for (isize i = 0; i < 6; i++) {

            t.run();
            EXPECT(m.wait([&]() { return t.isPaused(); }));

            auto info = t.getAtariInfo();
            auto h = i & 1 ? 227 : 0;
            EXPECT(info.vpos == 100 && info.hpos > h && info.hpos <= h + 3);
            EXPECT(i == 0 || info.frame == last + !(i & 1));
            last = info.frame;

            // The trap is kept when a snapshot is loaded
            if (i == 3) { auto snapshot = t.takeSnapshot(); t.loadSnapshot(*snapshot); }
        }
        EXPECT(t.getGuards(GuardType::BEAMTRAP).size() == 2);
        t.removeAllGuardsAsync(GuardType::BEAMTRAP);
        EXPECT(m.wait([&]() { return t.getGuards(GuardType::BEAMTRAP).empty(); }));
        t.run();
        EXPECT(m.waitForFrames(5));
        EXPECT(t.isRunning());
        t.pause();
    }
}

void
testRegisterGuards()
{
    Machine m;
    auto &t = m.tiara;
    auto path = folder / "guards.a26";
    auto rom = makeRom(4096);
    std::ofstream(path, std::ios::binary).write((const char *)rom.data(), isize(rom.size()));
    t.attachCartridge(path);
    t.run();
    EXPECT(m.waitForFrames(5));

    auto reg = [&](TIARegister r) { return t.getTIAInfo().regs[r]; };
    auto set = [&](Opt opt, i64 mask) { t.set(opt, mask); EXPECT(t.get(opt) == mask); };
    auto bit = [&](TIARegister r) { return 1LL << long(r); };

    // Locked registers keep their value
    t.pause();
    t.call([&](Atari &a) { a.tia.poke(TIA_COLUBK, 0x42); });
    set(Opt::TIA_REG_LOCK, bit(TIA_COLUBK) | bit(TIA_CXCLR));
    t.run();
    isize changes = 0;
    for (isize i = 0; i < 20; i++) { EXPECT(m.waitForFrames(1)); changes += reg(TIA_COLUBK) != 0x42; }
    EXPECT(changes == 0);

    // A value can be forced, no matter if the register is locked or not
    set(Opt::TIA_REG_LOCK, bit(TIA_CXCLR));
    for (auto value : { u8(0x24), u8(0x42) }) {

        t.forceRegister(TIA_COLUBK, value);
        EXPECT(t.get(Opt::TIA_REG_LOCK) == (bit(TIA_COLUBK) | bit(TIA_CXCLR)));
        EXPECT(m.waitForFrames(3));
        EXPECT(reg(TIA_COLUBK) == value);
    }

    // The lock belongs to the debugger. Snapshots do not influence it.
    auto snapshot = t.takeSnapshot();
    set(Opt::TIA_REG_LOCK, 0);
    t.loadSnapshot(*snapshot);
    EXPECT(t.get(Opt::TIA_REG_LOCK) == 0);
    EXPECT(m.wait([&]() { return reg(TIA_COLUBK) != 0x42; }));

    // Watched registers pause the emulator after the value has been written
    for (isize frames : { 0, 2 }) {

        t.pause();
        t.set(Opt::ATARI_RUN_AHEAD, frames);
        set(Opt::TIA_REG_WATCH, bit(TIA_VBLANK));

        for (isize i = 0; i < 4; i++) {

            auto old = reg(TIA_VBLANK);
            t.run();
            EXPECT(m.wait([&]() { return t.isPaused(); }));

            // The write access is the last cycle of the instruction
            EXPECT(t.getCPUInfo().pc0 == 0xF834 || t.getCPUInfo().pc0 == 0xF84D);
            EXPECT((reg(TIA_VBLANK) & 2) != (old & 2) || i == 0);
        }

        // Writing the register by hand does not count
        t.call([&](Atari &a) { a.mem.poke(TIA_VBLANK, 0); });
        set(Opt::TIA_REG_WATCH, 0);
        t.run();
        EXPECT(m.waitForFrames(5));
        EXPECT(t.isRunning());
    }

    // Strobes are visible in the cycle in which they have been triggered
    for (auto r : { TIA_WSYNC, TIA_HMCLR, TIA_CXCLR }) {

        t.pause();
        EXPECT(reg(r) == 0);
        t.call([&](Atari &a) { a.tia.poke(r, 0); });
        EXPECT(reg(r) == 1);
        t.call([&](Atari &a) { a.executeCycle(); });
        EXPECT(reg(r) == 0);
    }
    set(Opt::TIA_REG_WATCH, bit(TIA_WSYNC));
    t.run();
    EXPECT(m.wait([&]() { return t.isPaused(); }));
    EXPECT(reg(TIA_WSYNC) == 1);
    set(Opt::TIA_REG_WATCH, 0);

    // Read-only registers can not be selected
    bool thrown = false;
    try { t.set(Opt::TIA_REG_LOCK, bit(TIA_CXM0P)); } catch (CoreError &) { thrown = true; }
    EXPECT(thrown);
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
    test("Cartridges", testCartridges);
    test("Snapshots", testSnapshots);
    test("Determinism", testDeterminism);
    test("Input", testInput);
    test("Controllers", testControllers);
    test("Video standards", testVideoStandards);
    test("Sound", testSound);
    test("Run-ahead", testRunAhead);
    test("Frontend", testFrontend);
    test("Machine files", testMachineFiles);
    test("Test cartridge", testTestCartridge);
    test("X-Ray", testXRay);
    test("Logic analyzer", testLogicAnalyzer);
    test("Events", testEvents);
    test("Beam traps", testBeamTraps);
    test("Register guards", testRegisterGuards);

    fs::remove_all(folder);

    printf(failures ? "%d checks failed\n" : "All tests passed\n", failures);
    return failures ? 1 : 0;
}
