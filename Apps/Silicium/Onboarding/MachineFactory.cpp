// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "MachineFactory.h"

#include "AppController.h"
#include "Images/AnyImage.h"
#include "Images/D64/D64File.h"
#include "Devices/Volume.h"
#include "FileSystems/CBM/FileSystem.h"
#include "Logger.h"
#include "RomManager.h"
#include "utl/abilities/Hashable.h"
#include "utl/io.h"

#include <QDir>
#include <QFile>
#include <fstream>
#include <sstream>
#include <unordered_map>

using utl::IOError;
using namespace retro::vault;

fs::path
MachineFactory::create(const fs::path &path, const Spec &spec)
{
    // Create the full file name of the RVM
    fs::path rvmPath = utl::makeUniquePath(utl::ensureExtension(path, RVMFile::suffix));

    // Create the RVM on disk
    RVMFile rvm(RVMFile::Create, rvmPath);

    // Update the manifest
    auto &manifest    = rvm.getManifest();
    manifest.name     = spec.name;
    manifest.platform = spec.platform;

    // Create the workspace
    const auto folder = prepareWorkspaceFolder(rvm);

    if (manifest.isAmiga()) {
        createAmigaWorkspace(rvm, spec, folder);
    } else {
        createC64Workspace(rvm, spec, folder);
    }

    // Save changes
    rvm.persist();

    return rvmPath;
}

MachineFactory::MediaKind
MachineFactory::classify(const fs::path &path)
{
    // Ask the image library first. It looks at the contents, not the name.
    try {

        if (auto info = AnyImage::about(path)) {

            switch (info->format) {

                case ImageFormat::ADF:
                case ImageFormat::ADZ:
                case ImageFormat::EADF:
                case ImageFormat::DMS:
                case ImageFormat::EXE:  return MediaKind::AMIGA_FLOPPY;
                case ImageFormat::HDF:
                case ImageFormat::HDZ:  return MediaKind::AMIGA_HARDDRIVE;
                case ImageFormat::D64:  return MediaKind::C64_DISK;

                default:
                    return MediaKind::UNKNOWN;
            }
        }

    } catch (...) { }

    // The C64 formats the image library doesn't know are told by their suffix
    static const std::unordered_map<string, MediaKind> table = {

        { ".g64", MediaKind::C64_DISK },
        { ".tap", MediaKind::C64_TAPE },
        { ".crt", MediaKind::C64_CARTRIDGE },
        { ".prg", MediaKind::C64_PROGRAM },
        { ".p00", MediaKind::C64_PROGRAM },
        { ".t64", MediaKind::C64_PROGRAM }
    };

    auto suffix = utl::lowercased(path.extension().string());
    if (auto it = table.find(suffix); it != table.end()) return it->second;

    return MediaKind::UNKNOWN;
}

std::optional<Platform>
MachineFactory::platformOf(MediaKind kind)
{
    switch (kind) {

        case MediaKind::AMIGA_FLOPPY:
        case MediaKind::AMIGA_HARDDRIVE:    return Platform::AMIGA;

        case MediaKind::C64_DISK:
        case MediaKind::C64_TAPE:
        case MediaKind::C64_CARTRIDGE:
        case MediaKind::C64_PROGRAM:        return Platform::C64;

        default:
            return std::nullopt;
    }
}

fs::path
MachineFactory::prepareWorkspaceFolder(RVMFile &rvm)
{
    /* The RVM was created moments ago and has nothing in it but a manifest,
     * so the workspace folder has to be brought into being before the config
     * script can be written into it.
     */
    const auto folder = rvm.root() / RVMFile::workspaceDir;

    std::error_code ec;
    fs::create_directories(folder, ec);
    if (ec) throw IOError(IOError::DIR_CANT_CREATE, folder);

    return folder;
}

