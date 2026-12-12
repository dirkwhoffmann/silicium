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

#include "JigoMachine.h"
#include "TiaraMachine.h"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>

/* Runs games on Tiara and Jigo2600 in lockstep
 *
 * See README.md for details.
 */

namespace fs = std::filesystem;
using std::string;

constexpr int LINE = 228;
constexpr int HBLANK = 68;
constexpr int ROWS = 400;

struct Options {

    // Number of the frame that is compared as a whole
    int frames = 200;

    // Feed in a reset and joystick movements
    bool play = false;

    // Ignore RSYNC in Jigo2600
    bool ignoreRSYNC = false;

    // Print the results of all games, not only the ones that differ
    bool verbose = false;

    // Number of threads
    int jobs = int(std::max(1u, std::thread::hardware_concurrency()));

    // Minimum number of games that must show the same picture
    int expect = -1;
};

struct Result {

    enum { UNSUPPORTED, BLANK, COMPARED } status = UNSUPPORTED;

    // Descriptions of the first differences (empty if there are none)
    string bus;
    string pixel;
    string read;

    // Number of pixels that differ in the compared frame
    int pixels = ROWS * LINE;

    bool sameRun() const { return bus.empty() && pixel.empty(); }
    bool samePicture() const { return pixels == 0; }
};

string
format(const char *fmt, auto... args)
{
    char buffer[256];
    snprintf(buffer, sizeof(buffer), fmt, args...);
    return buffer;
}

// Access to the bus
struct Access {

    long cycle;
    uint16_t addr;
    uint16_t pc;
    uint8_t data;
    bool write;

    string str() const { return format("%s $%04X = %02X", write ? "write" : "read", addr, data); }
};

// Collects the pixels of a frame
struct Screen {

    std::vector<uint8_t> pixels = std::vector<uint8_t>(ROWS * LINE);
    int row = 0;
    bool vsync = false;

    void draw(int x, const uint8_t (&colors)[3])
    {
        for (int i = 0; i < 3; i++) {

            auto col = (x + i) % LINE;
            if (col == 0) row++;
            if (row < ROWS) pixels[row * LINE + col] = colors[i];
        }
    }

    // Checks for a write that starts a vertical sync
    bool startsFrame(uint16_t addr, uint8_t data)
    {
        if ((addr & 0x1080) || (addr & 0x3F)) return false;

        auto old = vsync;
        vsync = data & 0x02;
        return vsync && !old;
    }

    void clear() { std::fill(pixels.begin(), pixels.end(), 0); row = 0; }
    bool blank() const { return std::all_of(pixels.begin(), pixels.end(), [](auto c) { return c == 0; }); }

    // Counts the pixels that differ. Small vertical offsets are tolerated
    int compare(const Screen &other) const
    {
        int best = ROWS * LINE;

        for (int shift = -8; shift <= 8; shift++) {

            int count = 0;
            for (int r = 20; r < 250; r++) {
                for (int c = HBLANK; c < LINE; c++) {
                    count += pixels[r * LINE + c] != other.pixels[(r + shift) * LINE + c];
                }
            }
            best = std::min(best, count);
        }
        return best;
    }
};

// Computes the input for a frame (returns true if something happens)
bool
inputForFrame(long frame, bool &reset, bool (&joystick)[5])
{
    if (frame % 8) return false;

    // Press the reset switch twice, then move around
    reset = frame == 32 || frame == 64;

    uint32_t random = uint32_t(frame / 8) * 2654435761u;
    for (auto &it : joystick) it = false;

    if (frame >= 80) {

        joystick[(random >> 8) & 3] = true;
        joystick[4] = (random >> 12) & 1;
    }
    return true;
}

