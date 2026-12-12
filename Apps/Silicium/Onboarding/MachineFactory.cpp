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
#include "VCCore/Media/ProgramCartridge.h"

#include <QDir>
#include <algorithm>
#include <QFile>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <span>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <vector>

using utl::IOError;
using namespace retro::vault;

fs::path
MachineFactory::create(const fs::path &path, const Spec &spec)
{
    // Don't leave a half-made machine behind if the original Roms are missing
    if (spec.rom == "native" && !nativeRoms(spec.platform, spec.model)) {
        throw IOError(IOError::FILE_NOT_FOUND, "Original ROM");
    }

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

namespace {

/* The Amiga models, mapped to the core's model presets. These are the ones
 * vAmiga offers in its settings. A preset configures the whole hardware (CPU,
 * chipset, CIAs, RTC, motherboard, memory, drives) and selects PAL.
 */
const std::map<std::string, const char *> amigaPresets = {

    { "a500",  "A500"  },
    { "a1000", "A1000" },
    { "a2000", "A2000" },
    { "a500+", "A500P" },
    { "a600",  "A600"  },
    { "a1200", "A1200" },
    { "a3000", "A3000" },
    { "a4000", "A4000" }
};

// Returns the checksums of the Roms an Amiga model shipped with, in order of preference
std::vector<u32> shippedRoms(const std::string &model)
{
    auto it = amigaPresets.find(model);
    return it != amigaPresets.end() ? RomManager::shippedAmigaRoms(it->second) : std::vector<u32>{};
}

/* The original Commodore Roms of a C64, identified by FNV-1a (see
 * RomsC64.cpp), in order of preference. All C64 models get the same set.
 */
const std::vector<std::vector<u64>> c64Roms = {

    // Basic V2
    { 0x20765FEA67A8762D },

    // Kernal V3, V2, V1
    { 0x4AF60EE54BEC9701, 0x4232D81CCD24FAAE, 0xFB166E49AF709AB8, 0x49A7074F1E6A896F },

    // Character Rom V1
    { 0xACC576F7B332AC15 },

    // VC1541 (MOS 251968-03, -02, -01, 355640-01)
    { 0x44BBA0EAC5898597, 0xB938E2DA07F4FE40, 0x361A1EC48F04F5A4, 0xA1D36980A17C8756 }
};

}

void
MachineFactory::scanRomLibraries()
{
    auto &manager = RomManager::shared();

    for (auto platform : { Platform::AMIGA, Platform::C64 }) {
        manager.addFolder(AppController::romLibraryDir(platform).toStdString());
    }
    manager.scanFolders();
}

std::optional<std::vector<fs::path>>
MachineFactory::nativeRoms(Platform platform, const std::string &model)
{
    const auto &manager = RomManager::shared();
    std::vector<fs::path> result;

    // Returns the first Rom the libraries hold
    auto first = [](const auto &checksums, auto lookup) -> std::optional<fs::path> {

        for (auto checksum : checksums) {
            if (auto path = lookup(checksum)) return path;
        }
        return {};
    };

    if (platform == Platform::AMIGA) {

        auto path = first(shippedRoms(model), [&](u32 crc) { return manager.getRomCRC32(crc); });
        if (!path) return {};
        result.push_back(*path);

    } else {

        for (const auto &checksums : c64Roms) {

            auto path = first(checksums, [&](u64 fnv) { return manager.getRomFNV64(fnv); });
            if (!path) return {};
            result.push_back(*path);
        }
    }

    return result;
}

std::string
MachineFactory::nativeRomName(const std::string &model)
{
    const auto &manager = RomManager::shared();
    const auto crcs = shippedRoms(model);

    // Name the Rom that would be installed, or the preferred one if none is available
    auto it = std::ranges::find_if(crcs, [&](u32 crc) { return manager.getRomCRC32(crc).has_value(); });
    auto traits = manager.resolveCRC32(it != crcs.end() ? *it : crcs.empty() ? 0 : crcs.front());

    if (!traits) return "Original ROM";
    if (traits->type == RomType::AMIGA_BOOT) return "Boot ROM";  // The full title doesn't fit
    return traits->title;
}

std::vector<u32>
MachineFactory::installNativeRoms(const Spec &spec, const fs::path &folder)
{
    auto roms = nativeRoms(spec.platform, spec.model);
    if (!roms) throw IOError(IOError::FILE_NOT_FOUND, "Original ROM");

    /* Both cores load workspace Roms by CRC32 (see Memory::romFileName() and
     * C64::romFileName()), whatever checksum identifies them in the database.
     */
    std::vector<u32> result;
    fs::create_directories(folder / "roms");

    for (const auto &rom : *roms) {

        auto crc = utl::Buffer<u8>(rom).crc32();
        copyMedium(rom, folder / "roms" / std::format("{:08x}.rom", crc));
        result.push_back(crc);
    }

    return result;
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
     * machine that still boots. They are stored as roms/<crc32>.rom and
     * installed by checksum, as Amiga::writeWorkspace() does (see
     * Memory::romFileName()), so a later save reuses these files rather than
     * leaving a second copy behind under a different name.
     *
     * Which Roms are bundled is decided in SiAmiga (see
     * SiAmController::initialize(), which installs the same AROS pair) --
     * keep the two in step.
     */
    std::vector<std::pair<u32, const char *>> roms;

    if (spec.rom == "native") {

        // The model's own Kickstart (or boot Rom), taken from SiAmiga's Rom library
        for (auto crc : installNativeRoms(spec, folder)) roms.push_back({ crc, "rom" });

    } else {

        if (spec.rom == "aros") {

            // AROS replaces Kickstart in two parts, and is useless without both.
            roms = { { CRC32_AROS_20260820, "rom" }, { CRC32_AROS_20260820_EXT, "ext" } };

        } else if (spec.rom == "kickslopstart") {

            // Kickslopstart occupies the Kickstart socket on its own (the build SiAmiga bundles)
            roms = { { CRC32_KICKSLOP_0_2_72, "rom" } };

        } else {

            // DiagROM occupies the Kickstart socket on its own.
            roms = { { CRC32_DIAG13, "rom" } };
        }

        fs::create_directories(folder / "roms");
        for (auto [crc, kind] : roms) {
            installBundledRom(crc, folder / "roms" / std::format("{:08x}.rom", crc));
        }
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
    // Model
    //

    /* The model comes first: selecting a model installs the Rom it shipped
     * with (see Amiga::set(ModelPreset)), which would replace the Roms below.
     */
    writeAmigaModel(os, spec);

    //
    // ROMs
    //

    for (auto [crc, kind] : roms) {
        os << "mem load " << kind << " crc=" << std::format("{:08X}", crc) << std::endl;
    }
    os << std::endl;

    //
    // Media
    //

    writeAmigaMedia(os, spec, folder);
}

void
MachineFactory::writeAmigaModel(std::ostream &os, const Spec &spec)
{
    auto it = amigaPresets.find(spec.model);
    if (it == amigaPresets.end()) throw std::runtime_error("Unknown Amiga model: " + spec.model);

    os << "amiga init " << it->second << std::endl;
    os << std::endl;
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

    if (spec.rom == "native") {

        // The original Commodore Roms, taken from SiC64's Rom library
        for (auto crc : installNativeRoms(spec, folder)) {
            os << "mem load rom crc=" << std::format("{:08X}", crc) << std::endl;
        }

    } else {

        os << "mem load openroms" << std::endl;
    }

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

bool
MachineFactory::convertToCartridge(const fs::path &prg, const fs::path &dest, const string &name)
{
    if (utl::lowercased(prg.extension().string()) != ".prg") return false;

    std::ifstream is(prg, std::ios::binary);
    const std::vector<u8> data { std::istreambuf_iterator<char>(is), {} };
    if (data.size() <= 2) return false;

    // The first two bytes are the load address
    const auto addr = u16(data[0] | data[1] << 8);
    const auto crt = vc64::makeProgramCartridge(std::span(data).subspan(2), addr, name);
    if (crt.empty()) return false;

    std::ofstream os(dest, std::ios::binary);
    if (!os) throw IOError(IOError::FILE_CANT_CREATE, dest);
    os.write(reinterpret_cast<const char *>(crt.data()), std::streamsize(crt.size()));
    if (!os) throw IOError(IOError::FILE_CANT_WRITE, dest);
    return true;
}

std::string
MachineFactory::writeC64Media(std::ostream &os, const Spec &spec, const fs::path &folder)
{
    /* The first disk, tape and cartridge are inserted by the config script,
     * under the names C64::saveWorkspace() uses (drive8.g64, ...). Further
     * media are copied under their own names, so the user can swap them in.
     *
     * A cartridge starts on its own. Otherwise a program is preferred over a
     * disk, and a disk over a tape. A program is converted into a cartridge,
     * as saving the workspace would lose it otherwise. In all other cases,
     * what starts the software goes into a startup script, which the emulator
     * runs whenever the machine is started from scratch.
     *
     * The free Roms have no replacement for the drive's Rom, so the drive
     * can't be used. A disk is started by flashing its first program
     * instead, which covers software that doesn't load anything else.
     */
    bool disk = false, tape = false, cartridge = false;
    fs::path program, diskProgram;
    string programName;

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
                    programName = medium.stem().string();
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

    // Only programs the user has chosen. A cartridge made from a disk would
    // get in the way when another disk is inserted.
    if (!programName.empty() && convertToCartridge(folder / program, folder / "expansion.crt", programName)) {

        os << "expansion attach expansion.crt" << std::endl;

        std::error_code ec;
        fs::remove(folder / program, ec);
        return "";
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