void
MachineFactory::installBundledRom(u32 crc, const fs::path &dest)
{
    /* The Roms are embedded as Qt resources (see qt_add_resources(silicium,
     * "assets_files") in Apps/CMakeLists.txt), which std::filesystem cannot
     * read and RomManager therefore cannot scan -- the Hub has no Rom library
     * of its own the way SiAmiga does. So the resource folder is walked here
     * and the wanted Rom picked out by checksum rather than by file name: a
     * renamed or re-dated asset then fails loudly instead of quietly
     * installing the wrong Rom.
     */
    for (const auto &info : QDir(":/Roms").entryInfoList(QDir::Files)) {

        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly)) continue;

        const QByteArray data = file.readAll();
        const auto *addr = reinterpret_cast<const u8 *>(data.constData());

        if (utl::Hashable::crc32(addr, isize(data.size())) != crc) continue;

        std::ofstream os(dest, std::ios::binary);
        if (!os) throw IOError(IOError::FILE_CANT_CREATE, dest);

        os.write(data.constData(), std::streamsize(data.size()));
        if (!os) throw IOError(IOError::FILE_CANT_CREATE, dest);

        return;
    }

    throw IOError(IOError::FILE_NOT_FOUND, dest.filename());
}

void
MachineFactory::copyMedium(const fs::path &src, const fs::path &dest)
{
    std::error_code ec;
    fs::copy_file(src, dest, fs::copy_options::overwrite_existing, ec);
    if (ec) throw IOError(IOError::FILE_CANT_CREATE, dest);
}

void
MachineFactory::createAmigaWorkspace(RVMFile &rvm, const Spec &spec, const fs::path &folder)
{
    /* The Roms are copied into the workspace rather than referenced where they
     * happen to sit today: an RVM is meant to be self-contained, so that
     * moving it to another machine (or emptying the Rom library) leaves a
     * machine that still boots. 'rom.bin' and 'ext.bin' are the names
     * Amiga::saveWorkspace() uses, so a later save overwrites these rather
     * than leaving a second copy behind under a different name.
     *
     * Which Roms are bundled is decided in SiAmiga (see
     * SiAmController::initialize(), which installs the same AROS pair) --
     * keep the two in step.
     */
    if (spec.rom == "aros") {

        // AROS replaces Kickstart in two parts, and is useless without both.
        installBundledRom(CRC32_AROS_20260820, folder / "rom.bin");
        installBundledRom(CRC32_AROS_20260820_EXT, folder / "ext.bin");

    } else {

        // DiagROM occupies the Kickstart socket on its own.
        installBundledRom(CRC32_DIAG13, folder / "rom.bin");
    }

    const auto scriptFile = folder / "config.retrosh";
    std::ofstream os(scriptFile);
    if (!os) throw IOError(IOError::FILE_CANT_CREATE, scriptFile);

    //
    // Header
    //

    os << "# Created with Silicium " << AppController::version() << std::endl;
    os << std::endl;

    //
    // ROMs
    //

    os << "mem load rom rom.bin" << std::endl;
    if (spec.rom == "aros") os << "mem load ext ext.bin" << std::endl;
    os << std::endl;

    //
    // Model
    //

    writeAmigaModel(os, spec);

    //
    // Media
    //

    writeAmigaMedia(os, spec, folder);
}

