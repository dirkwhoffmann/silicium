// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "RVMFile.h"

#include <optional>
#include <string>
#include <vector>

using retro::vault::Platform;
using retro::vault::RVMFile;

/* Creates virtual machines.
 *
 * Shared by the setup assistant and the quick start (dropping a disk or
 * program onto the Hub), so that a model means the same machine either way.
 */
class MachineFactory {

public:

    // The kinds of media a machine can be created with
    enum class MediaKind {

        UNKNOWN,
        AMIGA_FLOPPY,       // ADF, ADZ, EADF, DMS, EXE
        AMIGA_HARDDRIVE,    // HDF, HDZ
        C64_DISK,           // D64, G64
        C64_TAPE,           // TAP
        C64_CARTRIDGE,      // CRT
        C64_PROGRAM         // PRG, P00, T64
    };

    // Describes the machine to create
    struct Spec {

        Platform platform = Platform::C64;
        std::string name = "Untitled";

        // Amiga: a500, a1000, a2000, a500+, a600, a1200, a3000, a4000. C64: early, c64, c64ii.
        std::string model;

        /* Amiga: aros, diag, kickslopstart, native. C64: mega, native. 'native' stands for
         * the Roms the model shipped with, taken from the emulator's Rom
         * library (see nativeRoms()).
         */
        std::string rom = "aros";

        // Media to copy into the machine and insert
        std::vector<utl::fs::path> media;
    };


    //
    // Methods
    //

public:

    /* Creates a machine. The suffix is added to 'path' if missing, and the
     * name is made unique. Returns the path of the new machine. Throws on
     * error.
     */
    static utl::fs::path create(const utl::fs::path &path, const Spec &spec);

    // Determines what kind of medium a file is
    static MediaKind classify(const utl::fs::path &path);

    // Returns the platform a medium belongs to
    static std::optional<Platform> platformOf(MediaKind kind);

    /* Rescans the Rom libraries of all emulators. The emulators add Roms to
     * them, so call this before asking for native Roms.
     */
    static void scanRomLibraries();

    /* Returns the files holding the Roms the model shipped with, one per Rom
     * the machine needs: the Kickstart (or boot Rom) of an Amiga, and Basic,
     * Kernal, Character and VC1541 Rom of a C64. Returns nothing if the Rom
     * libraries lack one of them.
     */
    static std::optional<std::vector<utl::fs::path>> nativeRoms(Platform platform, const std::string &model);

    // Returns a short name for the native Rom of an Amiga model (e.g., "Kickstart 1.3")
    static std::string nativeRomName(const std::string &model);

private:

    static void createAmigaWorkspace(RVMFile &rvm, const Spec &spec, const utl::fs::path &folder);
    static void createC64Workspace(RVMFile &rvm, const Spec &spec, const utl::fs::path &folder);

    // Creates the workspace folder of a freshly made RVM and returns its path
    static utl::fs::path prepareWorkspaceFolder(RVMFile &rvm);

    /* Writes the bundled Rom with this checksum to 'dest'. Throws if no
     * embedded Rom carries it.
     */
    static void installBundledRom(utl::u32 crc, const utl::fs::path &dest);

    // Writes the first program on a D64 disk to 'dest'. Returns false if
    // there is none, or the disk can't be read.
    static bool extractFirstProgram(const utl::fs::path &disk, const utl::fs::path &dest);

    /* Copies the native Roms into the workspace as roms/<crc32>.rom and
     * returns their checksums. Throws if a Rom is missing.
     */
    static std::vector<utl::u32> installNativeRoms(const Spec &spec, const utl::fs::path &folder);

    /* Converts a PRG file into a cartridge that starts it. Returns false if
     * that isn't possible, e.g., as the program doesn't start with a BASIC
     * line.
     */
    static bool convertToCartridge(const utl::fs::path &prg, const utl::fs::path &dest, const std::string &name);

    // Copies a medium into the workspace under a new name
    static void copyMedium(const utl::fs::path &src, const utl::fs::path &dest);

    // Writes the config script lines selecting a model
    static void writeAmigaModel(std::ostream &os, const Spec &spec);
    static void writeC64Model(std::ostream &os, const Spec &spec);

    // Writes the config script lines inserting the media. The C64 variant
    // returns a startup script, or an empty string if none is needed.
    static void writeAmigaMedia(std::ostream &os, const Spec &spec, const utl::fs::path &folder);
    static std::string writeC64Media(std::ostream &os, const Spec &spec, const utl::fs::path &folder);
};
