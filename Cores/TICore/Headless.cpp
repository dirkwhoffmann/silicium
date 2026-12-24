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
/// @file

#include "tiaraconfig.h"
#include "Headless.h"
#include "Atari.h"
#include <chrono>

int main(int argc, char *argv[])
{
    try {

        return tiara::Headless().main(argc, argv);

    } catch (tiara::SyntaxError &e) {

        std::cout << "Usage: TiaraHeadless [-fsdvm] [<script>]" << std::endl;
        std::cout << std::endl;
        std::cout << "       -f or --footprint   Report the size of objects" << std::endl;
        std::cout << "       -s or --smoke       Run smoke tests to test the build" << std::endl;
        std::cout << "       -d or --diagnose    Launch the emulator thread" << std::endl;
        std::cout << "       -v or --verbose     Print the executed script lines" << std::endl;
        std::cout << "       -m or --messages    Observe the message queue" << std::endl;
        std::cout << "       <script>            Execute a custom script" << std::endl;
        std::cout << std::endl;

        if (auto what = std::string(e.what()); !what.empty()) {
            std::cout << what << std::endl;
        }

    } catch (tiara::Error &e) {

        std::cout << "Emulator Error: " << e.what() << std::endl;

    } catch (std::exception &e) {

        std::cout << "System Error: " << e.what() << std::endl;

    } catch (...) {

        std::cout << "Error" << std::endl;
    }

    return 1;
}

