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
#include "Carts/CartDetector.h"
#include "Carts/CartManager.h"
#include "Images/AnyImage.h"
#include "Logger.h"
#include "Preferences.h"
#include "RomManager.h"
#include "utl/abilities/Hashable.h"
#include "utl/io.h"
#include "VCCore/Media/ProgramCartridge.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <algorithm>
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <format>
#include <fstream>
#include <iterator>
#include <map>
#include <span>
#include <sstream>
#include <string_view>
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
    } else if (manifest.isAtari2600()) {
        createAtariWorkspace(rvm, spec, folder);
    } else {
        createC64Workspace(rvm, spec, folder);
    }

    // Save changes
    rvm.persist();

    return rvmPath;
}

fs::path
MachineFactory::createUntitled(const Spec &spec)
{
    const auto path = fs::path(defaultPath("Untitled").toStdWString());

    // Replace the machine of the previous start
    if (fs::exists(path) && !RVMFile::about(path)) {
        throw IOError(IOError::FILE_CANT_CREATE, path);
    }
    fs::remove_all(path);

    return create(path, spec);
}

QString
MachineFactory::defaultFolder()
{
    // The app's data folder (e.g., ~/Library/Application Support/dirkwhoffmann/Silicium)
    auto appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(appData).filePath("Machines");
}

QString
MachineFactory::stripIllegalCharacters(QString name)
{
    static const QRegularExpression illegal(R"([/\\:*?"<>|])");
    return name.remove(illegal).simplified();
}

QString
MachineFactory::defaultPath(const QString &name)
{
    const auto folder = defaultFolder();
    if (!QDir().mkpath(folder)) {
        throw std::runtime_error("Can't create folder " + folder.toStdString() + ".");
    }

    auto fileName = stripIllegalCharacters(name);

    // Don't create hidden files
    while (fileName.startsWith('.')) fileName.remove(0, 1);
    if (fileName.isEmpty()) fileName = "Untitled";

    // Add the suffix here to preserve names with a dot, such as "Kick 1.3"
    return QDir(folder).filePath(fileName + ".rvm");
}

/* Cartridges of the Atari 2600 carry no signature. Files with the official suffix
 * are taken for granted. Files with a common suffix have to look like one.
 */
static bool
isAtariCartridge(const fs::path &path)
{
    const auto suffix = utl::lowercased(path.extension().string());

    if (suffix == ".a26") return true;
    if (suffix != ".bin" && CartDetector::typeOf(path) == CartType::UNKNOWN) return false;

    // The largest cartridges hold 512 KB
    std::error_code ec;
    if (auto size = fs::file_size(path, ec); ec || size > 512 * 1024) return false;

    try {

        utl::Buffer<u8> image(path);
        const std::span<const u8> bytes { image.ptr, usize(image.size) };

        // The Roms of the C64 and the Amiga often come as .bin files, too
        if (retro::vault::RomManager::shared().identify(bytes)) return false;

        const auto info = CartManager::identify(bytes, path);
        if (!info || info->type == CartType::UNKNOWN) return false;
        if (info->listed) return true;

        // The program starts in the cartridge, i.e., at an address with bit 12 set
        return image.size >= 2048 && image.size % 1024 == 0 && (image.ptr[image.size - 3] & 0x10);

    } catch (...) { return false; }
}

/* Checks for the image of a compact disc (as CdImage::isCompatible() does, which
 * is out of reach for the Hub). BIN files are used by many other programs, too.
 * They have to start with the sync pattern of a raw sector or contain an ISO 9660
 * file system.
 */
static bool
isDiscImage(const fs::path &path)
{
    const auto suffix = utl::lowercased(path.extension().string());

    if (fs::is_directory(path)) return false;
    if (suffix == ".iso" || suffix == ".cue") return true;
    if (suffix != ".bin") return false;

    std::ifstream is(path, std::ios::binary);

    char sync[12] = { };
    is.read(sync, sizeof(sync));
    if (std::string_view(sync, 12) == std::string_view("\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\x00", 12)) return true;

    char id[5] = { };
    is.clear();
    is.seekg(16 * 2048 + 1);
    is.read(id, sizeof(id));
    return std::string_view(id, 5) == "CD001";
}