Result
compare(const fs::path &path, const Options &options)
{
    Result result;

    std::ifstream stream(path, std::ios::binary);
    std::vector<uint8_t> rom((std::istreambuf_iterator<char>(stream)), {});

    std::unique_ptr<JigoMachine> jigo;
    std::unique_ptr<TiaraMachine> tiara;
    {
        // The setup of the shell commands uses global variables
        static std::mutex mutex;
        std::lock_guard<std::mutex> lock(mutex);
        jigo = std::make_unique<JigoMachine>();
        tiara = std::make_unique<TiaraMachine>();
    }

    if (rom.empty() || !tiara->insert(rom, path.string()) || !jigo->insert(rom)) return result;

    if (options.ignoreRSYNC) jigo->ignoreRSYNC();

    //
    // Align both machines
    //

    // Run the reset sequence up to the point where the first address is known
    for (int i = 0; i < 100 && tiara->addr != 0x1FFD; i++) tiara->execute();
    for (int i = 0; i < 100 && jigo->addr != 0x1FFD; i++) jigo->execute();

    uint8_t regs[5];
    jigo->getRegisters(regs);
    tiara->setRegisters(regs);

    // The reset sequences differ in length, which affects the timer
    uint8_t value; int counter, interval; bool expired;
    jigo->getTimer(value, counter, interval, expired);
    tiara->setTimer(value, counter, interval, expired);

    /* Move the beams to the same position. In Jigo2600, a write access reaches
     * the TIA one CPU cycle later than in Tiara. To get the same result, the
     * beam of Jigo2600 has to be one CPU cycle behind.
     */
    for (int i = 0; i < 76 && tiara->getX() % LINE != (jigo->getX() + 3) % LINE; i++) tiara->executeTIA();

    if (tiara->getX() % LINE != (jigo->getX() + 3) % LINE) {

        result.status = Result::COMPARED;
        result.bus = "The machines can't be aligned";
        return result;
    }

    //
    // Run both machines
    //

    Screen screenT, screenJ, pictureJ;
    std::vector<Screen> picturesT;
    long frameT = 0, frameJ = 0;

    std::deque<Access> busT, busJ;
    bool checkBus = true, checkPixels = true, haveJ = false;

    uint8_t last[3] = { };
    int lastX = -1, lastY = 0;
    uint16_t lastPC = 0;

    auto where = [&](long frame, uint16_t pc) {

        return format("frame %ld, ", frame) + tiara->disassemble(pc);
    };

    const int tolerance = 6;
    const long cycles = long(options.frames + tolerance + 2) * 30000;

    for (long cycle = 0; cycle < cycles && (!haveJ || frameT <= options.frames + tolerance); cycle++) {

        tiara->execute();
        jigo->execute();

        //
        // Compare the bus accesses
        //

        if (checkBus) {

            if (!tiara->stalled) busT.push_back({ cycle, tiara->addr, tiara->pc, tiara->data, tiara->write });
            if (!jigo->stalled) busJ.push_back({ cycle, jigo->addr, 0, jigo->data, jigo->write });

            while (!busT.empty() && !busJ.empty() && checkBus) {

                auto t = busT.front(); busT.pop_front();
                auto j = busJ.front(); busJ.pop_front();

                if (t.addr != j.addr || t.write != j.write || (t.write && t.data != j.data)) {

                    result.bus = where(frameT, t.pc) + ": " + t.str() + " instead of " + j.str();
                    checkBus = false;

                } else if (t.write && t.cycle != j.cycle) {

                    result.bus = where(frameT, t.pc) + ": " + t.str() + format(" in cycle %ld instead of %ld", t.cycle, j.cycle);
                    checkBus = false;

                } else if (t.data != j.data && result.read.empty()) {

                    result.read = where(frameT, t.pc) + ": " + t.str() + format(" instead of %02X", j.data);
                }
            }
        }

        //
        // Compare the pixels
        //

        if (checkPixels && checkBus && lastX >= 0) {

            for (int i = 0; i < 3 && checkPixels; i++) {

                if (last[i] == jigo->pixels[i]) continue;

                auto col = (lastX + i) % LINE;
                auto row = lastY + (lastX + i) / LINE;
                result.pixel = where(frameT, lastPC) + format(": line %d, pixel %d: color %02X instead of %02X", row, col - HBLANK, last[i] << 1, jigo->pixels[i] << 1);
                checkPixels = false;
            }
        }
        std::copy(std::begin(tiara->pixels), std::end(tiara->pixels), last);
        lastX = tiara->x;
        lastY = tiara->y;
        lastPC = tiara->pc;

        //
        // Collect the pictures
        //

        screenT.draw(tiara->x, tiara->pixels);
        screenJ.draw((jigo->getX() + LINE - 3) % LINE, jigo->pixels);

        if (!tiara->stalled && tiara->write && screenT.startsFrame(tiara->addr, tiara->data)) {

            if (std::abs(++frameT - options.frames) <= tolerance) picturesT.push_back(screenT);
            screenT.clear();
        }
        if (jigo->write && screenJ.startsFrame(jigo->addr, jigo->data)) {

            if (++frameJ == options.frames) { pictureJ = screenJ; haveJ = true; }
            screenJ.clear();

            if (options.play) {

                bool reset, joystick[5];
                if (inputForFrame(frameJ, reset, joystick)) {
                    jigo->setInput(reset, joystick);
                    tiara->setInput(reset, joystick);
                }
            }
        }
    }

    if (!haveJ || pictureJ.blank()) { result.status = Result::BLANK; return result; }

    result.status = Result::COMPARED;
    for (auto &it : picturesT) result.pixels = std::min(result.pixels, pictureJ.compare(it));

    return result;
}

