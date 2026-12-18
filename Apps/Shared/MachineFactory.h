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

#include <QString>
#include <optional>
#include <string>
#include <vector>

using retro::vault::Platform;
using retro::vault::RVMFile;

/* Creates virtual machines.
 *
 * Shared by the setup assistant and the quick start (dropping a disk or
 * program onto the Hub), so that a model means the same machine either way.
 * The emulator apps use it to create a machine when they are started without
 * one (see createUntitled()).
 */
class MachineFactory {

public:

    // The kinds of media a machine can be created with
    enum class MediaKind {

        UNKNOWN,
        AMIGA_FLOPPY,       // ADF, ADZ, EADF, DMS, EXE
        AMIGA_HARDDRIVE,    // HDF, HDZ
        C64_DISK,           // D64, G64, T64
        C64_TAPE,           // TAP
        C64_CARTRIDGE,      // CRT
        C64_PROGRAM,        // PRG, P00
        ATARI_CARTRIDGE     // A26, BIN, and the suffixes of the cartridge types
    };

    // Describes the machine to create
    struct Spec {

        Platform platform = Platform::C64;
        std::string name = "Untitled";

        // Amiga: a500, a1000, a2000, a500+, a600, a1200, a3000, a4000. C64: early, c64, c64ii.
        // Atari: auto (the TV standard is detected from the game), ntsc, pal, secam.
        std::string model;

        /* Amiga: aros, diag, kickslopstart, native. C64: mega, native. 'native' stands for
         * the Roms the model shipped with, taken from the emulator's Rom
         * library (see nativeRoms()). An Atari has no Roms.
         */
        std::string rom = "aros";

        // Media to copy into the machine and insert
        std::vector<utl::fs::path> media;

        // Atari: attaches the built-in test cartridge if the media hold no cartridge
        bool testCartridge = false;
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

    /* Creates the machine an emulator app runs when it is started without one.
     * It is called "Untitled" and replaces the one from the previous start, so
     * the user has to save it under another name to keep it. Returns the path
     * of the machine. Throws on error.
     */
    static utl::fs::path createUntitled(const Spec &spec);

    // Returns the folder new machines are created in (the app's data folder)
    static QString defaultFolder();

    /* Returns the location for a new machine of the given name in the default
     * folder, which is created if necessary. Throws if that fails.
     */
    static QString defaultPath(const QString &name);

    // Removes the characters a file name can't hold
    static QString stripIllegalCharacters(QString name);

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
    static void createAtariWorkspace(const Spec &spec, const utl::fs::path &folder);

    // Creates the workspace folder of a freshly made RVM and returns its path
    static utl::fs::path prepareWorkspaceFolder(RVMFile &rvm);

    /* Writes the bundled Rom with this checksum to 'dest'. Throws if no
     * embedded Rom carries it.
     */
    static void installBundledRom(utl::u32 crc, const utl::fs::path &dest);

    /* Copies the native Roms into the workspace as roms/<crc32>.rom and
     * returns their checksums. Throws if a Rom is missing.
     */
    static std::vector<utl::u32> installNativeRoms(const Spec &spec, const utl::fs::path &folder);

    /* Converts a PRG or P00 file into a cartridge that starts it. Returns
     * false if that isn't possible, e.g., as the program isn't located at the
     * start of the BASIC memory.
     */
    static bool convertToCartridge(const utl::fs::path &program, const utl::fs::path &dest);

    // Copies a medium into the workspace under a new name
    static void copyMedium(const utl::fs::path &src, const utl::fs::path &dest);

    // Writes the config script lines selecting a model
    static void writeAmigaModel(std::ostream &os, const Spec &spec);
    static void writeC64Model(std::ostream &os, const Spec &spec);

    // Writes the config script lines inserting the media
    static void writeAmigaMedia(std::ostream &os, const Spec &spec, const utl::fs::path &folder);
    static void writeC64Media(std::ostream &os, const Spec &spec, const utl::fs::path &folder);
};