/* Returns the binary file holding the first track of a disc image. This is the
 * image itself, except for CUE sheets, which refer to other files. Returns an
 * empty path if the file can't be found.
 */
static fs::path
discData(const fs::path &path)
{
    if (utl::lowercased(path.extension().string()) != ".cue") return path;

    std::ifstream sheet(path);

    for (const auto &name : MediaArchive::sheetFiles(sheet)) {

        const auto folder = path.parent_path();

        std::error_code ec;
        if (fs::is_regular_file(folder / name, ec)) return folder / name;

        // Ignore the folder and the case (as CdImage::locate() does)
        const auto pos = name.find_last_of("/\\");
        const auto file = utl::lowercased(pos == string::npos ? name : name.substr(pos + 1));

        for (const auto &it : fs::directory_iterator(folder.empty() ? "." : folder, ec)) {
            if (utl::lowercased(it.path().filename().string()) == file) return it.path();
        }
        break;
    }
    return {};
}

/* Checks if a disc was made for the CDTV. Most of these discs have a file named
 * CDTV.TM in the root folder. The Extended Rom of the CDTV looks for it.
 */
static bool
isCdtvDisc(const fs::path &path)
{
    static constexpr isize blockSize = 2048;

    std::ifstream is(discData(path), std::ios::binary);
    if (!is) return false;

    // Determine whether the file contains raw sectors or the user data only
    char header[16] = { };
    is.read(header, sizeof(header));
    const bool raw = std::string_view(header, 12) == std::string_view("\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\x00", 12);
    const isize sectorSize = raw ? 2352 : blockSize;
    const isize offset = !raw ? 0 : header[15] == 2 ? 24 : 16;

    u8 block[blockSize];
    auto read = [&](isize nr) {

        is.clear();
        is.seekg(std::streamoff(nr) * sectorSize + offset);
        is.read((char *)block, blockSize);
        return is.gcount() == blockSize;
    };
    auto read32 = [&](isize pos) {

        return u32(block[pos]) | u32(block[pos + 1]) << 8 | u32(block[pos + 2]) << 16 | u32(block[pos + 3]) << 24;
    };

    // The primary volume descriptor contains the location of the root folder
    if (!read(16) || std::string_view((char *)block + 1, 5) != "CD001") return false;
    const isize start = read32(156 + 2);
    const isize count = std::min(isize(64), (isize(read32(156 + 10)) + blockSize - 1) / blockSize);

    for (isize i = 0; i < count && read(start + i); i++) {

        // Each entry starts with its size. A size of zero ends the block.
        for (isize pos = 0; pos + 33 < blockSize && block[pos]; pos += block[pos]) {

            const auto length = std::min(isize(block[pos + 32]), blockSize - pos - 33);
            const auto name = utl::lowercased(string((char *)block + pos + 33, usize(length)));

            // The name may be followed by a version number
            if (name.substr(0, name.find(';')) == "cdtv.tm") return true;
        }
    }
    return false;
}

string
MachineFactory::discModel(const std::vector<fs::path> &discs)
{
    return std::ranges::any_of(discs, isCdtvDisc) ? "cdtv" : "cd32";
}

bool
MachineFactory::playsDiscs(const string &model)
{
    return model == "cd32" || model == "cdtv";
}

MachineFactory::MediaKind
MachineFactory::classify(const fs::path &path)
{
    if (isDiscImage(path)) return MediaKind::AMIGA_CD;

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
        { ".t64", MediaKind::C64_DISK },
        { ".tap", MediaKind::C64_TAPE },
        { ".crt", MediaKind::C64_CARTRIDGE },
        { ".prg", MediaKind::C64_PROGRAM },
        { ".p00", MediaKind::C64_PROGRAM }
    };

    auto suffix = utl::lowercased(path.extension().string());
    if (auto it = table.find(suffix); it != table.end()) return it->second;

    return isAtariCartridge(path) ? MediaKind::ATARI_CARTRIDGE : MediaKind::UNKNOWN;
}