namespace tiara {

int
Headless::main(int argc, char *argv[])
{
    std::cout << "Tiara Headless v" << Tiara::version();
    std::cout << " - (C)opyright Dirk W. Hoffmann" << std::endl << std::endl;

    // Parse all command line arguments
    parseArguments(argc, argv);

    // Check options
    if (keys.find("footprint") != keys.end())   { reportSize(); }
    if (keys.find("smoke") != keys.end())       { runScript(smokeTestScript); }
    if (keys.find("diagnose") != keys.end())    { runScript(selfTestScript); }
    if (keys.find("arg1") != keys.end())        { runScript(keys["arg1"]); }

    return returnCode;
}

void
Headless::parseArguments(int argc, char *argv[])
{
    // Remember the execution path
    keys["exec"] = std::filesystem::absolute(std::filesystem::path(argv[0])).string();

    // Parse command line arguments
    for (isize i = 1, n = 1; i < argc; i++) {

        auto arg = string(argv[i]);

        if (arg[0] == '-') {

            if (arg == "-f" || arg == "--footprint") { keys["footprint"] = "1"; continue; }
            if (arg == "-s" || arg == "--smoke")     { keys["smoke"] = "1"; continue; }
            if (arg == "-d" || arg == "--diagnose")  { keys["diagnose"] = "1"; continue; }
            if (arg == "-v" || arg == "--verbose")   { keys["verbose"] = "1"; continue; }
            if (arg == "-m" || arg == "--messages")  { keys["messages"] = "1"; continue; }

            throw SyntaxError("Invalid option '" + arg + "'");
        }

        auto path = std::filesystem::path(arg);
        keys["arg" + std::to_string(n++)] = std::filesystem::absolute(path).string();
    }

    // Check for syntax errors
    checkArguments();
}

void
Headless::checkArguments()
{
    // At most one file must be specified
    if (keys.find("arg2") != keys.end()) {
        throw SyntaxError("More than one script file is given");
    }

    if (keys.find("arg1") != keys.end()) {

        // The input file must exist
        if (!utl::fileExists(keys["arg1"])) {
            throw SyntaxError("File " + keys["arg1"] + " does not exist");
        }

    } else {

        // Either -f, -s, or -d needs to be specified
        if (!keys.contains("footprint") &&
            !keys.contains("smoke") &&
            !keys.contains("diagnose")) throw SyntaxError("");
    }
}

void
Headless::runScript(const char **script)
{
    auto path = std::filesystem::temp_directory_path() / "script.retrosh";
    auto file = std::ofstream(path, std::ios::binary);

    for (isize i = 0; script[i] != nullptr; i++) {
        file << script[i] << std::endl;
    }
    runScript(path);
}

//! [runScript]
void
Headless::runScript(const fs::path &path)
{
    // Create an emulator instance
    Tiara atari;

    // Launch the emulator thread
    atari.launch(this, tiara::process);

    // Redirect shell output to the console in verbose mode
    if (keys.find("verbose") != keys.end()) atari.setShellStream(std::cout);

    // Execute script
    auto job = atari.execScriptAsync(path);

    // Wait until the script has finished
    const auto deadline = utl::Time::now() + utl::Time::seconds(500.0);
    while (true) {

        {   std::lock_guard<std::mutex> lock(jobLock);

            if (aborted) break;

            if (jammed) {

                std::cout << "Error: The CPU has jammed" << std::endl;
                returnCode = 1;
                break;
            }

            if (auto it = finishedJobs.find(job); it != finishedJobs.end()) {

                if (it->second) returnCode = 1;
                break;
            }
        }

        if (utl::Time::now() >= deadline) {

            std::cout << "Timeout: The script has not finished" << std::endl;
            returnCode = 1;
            break;
        }
        waitForWakeUp(utl::Time::seconds(1.0));
    }
}

//! [runScript]

//! [process]
void
process(const void *listener, Message msg, std::exception_ptr)
{
    ((Headless *)listener)->process(msg);
}

void
Headless::process(Message msg)
{
    static bool messages = keys.find("messages") != keys.end();

    if (messages) {

        std::cout << MsgEnum::key(msg.type);
        std::cout << "(" << msg.value << ")";
        std::cout << std::endl;
    }

    switch (msg.type) {

        case Msg::RSH_ERROR:
        case Msg::RSH_DONE:

            // The script runs in the main shell (id 0). value2 is the job.
            if (msg.value == 0) {

                {   std::lock_guard<std::mutex> lock(jobLock);
                    finishedJobs[isize(msg.value2)] = msg.type == Msg::RSH_ERROR;
                }
                wakeUp();
            }
            break;

        case Msg::ABORT:

            {   std::lock_guard<std::mutex> lock(jobLock);
                aborted = true;
                returnCode = int(msg.value);
            }
            wakeUp();
            break;

        case Msg::CPU_JAMMED:

            {   std::lock_guard<std::mutex> lock(jobLock);
                jammed = true;
            }
            wakeUp();
            break;

        default:
            break;
    }
}
//! [process]

void
Headless::reportSize()
{
    printf("             Atari : %zu bytes\n", sizeof(Atari));
    printf("            Memory : %zu bytes\n", sizeof(Memory));
    printf("               CPU : %zu bytes\n", sizeof(CPU));
    printf("               PIA : %zu bytes\n", sizeof(PIA));
    printf("               TIA : %zu bytes\n", sizeof(TIA));
    printf("         AudioPort : %zu bytes\n", sizeof(AudioPort));
    printf("          CartPort : %zu bytes\n", sizeof(CartPort));
    printf("       ControlPort : %zu bytes\n", sizeof(ControlPort));
    printf("         VideoPort : %zu bytes\n", sizeof(VideoPort));
    printf("           Monitor : %zu bytes\n", sizeof(Monitor));
    printf("  RegressionTester : %zu bytes\n", sizeof(RegressionTester));
    printf("        RetroShell : %zu bytes\n", sizeof(RetroShell));
    printf("          MsgQueue : %zu bytes\n", sizeof(MsgQueue));
    printf("          CmdQueue : %zu bytes\n", sizeof(CmdQueue));
    printf("          Snapshot : %zu bytes\n", sizeof(Snapshot));
    printf("\n");
}

const char *
Headless::selfTestScript[] = {

    "# Tiara Self Check",

    "# Run the machine without a cartridge",
    "atari power on",
    "wait 1",

    "# Reset the running console",
    "atari reset",
    "wait 1",

    "# Terminate the application",
    "shutdown",

    nullptr
};

const char *
Headless::smokeTestScript[] = {

    "# RetroShell Syntax Check",
    "#",
    "# This script checks the integrity of RetroShell. It runs several shell",
    "# commands to check if the command is recognized and anything breaks.",

    "clear",
    "help",
    "joshua",
    "try joshu",

    "# Components",
    "atari",
    "atari set WARP_MODE ALWAYS",
    "atari set WARP_MODE NEVER",
    "atari set SPEED_BOOST 75",
    "atari set VSYNC yes",
    "atari set VSYNC no",
    "atari set RUN_AHEAD 2",
    "atari set RUN_AHEAD 0",
    "atari defaults",
    "atari reset",
    "atari profile DEFAULT",
    "atari profile GAMING",
    "switch RESET 1",
    "switch RESET 0",
    "switch SELECT 1",
    "switch SELECT 0",
    "switch COLOR 1",
    "switch COLOR 0",
    "switch DIFF_A 1",
    "switch DIFF_A 0",
    "switch DIFF_B 1",
    "switch DIFF_B 0",

    "pia",
    "pia set INIT_PATTERN ZEROES",
    "pia set INIT_PATTERN ONES",
    "pia set INIT_PATTERN RANDOM",

    "tia",
    "tia set REVISION NTSC",
    "tia set REVISION PAL",
    "tia set REVISION SECAM",
    "tia set REVISION NTSC50",
    "tia set REVISION PAL60",
    "tia set REVISION SECAM60",
    "tia set REVISION NTSC",
    "tia set AUTO_DETECT false",
    "tia set AUTO_DETECT true",
    "tia set COLLISIONS 0",
    "tia set COLLISIONS 0xFFFF",
    "tia lock COLUBK",
    "tia lock COLUBK",
    "tia watch COLUBK",
    "tia watch COLUBK",

    "# Ports",
    "audio",
    "audio set VOL0 50",
    "audio set VOL0 100",
    "audio set PAN0 -50",
    "audio set PAN0 0",
    "audio set VOL_L 0",
    "audio set VOL_L 50",
    "audio set BUFFER_SIZE 8192",
    "audio set BUFFER_SIZE 4096",
    "audio set ASR false",
    "audio set ASR true",
    "try audio set VOL0 101",
    "port1",
    "port1 set AUTO_DETECT false",
    "port1 set DEVICE NONE",
    "port1 set DEVICE JOYSTICK",
    "port1 set DEVICE PADDLES",
    "port1 set DEVICE KEYPAD",
    "port1 set DEVICE JOYSTICK",
    "port1 set AUTO_DETECT true",
    "port2",
    "cartridge detach",
    "try cartridge attach doesnotexist",
    "video",
    "video set WHITE_NOISE true",
    "video set WHITE_NOISE false",

    "# Peripherals",
    "monitor set PALETTE BLACK_WHITE",
    "monitor set PALETTE PAPER_WHITE",
    "monitor set PALETTE GREEN",
    "monitor set PALETTE AMBER",
    "monitor set PALETTE SEPIA",
    "monitor set PALETTE COLOR",
    "monitor set BRIGHTNESS 50",
    "monitor set CONTRAST 100",
    "monitor set SATURATION 50",

    "shader",
    "shader set SHADER none",
    "shader set TEST.VALUE 0.5",
    "shader set TEST.VALUE {-0.5}",
    "shader",
    "shader reset TEST.VALUE",
    "shader reset",

    "joystick1",
    "joystick1 set ENABLE true",
    "joystick1 set ENABLE false",
    "joystick1 set BURSTS true",
    "joystick1 set BURSTS false",
    "joystick1 set BULLETS 10",
    "joystick1 set DELAY 10",
    "joystick1 press",
    "joystick1 unpress",
    "joystick1 pull left",
    "joystick1 pull right",
    "joystick1 pull up",
    "joystick1 pull down",
    "joystick1 release x",
    "joystick1 release y",

    "joystick2",
    "joystick2 set ENABLE true",
    "joystick2 set ENABLE false",
    "joystick2 set BURSTS true",
    "joystick2 set BURSTS false",
    "joystick2 set BULLETS 10",
    "joystick2 set DELAY 10",
    "joystick2 press",
    "joystick2 unpress",
    "joystick2 pull left",
    "joystick2 pull right",
    "joystick2 pull up",
    "joystick2 pull down",
    "joystick2 release x",
    "joystick2 release y",

    "paddle1 turn1 50",
    "paddle1 turn2 -50",
    "paddle1 press1",
    "paddle1 unpress1",
    "paddle1 press2",
    "paddle1 unpress2",
    "paddle2 turn1 0",
    "keypad1 press 1",
    "keypad1 unpress 1",
    "keypad2 press HASH",
    "keypad2 unpress HASH",

    "# Miscellaneous",
    "host",
    "config",
    "config diff",

    "regression",
    "regression set WATCHDOG 1000000",
    "regression set WATCHDOG 0",

    "shutdown",

    nullptr
};

}
