// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "MediaArchive.h"
#include <map>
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
 * one (see createUntitled()), or with media instead of a machine (see
 * quickStart()).
 */
class MachineFactory {

public:

    // The kinds of media a machine can be created with
    enum class MediaKind {

        UNKNOWN,
        AMIGA_FLOPPY,       // ADF, ADZ, EADF, DMS, EXE
        AMIGA_HARDDRIVE,    // HDF, HDZ
        AMIGA_CD,           // ISO, CUE, BIN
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

        // Amiga: a500, a1000, a2000, a500+, a600, a1200, a3000, a4000, cd32, cdtv.
        // C64: early, c64, c64ii.
        // Atari: auto (the TV standard is detected from the game), ntsc, pal, secam.
        std::string model;

        /* Amiga: aros, diag, kickslopstart, native. C64: mega, native. 'native' stands for
         * the Roms the model shipped with, taken from the emulator's Rom
         * library (see nativeRoms()). An Atari has no Roms.
         */
        std::string rom = "aros";

        // Media to copy into the machine and insert
        std::vector<utl::fs::path> media;

        // Keeps the media that were unpacked from archives until the machine is created
        std::vector<MediaFile> unpacked;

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

    // A medium in an archive or a folder. The path is empty if it has to be unpacked.
    struct ArchivedMedium { QString name; MediaKind kind; utl::fs::path path; };

    /* Determines what kinds of media an archive or a folder contains. The media
     * are sorted naturally. Files are only unpacked if the suffix is ambiguous.
     * Throws on error.
     */
    static std::vector<ArchivedMedium> classifyArchive(const utl::fs::path &path);

    // Compact discs with their locations (see MediaArchive::url())
    using Discs = std::map<QString, MediaFile>;

    /* Unpacks the compact discs in those files that are archives. This takes a
     * while, so quickStart() accepts the result. The function can be called in
     * any thread. Throws on error.
     */
    static Discs unpackDiscs(const std::vector<utl::fs::path> &files);

    /* Returns the model a set of compact discs was made for ("cd32" or "cdtv").
     * Discs that can't be told apart are assigned to the CD32.
     */
    static std::string discModel(const std::vector<utl::fs::path> &discs);

    // Checks if an Amiga model has a CD-ROM drive
    static bool playsDiscs(const std::string &model);

    // Returns the platform a medium belongs to
    static std::optional<Platform> platformOf(MediaKind kind);

    /* Rescans the Rom libraries of all emulators. The emulators add Roms to
     * them, so call this before asking for native Roms.
     */
    static void scanRomLibraries();

    /* Returns the files holding the Roms the model shipped with, one per Rom
     * the machine needs: the Kickstart (or boot Rom) of an Amiga (followed by the
     * extended Rom of a CD32 or CDTV), and Basic,
     * Kernal, Character and VC1541 Rom of a C64. Returns nothing if the Rom
     * libraries lack one of them.
     */
    static std::optional<std::vector<utl::fs::path>> nativeRoms(Platform platform, const std::string &model);

    // Returns a short name for the native Rom of an Amiga model (e.g., "Kickstart 1.3")
    static std::string nativeRomName(const std::string &model);


    //
    // Quick start
    //

    /* A quick start creates a machine for a few media files. It is set up as
     * the platform's quick start setting says (Settings > Emulators in
     * Silicium). Used by the Hub when files are dropped onto it, and by the
     * emulator apps when they are started with media instead of a machine.
     */

    // The models and Roms a quick start can set up, in menu order (see Spec)
    static const std::vector<std::string> &quickStartModels(Platform platform);
    static const std::vector<std::string> &quickStartRoms(Platform platform);

    // Returns the stored setting, or the factory default if it is invalid
    static std::string quickStartModel(Platform platform);
    static std::string quickStartRom(Platform platform);

    /* Returns the Roms that are installed for a Rom choice: the free
     * replacement if the original Roms are missing in the Rom libraries.
     */
    static std::string effectiveRom(Platform platform, const std::string &model, const std::string &rom);

    /* Returns the machine a quick start creates: the platform, model and Roms,
     * without media. A model can be given to override the setting's model.
     */
    static Spec quickStartSpec(Platform platform, const std::string &model = "");

    /* Returns the machine a quick start creates for some files. The files
     * belonging to the platform become the media, sorted naturally, so that
     * "Disk 2" comes before "Disk 10". The machine is named after the first.
     * An archive or a folder stands for the media inside and gives the machine
     * its name. Discs that haven't been unpacked yet are unpacked.
     * Throws if none of the files belongs to the platform.
     *
     * A compact disc always creates a CD32 or a CDTV with its original Roms,
     * because no other machine can read it. If the given model is neither of
     * them, the disc decides (see discModel()). Throws if the Roms are missing.
     */
    static Spec quickStart(Platform platform, const std::vector<utl::fs::path> &files, const std::string &model = "",
                           const Discs &unpackedDiscs = {});

    // Derives a machine name from the name of a medium (without the suffix)
    static QString machineName(QString name);

    /* Returns the machine an emulator app runs for the files given on its
     * command line:
     *
     *   - a virtual machine: the machine itself
     *   - media, such as disks or cartridges: a new machine with the media
     *     inside, set up by the quick start setting
     *   - nothing: a new machine set up by the quick start setting. An Atari
     *     runs the built-in test cartridge.
     *
     * New machines are created by createUntitled(). Throws on error.
     */
    static utl::fs::path machineForArguments(Platform platform, const QStringList &files);

    /* Returns the headline of the error message shown when
     * machineForArguments() fails. The exception tells the cause.
     */
    static QString argumentsFailure(const QStringList &files);

private:

    // Determines the kind of a file in an archive
    static MediaKind classify(MediaArchive &archive, const MediaArchive::Entry &entry);

    static void createAmigaWorkspace(RVMFile &rvm, const Spec &spec, const utl::fs::path &folder);
    static void createC64Workspace(RVMFile &rvm, const Spec &spec, const utl::fs::path &folder);
    static void createAtariWorkspace(RVMFile &rvm, const Spec &spec, const utl::fs::path &folder);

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

    // Copies a medium into the media folder of the machine (see RVMFile::mediaDir)
    static void keepMedium(const utl::fs::path &medium, const utl::fs::path &mediaFolder);

    // Writes the config script lines selecting a model
    static void writeAmigaModel(std::ostream &os, const Spec &spec);
    static void writeC64Model(std::ostream &os, const Spec &spec);

    // Writes the config script lines inserting the media
    static void writeAmigaMedia(std::ostream &os, const Spec &spec, const utl::fs::path &folder, const utl::fs::path &mediaFolder);
    static void writeC64Media(std::ostream &os, const Spec &spec, const utl::fs::path &folder, const utl::fs::path &mediaFolder);
};