MachineFactory::MediaKind
MachineFactory::classify(MediaArchive &archive, const MediaArchive::Entry &entry)
{
    // Unpacking a disc takes a while. Look at the contents only if the file is in a folder.
    if (entry.disc) {

        if (!archive.isFolder()) return MediaKind::AMIGA_CD;
        if (classify(archive.unpack(entry.index).path()) == MediaKind::AMIGA_CD) return MediaKind::AMIGA_CD;
    }

    // In most cases, the suffix is sufficient
    static const std::unordered_map<string, MediaKind> table = {

        { "adf",  MediaKind::AMIGA_FLOPPY },
        { "adz",  MediaKind::AMIGA_FLOPPY },
        { "eadf", MediaKind::AMIGA_FLOPPY },
        { "dms",  MediaKind::AMIGA_FLOPPY },
        { "hdf",  MediaKind::AMIGA_HARDDRIVE },
        { "hdz",  MediaKind::AMIGA_HARDDRIVE },
        { "d64",  MediaKind::C64_DISK },
        { "g64",  MediaKind::C64_DISK },
        { "t64",  MediaKind::C64_DISK },
        { "tap",  MediaKind::C64_TAPE },
        { "crt",  MediaKind::C64_CARTRIDGE },
        { "prg",  MediaKind::C64_PROGRAM },
        { "p00",  MediaKind::C64_PROGRAM },
        { "a26",  MediaKind::ATARI_CARTRIDGE }
    };

    const auto suffix = entry.suffix.toStdString();
    if (auto it = table.find(suffix); it != table.end()) return it->second;

    // These files have to be examined. All of them are small. Larger ones are something else.
    if (entry.size > 2 * 1024 * 1024) return MediaKind::UNKNOWN;
    if (suffix == "exe" || suffix == "bin" || CartDetector::typeOf("file." + suffix) != CartType::UNKNOWN) {

        try {

            const auto file = archive.unpack(entry.index, 2 * 1024 * 1024);
            const auto kind = classify(file.path());
            return kind == MediaKind::AMIGA_CD ? MediaKind::UNKNOWN : kind;

        } catch (...) { }
    }
    return MediaKind::UNKNOWN;
}

std::vector<MachineFactory::ArchivedMedium>
MachineFactory::classifyArchive(const fs::path &path)
{
    MediaArchive archive(path);
    std::vector<ArchivedMedium> result;

    for (const auto &entry : archive.entries()) {

        const auto kind = classify(archive, entry);
        if (kind == MediaKind::UNKNOWN) continue;

        result.push_back({ entry.name, kind, archive.isFolder() ? archive.unpack(entry.index).path() : fs::path() });
    }
    return result;
}

MachineFactory::Discs
MachineFactory::unpackDiscs(const std::vector<fs::path> &files)
{
    Discs result;

    for (const auto &file : files) {

        if (!MediaArchive::isArchive(file)) continue;

        MediaArchive archive(file);
        for (const auto &entry : archive.entries()) {
            if (entry.disc) result[archive.url(entry).toString()] = archive.unpack(entry.index);
        }
    }
    return result;
}