void
MachineFactory::writeAmigaModel(std::ostream &os, const Spec &spec)
{
    const auto &model = spec.model;

    if (model == "a500") {

        os << "cpu set REVISION 68000" << std::endl;
        os << "cpu set OVERCLOCKING 0" << std::endl;
        os << "agnus set REVISION OCS" << std::endl;
        os << "denise set REVISION OCS" << std::endl;
        os << "mem set CHIP_RAM 512" << std::endl;
        os << "mem set SLOW_RAM 512" << std::endl;
        os << "mem set FAST_RAM 0" << std::endl;
    }

    if (model == "a1000") {

        os << "cpu set REVISION 68000" << std::endl;
        os << "cpu set OVERCLOCKING 0" << std::endl;
        os << "agnus set REVISION OCS_OLD" << std::endl;
        os << "denise set REVISION OCS" << std::endl;
        os << "mem set CHIP_RAM 512" << std::endl;
        os << "mem set SLOW_RAM 512" << std::endl;
        os << "mem set FAST_RAM 0" << std::endl;
    }

    if (model == "a2000") {

        os << "cpu set REVISION 68000" << std::endl;
        os << "cpu set OVERCLOCKING 0" << std::endl;
        os << "agnus set REVISION ECS_1MB" << std::endl;
        os << "denise set REVISION OCS" << std::endl;
        os << "mem set CHIP_RAM 512" << std::endl;
        os << "mem set SLOW_RAM 512" << std::endl;
        os << "mem set FAST_RAM 8192" << std::endl;
    }

    if (model == "a500+") {

        os << "cpu set REVISION 68000" << std::endl;
        os << "cpu set OVERCLOCKING 0" << std::endl;
        os << "agnus set REVISION ECS_2MB" << std::endl;
        os << "denise set REVISION ECS" << std::endl;
        os << "mem set CHIP_RAM 1024" << std::endl;
        os << "mem set SLOW_RAM 0" << std::endl;
        os << "mem set FAST_RAM 0" << std::endl;
    }

    if (model == "a1200") {

        // 68EC020 is the fastest CPU the core models; there is no plain 68020.
        os << "cpu set REVISION 68EC020" << std::endl;
        os << "cpu set OVERCLOCKING 2" << std::endl;
        os << "agnus set REVISION AGA" << std::endl;
        os << "denise set REVISION AGA" << std::endl;
        os << "mem set CHIP_RAM 2048" << std::endl;
        os << "mem set SLOW_RAM 0" << std::endl;
        os << "mem set FAST_RAM 0" << std::endl;
    }

    //
    // CIAs
    //

    const char *todBug = model == "a1200" ? "true" : "false";
    os << "ciaa set TODBUG " << todBug << std::endl;
    os << "ciab set TODBUG " << todBug << std::endl;

    //
    // Video format
    //

    os << "amiga set VIDEO_FORMAT PAL" << std::endl;
}

void
MachineFactory::writeAmigaMedia(std::ostream &os, const Spec &spec, const fs::path &folder)
{
    /* The media go into the config script rather than a startup script, and
     * under the names Amiga::saveWorkspace() uses (df0.adf, hd0.hdf, ...).
     * Saving the workspace removes every file it doesn't write itself, so
     * a startup script, or a disk sitting in the workspace under any other
     * name, would be gone after the first save. For the same reason, only
     * as many media are taken as there are drives.
     */
    isize floppies = 0, hardDrives = 0;

    for (const auto &medium : spec.media) {

        const auto suffix = utl::lowercased(medium.extension().string());

        switch (classify(medium)) {

            case MediaKind::AMIGA_FLOPPY:
            {
                if (floppies == 4) {
                    qCWarning(siLog) << "No free drive for" << medium.c_str();
                    break;
                }
                auto drive = "df" + std::to_string(floppies++);
                auto file = drive + suffix;
                copyMedium(medium, folder / file);

                if (drive != "df0") os << drive << " connect" << std::endl;
                os << drive << " insert " << file << std::endl;
                break;
            }
            case MediaKind::AMIGA_HARDDRIVE:
            {
                if (hardDrives == 4) {
                    qCWarning(siLog) << "No free hard drive for" << medium.c_str();
                    break;
                }
                auto drive = "hd" + std::to_string(hardDrives++);
                auto file = drive + suffix;
                copyMedium(medium, folder / file);

                os << drive << " attach " << file << std::endl;
                break;
            }
            default:
                break;
        }
    }
}

void
MachineFactory::createC64Workspace(RVMFile &rvm, const Spec &spec, const fs::path &folder)
{
    const auto scriptFile = folder / "config.retrosh";
    std::ofstream os(scriptFile);
    if (!os) throw IOError(IOError::FILE_CANT_CREATE, scriptFile);

    //
    // Header
    //

    os << "# Created with Silicium " << AppController::version() << std::endl;
    os << std::endl;

    //
    // Model
    //

    writeC64Model(os, spec);

    //
    // ROMs
    //

    os << "mem load openroms" << std::endl;

    //
    // Media
    //

    auto startup = writeC64Media(os, spec, folder);

    if (!startup.empty()) {

        const auto startupFile = folder / "startup.retrosh";
        std::ofstream ss(startupFile);
        if (!ss) throw IOError(IOError::FILE_CANT_CREATE, startupFile);
        ss << startup;

        rvm.getManifest().startup = "startup.retrosh";
    }
}

void
MachineFactory::writeC64Model(std::ostream &os, const Spec &spec)
{
    const std::unordered_map<string, string> table = {

        { "early", "c64 init PAL_OLD" },
        { "c64",   "c64 init PAL"     },
        { "c64ii", "c64 init PAL_II"  }
    };

    if (auto it = table.find(spec.model); it != table.end()) {
        os << it->second << std::endl;
    }
}