void
collect(const fs::path &path, std::vector<fs::path> &games)
{
    if (!fs::is_directory(path)) { games.push_back(path); return; }

    std::set<std::vector<uint8_t>> known;
    std::vector<fs::path> found;

    for (auto &it : fs::recursive_directory_iterator(path, fs::directory_options::skip_permission_denied)) {

        if (!it.is_regular_file()) continue;

        auto ext = it.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext != ".a26" && ext != ".bin") continue;

        // Only these sizes are supported so far
        if (auto size = it.file_size(); size == 2048 || size == 4096) found.push_back(it.path());
    }
    std::sort(found.begin(), found.end());

    // Drop duplicates
    for (auto &it : found) {

        std::ifstream stream(it, std::ios::binary);
        std::vector<uint8_t> rom((std::istreambuf_iterator<char>(stream)), {});
        if (known.insert(std::move(rom)).second) games.push_back(it);
    }
}

void
usage()
{
    std::cout << "Usage: TiaraCompare [options] <file or folder> ..." << std::endl << std::endl;
    std::cout << "  --list <file>     Read the names of the games from a text file" << std::endl;
    std::cout << "  --frames <n>      Frame that is compared as a whole (default: 200)" << std::endl;
    std::cout << "  --play            Press the reset switch and move the left joystick" << std::endl;
    std::cout << "  --ignore-rsync    Turn off RSYNC in Jigo2600" << std::endl;
    std::cout << "  --expect <n>      Fail if fewer games show the same picture" << std::endl;
    std::cout << "  --jobs <n>        Number of threads" << std::endl;
    std::cout << "  -v                Also print the games without differences" << std::endl;
}

int
main(int argc, char *argv[])
{
    Options options;
    std::vector<fs::path> games;

    for (int i = 1; i < argc; i++) {

        string arg = argv[i];
        bool hasValue = i + 1 < argc;

        if (arg == "--play") { options.play = true; }
        else if (arg == "--ignore-rsync") { options.ignoreRSYNC = true; }
        else if (arg == "-v") { options.verbose = true; }
        else if (arg == "--frames" && hasValue) { options.frames = std::max(1, atoi(argv[++i])); }
        else if (arg == "--expect" && hasValue) { options.expect = atoi(argv[++i]); }
        else if (arg == "--jobs" && hasValue) { options.jobs = std::max(1, atoi(argv[++i])); }
        else if (arg == "--list" && hasValue) {

            std::ifstream list(argv[++i]);
            for (string line; std::getline(list, line); ) if (!line.empty()) games.push_back(line);

        } else if (arg[0] == '-' || !fs::exists(arg)) { usage(); return 1; }
        else { collect(arg, games); }
    }
    if (games.empty()) { usage(); return 1; }

    std::vector<Result> results(games.size());
    std::atomic<size_t> next = 0;
    std::mutex mutex;
    std::vector<std::thread> threads;

    for (int i = 0; i < std::min(options.jobs, int(games.size())); i++) {

        threads.emplace_back([&]() {

            for (size_t nr; (nr = next++) < games.size(); ) {

                try {
                    results[nr] = compare(games[nr], options);
                } catch (std::exception &e) {

                    std::lock_guard<std::mutex> lock(mutex);
                    std::cout << games[nr].filename().string() << ": " << e.what() << std::endl;
                }
            }
        });
    }
    for (auto &it : threads) it.join();

    int compared = 0, sameRun = 0, samePicture = 0, blank = 0, unsupported = 0;

    for (size_t i = 0; i < games.size(); i++) {

        auto &r = results[i];
        auto name = games[i].stem().string();

        if (r.status == Result::UNSUPPORTED) { unsupported++; std::cout << name << ": not supported" << std::endl; continue; }
        if (r.status == Result::BLANK) { blank++; if (options.verbose) std::cout << name << ": no picture" << std::endl; continue; }

        compared++;
        sameRun += r.sameRun();
        samePicture += r.samePicture();

        if (r.sameRun() && !options.verbose) continue;

        std::cout << name << ": " << (r.sameRun() ? "identical" : r.samePicture() ? "same picture" : format("%d pixels differ", r.pixels)) << std::endl;
        if (!r.read.empty())    std::cout << "    Read:  " << r.read << std::endl;
        if (!r.pixel.empty())   std::cout << "    Pixel: " << r.pixel << std::endl;
        if (!r.bus.empty())     std::cout << "    Bus:   " << r.bus << std::endl;
    }

    std::cout << std::endl;
    std::cout << games.size() << " games, " << compared << " compared, " << blank << " without a picture, " << unsupported << " not supported" << std::endl;
    std::cout << sameRun << " games behave identically in every cycle" << std::endl;
    std::cout << samePicture << " games show the same picture in frame " << options.frames << std::endl;

    return samePicture < options.expect ? 1 : 0;
}