std::optional<Platform>
MachineFactory::platformOf(MediaKind kind)
{
    switch (kind) {

        case MediaKind::AMIGA_FLOPPY:
        case MediaKind::AMIGA_HARDDRIVE:
        case MediaKind::AMIGA_CD:           return Platform::AMIGA;

        case MediaKind::C64_DISK:
        case MediaKind::C64_TAPE:
        case MediaKind::C64_CARTRIDGE:
        case MediaKind::C64_PROGRAM:        return Platform::C64;

        case MediaKind::ATARI_CARTRIDGE:    return Platform::ATARI2600;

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
    { "a4000", "A4000" },
    { "cd32",  "CD32"  },
    { "cdtv",  "CDTV"  }
};

// Returns the checksums of the Roms an Amiga model shipped with, in order of preference
std::vector<u32> shippedRoms(const std::string &model)
{
    // The CDTV and the A500 share the same Kickstart
    auto it = amigaPresets.find(model == "cdtv" ? "a500" : model);
    return it != amigaPresets.end() ? RomManager::shippedAmigaRoms(it->second) : std::vector<u32>{};
}

// Returns the checksums of the extended Roms an Amiga model can start with, in order of preference
std::vector<u32> extendedRoms(const std::string &model)
{
    if (model == "cd32") return { CRC32_CD32_EXT_ROM_40_060 };
    if (model == "cdtv") return { CRC32_CDTV_EXT_ROM_1_0, CRC32_CDTV_EXT_ROM_2_3, CRC32_CDTV_EXT_ROM_2_7 };
    return { };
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

        // The CD32 and the CDTV don't start a disc without their extended Rom
        if (const auto crcs = extendedRoms(model); !crcs.empty()) {

            auto ext = first(crcs, [&](u32 crc) { return manager.getRomCRC32(crc); });
            if (!ext) return {};
            result.push_back(*ext);
        }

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
    /* The Roms are embedded as Qt resources, which std::filesystem cannot
     * read and RomManager therefore cannot scan -- the Hub has no Rom library
     * of its own the way SiAmiga does. So the resource folder is walked here
     * and the wanted Rom picked out by checksum rather than by file name: a
     * renamed or re-dated asset then fails loudly instead of quietly
     * installing the wrong Rom. The Hub only contains the Roms used here (see
     * SI_ASSETS_silicium in Apps/CMakeLists.txt).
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

        // The model's own Kickstart (or boot Rom), taken from SiAmiga's Rom library.
        // A second Rom is an extended Rom (see nativeRoms).
        for (auto crc : installNativeRoms(spec, folder)) roms.push_back({ crc, roms.empty() ? "rom" : "ext" });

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

    // Aros needs its extension at the standard location. The CDTV uses a different one.
    if (spec.rom == "aros" && spec.model == "cdtv") os << "mem set EXT_START 0xE0" << std::endl;
    os << std::endl;

    //
    // Media
    //

    writeAmigaMedia(os, spec, folder, rvm.root() / RVMFile::mediaDir);
}

void
MachineFactory::writeAmigaModel(std::ostream &os, const Spec &spec)
{
    auto it = amigaPresets.find(spec.model);
    if (it == amigaPresets.end()) throw std::runtime_error("Unknown Amiga model: " + spec.model);

    os << "amiga init " << it->second << std::endl;
    os << std::endl;
}

// Quotes a path for RetroShell. A brace group is taken literally, so only paths containing
// braces themselves need escape characters (see Amiga::saveWorkspace).
static std::string
quotePath(const fs::path &path)
{
    const auto name = path.string();
    if (name.find_first_of("{}\\") == std::string::npos) return "{" + name + "}";

    std::string result = "\"";
    for (auto c : name) {
        if (c == '"' || c == '{' || c == '}') result += '\\';
        result += c;
    }
    return result + "\"";
}

void
MachineFactory::keepMedium(const fs::path &medium, const fs::path &mediaFolder)
{
    fs::create_directories(mediaFolder);
    copyMedium(medium, utl::makeUniquePath(mediaFolder / medium.filename()));
}

void
MachineFactory::writeAmigaMedia(std::ostream &os, const Spec &spec, const fs::path &folder, const fs::path &mediaFolder)
{
    /* The media are inserted by the config script, under the names
     * Amiga::saveWorkspace() uses (df0.adf, hd0.hdf, ...). Saving the
     * workspace removes every file it doesn't write itself, so a disk sitting
     * in the workspace under any other name would be gone after the first
     * save. For the same reason, only as many hard drives are taken as there
     * are slots.
     *
     * All floppy disks are kept in the media folder, too, where the user can
     * insert them from. Only the first one starts in a drive. Extra drives
     * cost memory and some old games don't cope with them.
     */
    isize hardDrives = 0;
    bool floppy = false, disc = false;

    for (const auto &medium : spec.media) {

        const auto suffix = utl::lowercased(medium.extension().string());

        switch (classify(medium)) {

            case MediaKind::AMIGA_FLOPPY:
            {
                keepMedium(medium, mediaFolder);

                if (std::exchange(floppy, true)) break;

                const auto file = "df0" + suffix;
                copyMedium(medium, folder / file);

                // All models except the CD32 and the CDTV have an internal drive
                if (playsDiscs(spec.model)) os << "df0 set CONNECT true" << std::endl;
                os << "df0 insert " << file << std::endl;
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
            case MediaKind::AMIGA_CD:
            {
                // The disc is stored in the media folder only, because it is never modified
                const auto file = RVMFile::importDisc(medium, mediaFolder);
                if (std::exchange(disc, true)) break;

                // Written as Amiga::writeWorkspace() does
                os << "try { cd0 insert " << quotePath(file.lexically_relative(folder)) << " }" << std::endl;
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

    writeC64Media(os, spec, folder, rvm.root() / RVMFile::mediaDir);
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
MachineFactory::convertToCartridge(const fs::path &program, const fs::path &dest)
{
    std::ifstream is(program, std::ios::binary);
    const std::vector<u8> bytes { std::istreambuf_iterator<char>(is), {} };
    std::span<const u8> data(bytes);

    // A P00 file is a PRG file with a header of 26 bytes
    static constexpr std::string_view signature = "C64File";
    static constexpr usize headerSize = 26;

    if (data.size() >= headerSize && std::equal(signature.begin(), signature.end(), data.begin())) {
        data = data.subspan(headerSize);
    }
    if (data.size() <= 2) return false;

    // The first two bytes are the load address
    const auto addr = u16(data[0] | data[1] << 8);
    const auto crt = vc64::makeProgramCartridge(data.subspan(2), addr, program.stem().string());
    if (crt.empty()) return false;

    std::ofstream os(dest, std::ios::binary);
    if (!os) throw IOError(IOError::FILE_CANT_CREATE, dest);
    os.write(reinterpret_cast<const char *>(crt.data()), std::streamsize(crt.size()));
    if (!os) throw IOError(IOError::FILE_CANT_WRITE, dest);
    return true;
}

void
MachineFactory::writeC64Media(std::ostream &os, const Spec &spec, const fs::path &folder, const fs::path &mediaFolder)
{
    /* The first disk, tape and cartridge are inserted by the config script,
     * under the names C64::saveWorkspace() uses (drive8.g64, ...). All media
     * are kept in the media folder, too, where the user can insert them from.
     *
     * Nothing is loaded or started, apart from cartridges, which start on
     * their own. A program is converted into a cartridge, unless there is one
     * already. If that isn't possible, it is put on a disk.
     */
    bool disk = false, tape = false, cartridge = false;
    std::vector<fs::path> programs;

    auto insertDisk = [&](const fs::path &medium) {

        if (std::exchange(disk, true)) return;

        const auto file = "drive8" + utl::lowercased(medium.extension().string());
        copyMedium(medium, folder / file);
        os << "drive8 insert " << file << std::endl;
    };

    auto insertTape = [&](const fs::path &medium) {

        if (std::exchange(tape, true)) return;

        const auto file = "datasette" + utl::lowercased(medium.extension().string());
        copyMedium(medium, folder / file);
        os << "datasette insert " << file << std::endl;
    };

    auto attachCartridge = [&](const fs::path &medium) {

        if (std::exchange(cartridge, true)) return;

        copyMedium(medium, folder / "expansion.crt");
        os << "expansion attach expansion.crt" << std::endl;
    };

    auto attachProgram = [&](const fs::path &medium) {

        if (cartridge || !convertToCartridge(medium, folder / "expansion.crt")) return false;

        os << "expansion attach expansion.crt" << std::endl;
        return cartridge = true;
    };

    for (const auto &medium : spec.media) {

        switch (classify(medium)) {

            case MediaKind::C64_DISK:       insertDisk(medium); break;
            case MediaKind::C64_TAPE:       insertTape(medium); break;
            case MediaKind::C64_CARTRIDGE:  attachCartridge(medium); break;

            case MediaKind::C64_PROGRAM:

                // Real disks and cartridges take precedence
                programs.push_back(medium);
                break;

            default:
                continue;
        }
        keepMedium(medium, mediaFolder);
    }

    for (const auto &program : programs) {

        if (!attachProgram(program)) insertDisk(program);
    }
}

void
MachineFactory::createAtariWorkspace(RVMFile &rvm, const Spec &spec, const fs::path &folder)
{
    const auto scriptFile = folder / "config.retrosh";
    std::ofstream os(scriptFile);
    if (!os) throw IOError(IOError::FILE_CANT_CREATE, scriptFile);

    os << "# Created with Silicium " << AppController::version() << std::endl;
    os << std::endl;

    //
    // Media
    //

    /* The first cartridge is attached. It keeps its file name, because the
     * emulator takes the title of an unknown game from there. All cartridges
     * are kept in the media folder, too, where the user can attach them from.
     */
    bool attached = false;

    for (const auto &medium : spec.media) {

        if (classify(medium) != MediaKind::ATARI_CARTRIDGE) continue;

        keepMedium(medium, rvm.root() / RVMFile::mediaDir);
        if (std::exchange(attached, true)) continue;

        // Replace everything that has a meaning in a script
        auto file = medium.filename().string();
        for (auto &c : file) if (string_view("\\\"{}#").find(c) != string_view::npos) c = '_';

        copyMedium(medium, folder / file);
        os << "cartridge attach \"" << file << "\"" << std::endl;
    }

    if (!attached && spec.testCartridge) os << "cartridge testcart" << std::endl;

    //
    // Model
    //

    // Attaching a cartridge selects the TV standard, so this has to come last
    static const std::unordered_map<string, string> table = {

        { "ntsc",  "NTSC"  },
        { "pal",   "PAL"   },
        { "secam", "SECAM" }
    };

    if (auto it = table.find(spec.model); it != table.end()) {

        os << "tia set AUTO_DETECT false" << std::endl;
        os << "tia set REVISION " << it->second << std::endl;
    }
}

const std::vector<std::string> &
MachineFactory::quickStartModels(Platform platform)
{
    static const std::vector<std::string> amiga = { "a500", "a1000", "a2000", "a500+", "a600", "a1200", "a3000", "a4000", "cd32", "cdtv" };
    static const std::vector<std::string> c64 = { "early", "c64", "c64ii" };
    static const std::vector<std::string> atari = { "auto", "ntsc", "pal", "secam" };

    return platform == Platform::AMIGA ? amiga : platform == Platform::ATARI2600 ? atari : c64;
}

const std::vector<std::string> &
MachineFactory::quickStartRoms(Platform platform)
{
    static const std::vector<std::string> amiga = { "native", "aros", "kickslopstart", "diag" };
    static const std::vector<std::string> c64 = { "native", "mega" };
    static const std::vector<std::string> atari = { };

    return platform == Platform::AMIGA ? amiga : platform == Platform::ATARI2600 ? atari : c64;
}

std::string
MachineFactory::quickStartModel(Platform platform)
{
    auto &prefs = Preferences::instance();

    const auto model = (platform == Platform::AMIGA ? prefs.getQuickStartAmigaModel() :
                        platform == Platform::ATARI2600 ? prefs.getQuickStartAtariModel() :
                        prefs.getQuickStartC64Model()).toStdString();

    const auto &models = quickStartModels(platform);
    if (std::ranges::find(models, model) != models.end()) return model;
    return platform == Platform::AMIGA ? "a500" : platform == Platform::ATARI2600 ? "auto" : "c64";
}

std::string
MachineFactory::quickStartRom(Platform platform)
{
    auto &prefs = Preferences::instance();

    const auto rom = (platform == Platform::AMIGA ? prefs.getQuickStartAmigaRom() :
                      platform == Platform::ATARI2600 ? QString() :
                      prefs.getQuickStartC64Rom()).toStdString();

    const auto &roms = quickStartRoms(platform);
    if (std::ranges::find(roms, rom) != roms.end()) return rom;
    return platform == Platform::AMIGA ? "aros" : platform == Platform::ATARI2600 ? "" : "mega";
}

std::string
MachineFactory::effectiveRom(Platform platform, const std::string &model, const std::string &rom)
{
    if (rom == "native" && !nativeRoms(platform, model)) {
        return platform == Platform::AMIGA ? "aros" : platform == Platform::ATARI2600 ? "" : "mega";
    }
    return rom;
}

MachineFactory::Spec
MachineFactory::quickStartSpec(Platform platform, const std::string &model)
{
    const auto m = model.empty() ? quickStartModel(platform) : model;

    return {

        .platform = platform,
        .model    = m,
        .rom      = effectiveRom(platform, m, quickStartRom(platform))
    };
}

MachineFactory::Spec
MachineFactory::quickStart(Platform platform, const std::vector<fs::path> &files, const std::string &model,
                           const Discs &unpackedDiscs)
{
    std::vector<MediaFile> unpacked;

    // A medium with the names to sort it by and to name the machine after
    struct Medium { fs::path path; QString key; QString title; };

    // Collect the files that belong to the platform
    std::vector<Medium> discs, media;

    for (const auto &file : files) {

        const auto fileName = QString::fromStdString(file.filename().string());
        auto title = QFileInfo(fileName).completeBaseName();

        if (MediaArchive::isArchive(file)) {

            MediaArchive archive(file);

            // The name of a folder has no suffix
            if (archive.isFolder()) title = fileName;

            for (const auto &entry : archive.entries()) {

                if (platformOf(classify(archive, entry)) != platform) continue;

                // Check again, as the suffix may be wrong
                auto it = unpackedDiscs.find(archive.url(entry).toString());
                auto medium = it != unpackedDiscs.end() ? it->second : archive.unpack(entry.index);
                const auto kind = classify(medium.path());
                if (platformOf(kind) != platform) continue;

                (kind == MediaKind::AMIGA_CD ? discs : media).push_back({ medium.path(), fileName + "/" + entry.path, title });
                unpacked.push_back(medium);
            }
            continue;
        }

        const auto kind = classify(file);
        if (platformOf(kind) != platform) continue;
        (kind == MediaKind::AMIGA_CD ? discs : media).push_back({ file, fileName, title });
    }

    // Original Roms may have been added to the libraries since the last scan
    if (!discs.empty() || quickStartRom(platform) == "native") scanRomLibraries();

    std::vector<fs::path> images;
    for (const auto &disc : discs) images.push_back(disc.path);

    auto spec = quickStartSpec(platform, discs.empty() || playsDiscs(model) ? model : discModel(images));
    spec.unpacked = unpacked;

    if (!discs.empty()) {

        // Only a CD32 or CDTV with its original Roms can start from a disc
        spec.rom = "native";
        if (!nativeRoms(platform, spec.model)) {
            if (spec.model == "cdtv") {
                throw std::runtime_error("This disc needs a Commodore CDTV with its original ROMs. Add Kickstart 1.3 "
                                         "and a CDTV Extended ROM to the Amiga Rom library first.");
            }
            throw std::runtime_error("This disc needs an Amiga CD32 with its original ROMs. Add Kickstart 3.1 "
                                     "(Rev 40.060) and the CD32 Extended ROM to the Amiga Rom library first.");
        }

        // Skip the files a CUE sheet in the same folder refers to
        auto isSheet = [](const fs::path &disc) {
            return utl::lowercased(disc.extension().string()) == ".cue";
        };
        for (const auto &disc : discs) {

            // Of an archive, these files are left out already (see MediaArchive::entries)
            const auto covered = !isSheet(disc.path) && std::ranges::any_of(files, [&](const fs::path &other) {
                return isSheet(other) && other.parent_path() == disc.path.parent_path();
            });
            if (!covered) media.push_back(disc);
        }
    }
    if (media.empty()) {
        throw std::runtime_error("None of the files can be used with this machine.");
    }

    // Sort them naturally, so that "disk2" comes before "disk10"
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::ranges::stable_sort(media, [&](const Medium &a, const Medium &b) {
        return collator.compare(a.key, b.key) < 0;
    });
    for (const auto &medium : media) spec.media.push_back(medium.path);

    // Name the machine after the first file
    spec.name = machineName(media.front().title).toStdString();
    return spec;
}

QString
MachineFactory::machineName(QString name)
{
    // Separators become spaces
    name.replace('_', ' ');

    // Strip disk numbers, such as "disk1", "Disk 2 of 3" or "(Disk 1)"
    static const QRegularExpression disk(
        R"([\s\-]*[\(\[]?\s*disk\s*\d+(\s*of\s*\d+)?\s*[\)\]]?\s*$)",
        QRegularExpression::CaseInsensitiveOption);
    name.remove(disk);

    name = stripIllegalCharacters(name);
    return name.isEmpty() ? "Untitled" : name;
}

fs::path
MachineFactory::machineForArguments(Platform platform, const QStringList &files)
{
    if (files.isEmpty()) {

        // Original Roms may have been added to the libraries since the last scan
        if (quickStartRom(platform) == "native") scanRomLibraries();

        auto spec = quickStartSpec(platform);
        spec.testCartridge = platform == Platform::ATARI2600;
        return createUntitled(spec);
    }

    std::vector<fs::path> paths;
    for (const auto &file : files) paths.push_back(fs::path(file.toStdWString()));

    // A virtual machine is opened as it is
    const bool machine = std::ranges::any_of(paths, [](const auto &p) { return RVMFile::about(p).has_value(); });
    if (machine) {

        if (paths.size() > 1) throw std::runtime_error("Only a single virtual machine can be opened.");
        return paths.front();
    }

    // Media go into a new machine. Report the files that can't.
    auto name = [](Platform p) {
        return p == Platform::AMIGA ? "an Amiga" : p == Platform::ATARI2600 ? "an Atari 2600" : "a C64";
    };

    for (const auto &p : paths) {

        if (!fs::exists(p)) throw IOError(IOError::FILE_NOT_FOUND, p);

        const auto file = p.filename().string();
        std::optional<Platform> owner;

        if (MediaArchive::isArchive(p)) {

            // An archive may contain media for several platforms
            for (const auto &medium : classifyArchive(p)) {
                if (!owner || platformOf(medium.kind) == platform) owner = platformOf(medium.kind);
            }
            if (!owner) {
                throw std::runtime_error(std::string(fs::is_directory(p) ? "The folder" : "The archive") +
                                         " contains no media that can be used.");
            }

        } else {

            owner = platformOf(classify(p));
        }

        if (!owner) {
            throw IOError(IOError::FILE_TYPE_UNSUPPORTED, p.has_extension() ? p.extension() : p.filename());
        }
        if (*owner != platform) {
            throw std::runtime_error("The file is meant for " + std::string(name(*owner)) +
                                     ", not for " + name(platform) + ".");
        }
    }
    return createUntitled(quickStart(platform, paths));
}

QString
MachineFactory::argumentsFailure(const QStringList &files)
{
    if (files.isEmpty()) return QObject::tr("Failed to create a new virtual machine.");
    if (files.size() > 1) return QObject::tr("Failed to open the files.");
    return QObject::tr("Failed to open \"%1\".").arg(QFileInfo(files.first()).fileName());
}