bool
MachineFactory::extractFirstProgram(const fs::path &disk, const fs::path &dest)
{
    try {

        D64File d64(disk);
        Volume volume(d64);
        cbm::FileSystem fs(volume);

        for (const auto &entry : fs.readDir()) {

            if (entry.getFileType() != cbm::FSFileType::PRG) continue;

            utl::Buffer<u8> buffer;
            fs.extractData(entry, buffer);
            if (buffer.size <= 2) continue;

            std::ofstream os(dest, std::ios::binary);
            if (!os) return false;
            os.write(reinterpret_cast<const char *>(buffer.ptr), std::streamsize(buffer.size));
            return bool(os);
        }

    } catch (...) { }

    return false;
}

std::string
MachineFactory::writeC64Media(std::ostream &os, const Spec &spec, const fs::path &folder)
{
    /* The first disk, tape and cartridge are inserted by the config script,
     * under the names C64::saveWorkspace() uses (drive8.g64, ...). Further
     * media are copied under their own names, so the user can swap them in.
     *
     * What starts the software goes into a startup script, which the Hub
     * runs whenever the machine is started from scratch. A cartridge starts
     * on its own. Otherwise a program is preferred over a disk, and a disk
     * over a tape.
     *
     * The free Roms have no replacement for the drive's Rom, so the drive
     * can't be used. A disk is started by flashing its first program
     * instead, which covers software that doesn't load anything else.
     */
    bool disk = false, tape = false, cartridge = false;
    fs::path program, diskProgram;

    for (const auto &medium : spec.media) {

        const auto suffix = utl::lowercased(medium.extension().string());

        switch (classify(medium)) {

            case MediaKind::C64_DISK:

                if (!disk) {
                    copyMedium(medium, folder / ("drive8" + suffix));
                    os << "drive8 insert drive8" << suffix << std::endl;
                    disk = true;

                    if (extractFirstProgram(medium, folder / "disk.prg")) {
                        diskProgram = "disk.prg";
                    }
                    continue;
                }
                break;

            case MediaKind::C64_TAPE:

                if (!tape) {
                    copyMedium(medium, folder / ("datasette" + suffix));
                    os << "datasette insert datasette" << suffix << std::endl;
                    tape = true;
                    continue;
                }
                break;

            case MediaKind::C64_CARTRIDGE:

                if (!cartridge) {
                    copyMedium(medium, folder / ("expansion" + suffix));
                    os << "expansion attach expansion" << suffix << std::endl;
                    cartridge = true;
                    continue;
                }
                break;

            case MediaKind::C64_PROGRAM:

                if (program.empty()) {
                    program = "program" + suffix;
                    copyMedium(medium, folder / program);
                    continue;
                }
                break;

            default:
                continue;
        }

        // Keep further media for swapping
        copyMedium(medium, folder / medium.filename());
    }

    std::stringstream ss;

    if (cartridge) return "";

    // A program on its own takes precedence over the one on the disk
    if (program.empty()) {
        program = diskProgram;
    } else if (!diskProgram.empty()) {
        std::error_code ec;
        fs::remove(folder / diskProgram, ec);
    }

    // Give the C64 time to boot
    ss << "wait 2" << std::endl;

    if (!program.empty()) {

        ss << "mem flash " << program.string() << std::endl;
        ss << "keyboard type run" << std::endl;

    } else if (disk) {

        // Requires the drive's Rom, which the user may add later.
        // One command, as two would type over each other.
        ss << "keyboard type text \"load\\\"*\\\",8,1\\nrun\\n\"" << std::endl;

    } else if (tape) {

        /* Only the loading is started. Typing RUN as well would not do: the
         * keyboard isn't scanned while the tape is read, and the free Kernal
         * empties the keyboard buffer when it is done, so there is no way to
         * queue RUN either. Many tapes start on their own; for the others,
         * the user types RUN. The device is given, as the free Kernal
         * defaults to the drive.
         */
        ss << "datasette play" << std::endl;
        ss << "keyboard type text \"load\\\"\\\",1\\n\"" << std::endl;

    } else {

        return "";
    }

    return ss.str();
}
