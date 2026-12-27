// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmConfigController.h"
#include "vaconfig.h"
#include "Assets.h"
#include "SiAmController.h"
#include "SiAmMediaController.h"
#include "RomFile.h"
#include "Roms/RomManager.h"
#include <algorithm>
#include <QFileInfo>

using namespace vamiga;

SiAmConfigController::SiAmConfigController(SiAmController *parent)
    : Controller(parent), parent(parent)
{
    connect(this, &SiAmConfigController::configChanged,
            this, &SiAmConfigController::summaryChanged);
    connect(this, &SiAmConfigController::romConfigChanged,
            this, &SiAmConfigController::summaryChanged);
}

int
SiAmConfigController::maxRunAhead() const
{
    return RUN_AHEAD_FRAMES;
}

int
SiAmConfigController::maxRunBehind() const
{
    return RUN_BEHIND_FRAMES;
}

SiAmConfigController::~SiAmConfigController()
{

}

bool
SiAmConfigController::isRom(const QUrl &url) const
{
    if (url.isLocalFile()) {

        auto path = fs::path(url.toLocalFile().toStdWString());
        return RomFile::isCompatible(path);
    }
    return false;
}

void
SiAmConfigController::loadKickRom(const QUrl &url)
{
    try {

        if (url.isLocalFile()) {

            auto path = fs::path(url.toLocalFile().toStdWString());
            SiAmController::core().mem.loadRom(url.toLocalFile().toStdWString());
            queryRoms();
            copyToLibrary(path);
        }

    } catch (std::exception &e) {

        emit showError(tr("Failed to load Kickstart ROM."), e.what());
    }
}

void
SiAmConfigController::loadExtRom(const QUrl &url)
{
    try {

        if (url.isLocalFile()) {

            auto path = fs::path(url.toLocalFile().toStdWString());
            SiAmController::core().mem.loadExt(url.toLocalFile().toStdWString());
            queryRoms();
            copyToLibrary(path);
        }

    } catch (std::exception &e) {

        emit showError(tr("Failed to load Kickstart Extension ROM."), e.what());
    }
}

void
SiAmConfigController::deleteKickRom()
{
    try {

        SiAmController::core().mem.deleteRom();
        queryRoms();

    } catch (std::exception &e) {

        emit showError(tr("Failed to delete Kickstart ROM."), e.what());
    }
}

void
SiAmConfigController::deleteExtRom()
{
    try {

        SiAmController::core().mem.deleteExt();
        queryRoms();

    } catch (std::exception &e) {

        emit showError(tr("Failed to delete Kickstart Extension ROM."), e.what());
    }
}

void
SiAmConfigController::queryRoms()
{
    auto &core = SiAmController::core();

    kickRom = core.mem.getRomTraits();
    extRom  = core.mem.getExtTraits();

    emit romConfigChanged();
}

QUrl
SiAmConfigController::getRomIcon(const RomTraits &traits) const
{
    auto hasRom = traits.crc != 0;

    if (traits.type == RomType::AMIGA_DEMO) return Assets::getIconUrl(Assets::Icon::RomDemo);
    if (traits.type == RomType::AMIGA_DIAG) return Assets::getIconUrl(Assets::Icon::RomDiag);

    switch (traits.vendor) {

        case RomVendor::COMMODORE: return Assets::getIconUrl(Assets::Icon::RomCommodore);
        case RomVendor::AROS:      return Assets::getIconUrl(Assets::Icon::RomAros);
        case RomVendor::HYPERION:  return Assets::getIconUrl(Assets::Icon::RomHyperion);
        case RomVendor::EMUTOS:    return Assets::getIconUrl(Assets::Icon::RomEmutos);
        case RomVendor::THAOLIA:   return Assets::getIconUrl(Assets::Icon::RomKickslopstart);
        default:                   return Assets::getIconUrl(hasRom ? Assets::Icon::RomUnknown : Assets::Icon::RomPlain);
    }
}

QString
SiAmConfigController::getRomVendor(const RomTraits &traits) const
{
    return QString::fromUtf8(RomVendorEnum::key(traits.vendor));
}

std::vector<RomTraits>
SiAmConfigController::availableRoms(bool extOnly) const
{
    auto &romManager = RomManager::shared();

    // Restrict to entries the folder scan actually found a file for -- the
    // database also knows about Roms the user doesn't have
    auto matches = romManager.getRoms([extOnly](const RomTraits &t) {

        if (t.platform != RomPlatform::Amiga) return false;
        return extOnly ? (t.type == RomType::AMIGA_EXTROM) : (t.type != RomType::AMIGA_EXTROM);
    });

    std::vector<RomTraits> result;
    for (auto &traits : matches) {
        if (romManager.getRom(traits)) result.push_back(traits);
    }

    return result;
}

QStringList
SiAmConfigController::availableRomNames(bool extOnly) const
{
    QStringList result;

    for (auto &traits : availableRoms(extOnly)) {

        auto name = QString::fromUtf8(traits.title);
        if (traits.revision && *traits.revision) name += " (" + QString::fromUtf8(traits.revision) + ")";
        result << name;
    }

    return result;
}

void
SiAmConfigController::installKickRom(int index)
{
    auto roms = availableRoms(false);
    if (index < 0 || index >= (int)roms.size()) return;

    auto path = RomManager::shared().getRom(roms[(size_t)index]);
    if (!path) return;

    loadKickRom(QUrl::fromLocalFile(QString::fromStdString(path->string())));
}

void
SiAmConfigController::installExtRom(int index)
{
    auto roms = availableRoms(true);
    if (index < 0 || index >= (int)roms.size()) return;

    auto path = RomManager::shared().getRom(roms[(size_t)index]);
    if (!path) return;

    loadExtRom(QUrl::fromLocalFile(QString::fromStdString(path->string())));
}

void
SiAmConfigController::copyToLibrary(const fs::path &path) const
{
    auto traits = RomManager::shared().resolve(path);
    if (!traits) return;

    // Amiga Roms are named by CRC32 (the Rom manager also knows their FNV-1a)
    auto checksum = QString::number(traits->crc, 16);
    auto dest = fs::path(SiAmController::romLibraryDir().toStdString()) / (checksum.toStdString() + ".rom");

    // Already there -- e.g. installKickRom()/installExtRom() reinstalling a
    // library Rom, which loads straight from this same file
    if (path == dest) return;

    std::error_code ec;
    fs::copy_file(path, dest, fs::copy_options::overwrite_existing, ec);
}

i64
SiAmConfigController::get(vamiga::Opt opt) const
{
    try { return SiAmController::core().get(opt); } catch (...) { return 0; }
}

i64
SiAmConfigController::get(vamiga::Opt opt, long id) const
{
    try { return SiAmController::core().get(opt, id); } catch (...) { return 0; }
}

void
SiAmConfigController::set(vamiga::Opt opt, i64 newValue)
{
    /* A control that follows the machine also writes back what it was just
     * told, e.g. a combo box whose index is bound to the option. Such a write
     * changes nothing, but a locked option (e.g. the Chip Ram of a running
     * machine) would be refused and reported as an error. Skip it.
     */
    try {
        if (SiAmController::core().get(opt) == newValue) return;
        SiAmController::core().setAsync(opt, newValue);
    } catch (...) { }
}

void
SiAmConfigController::set(vamiga::Opt opt, i64 newValue, long id)
{
    try {
        if (SiAmController::core().get(opt, id) == newValue) return;
        SiAmController::core().setAsync(opt, newValue, id);
    } catch (...) { }
}

void
SiAmConfigController::restoreDefaults(Opt opt, std::vector<isize> objids)
{
    auto &core = SiAmController::core();
    auto &defaults = VAmiga::defaults;

    // Erasing the user's entry makes get() report the factory fallback again.
    try {

        if (objids.empty()) defaults.remove(opt); else defaults.remove(opt, objids);

    } catch (...) { }

    // Applying that value keeps the running machine -- and the panel bound to
    // it -- in step with the storage. It's best-effort and guarded per item:
    // the core refuses some values depending on machine state, and one
    // refusal must not stop the remaining items from being restored.
    if (objids.empty()) {

        try { core.check(opt, defaults.get(opt)); core.setAsync(opt, defaults.get(opt)); } catch (...) { }

    } else {

        for (auto id : objids) {

            try { core.check(opt, defaults.get(opt, id), id); core.setAsync(opt, defaults.get(opt, id), id); } catch (...) { }
        }
    }
}

void
SiAmConfigController::restoreHardwareDefaults()
{
    restoreDefaults(Opt::AMIGA_VIDEO_FORMAT);
    restoreDefaults(Opt::AGNUS_REVISION);
    restoreDefaults(Opt::DENISE_REVISION);
    restoreDefaults(Opt::DENISE_SHRES_BLEND);
    restoreDefaults(Opt::DENISE_VIEWPORT_TRACKING);
    restoreDefaults(Opt::DENISE_FRAME_SKIPPING);
    restoreDefaults(Opt::CPU_REVISION);
    restoreDefaults(Opt::CPU_OVERCLOCKING);
    restoreDefaults(Opt::CPU_COPROCESSOR);
    restoreDefaults(Opt::CPU_RESET_VAL);
    restoreDefaults(Opt::RTC_MODEL);
    restoreDefaults(Opt::MOBO_MODEL);
    restoreDefaults(Opt::CIA_REVISION, { CiaA, CiaB });
    restoreDefaults(Opt::DIAG_BOARD);

    emit configChanged();
}

void
SiAmConfigController::restoreMemoryDefaults()
{
    restoreDefaults(Opt::MEM_CHIP_RAM);
    restoreDefaults(Opt::MEM_SLOW_RAM);
    restoreDefaults(Opt::MEM_FAST_RAM);
    restoreDefaults(Opt::MEM_MOBO_RAM);
    restoreDefaults(Opt::MEM_Z3_RAM);
    restoreDefaults(Opt::MEM_EXT_START);
    restoreDefaults(Opt::MEM_UNMAPPING_TYPE);
    restoreDefaults(Opt::MEM_RAM_INIT_PATTERN);
    restoreDefaults(Opt::MEM_SAVE_ROMS);

    emit configChanged();
}

const std::vector<std::pair<QString, ModelPreset>> SiAmConfigController::models = {

    { "Amiga 500",  ModelPreset::A500      },
    { "Amiga 1000", ModelPreset::A1000     },
    { "Amiga 2000", ModelPreset::A2000     },
    { "Amiga 500+", ModelPreset::A500P     },
    { "Amiga 600",  ModelPreset::A600      },
    { "Amiga 1200", ModelPreset::A1200     },
    { "Amiga 3000", ModelPreset::A3000     },
    { "Amiga 4000", ModelPreset::A4000     },
    { "CDTV",       ModelPreset::CDTV      },
    { "CD32",       ModelPreset::CD32      }
};

int
SiAmConfigController::modelIndex(int preset)
{
    for (int i = 0; i < int(models.size()); i++) {
        if (int(models[i].second) == preset) return i;
    }
    return -1;
}

void
SiAmConfigController::applyModelPreset(int model)
{
    if (model < 0 || model >= int(models.size())) return;

    try {

        auto &core = SiAmController::core();
        auto format = core.get(Opt::AMIGA_VIDEO_FORMAT);

        // The preset sets PAL. The queued requests run in order.
        core.setAsync(models[model].second);
        core.setAsync(Opt::AMIGA_VIDEO_FORMAT, format);

    } catch (...) { }

    emit configChanged();
}

void
SiAmConfigController::restoreDevicesDefaults()
{
    static const std::vector<isize> drives = { 0, 1, 2, 3 };
    static const std::vector<isize> hds    = { 0, 1, 2, 3 };
    static const std::vector<isize> ports  = { Port1, Port2 };

    restoreDefaults(Opt::DRIVE_CONNECT, drives);
    restoreDefaults(Opt::DRIVE_TYPE, drives);
    restoreDefaults(Opt::HDC_CONNECT, hds);
    restoreDefaults(Opt::HDR_TYPE, hds);
    restoreDefaults(Opt::HDC_TYPE, hds);
    restoreDefaults(Opt::SER_DEVICE);
    restoreDefaults(Opt::SER_VERBOSE);
    restoreDefaults(Opt::MIDI_DEVICE_OUT);
    restoreDefaults(Opt::MIDI_DEVICE_IN);
    restoreDefaults(Opt::MOUSE_PULLUP_RESISTORS, ports);
    restoreDefaults(Opt::MOUSE_VELOCITY, ports);
    restoreDefaults(Opt::JOY_TYPE, ports);
    restoreDefaults(Opt::JOY_AUTOFIRE, ports);
    restoreDefaults(Opt::JOY_AUTOFIRE_BURSTS, ports);
    restoreDefaults(Opt::JOY_AUTOFIRE_BULLETS, ports);
    restoreDefaults(Opt::JOY_AUTOFIRE_DELAY, ports);

    emit configChanged();
}

void
SiAmConfigController::restorePerformanceDefaults()
{
    static const std::vector<isize> cias = { CiaA, CiaB };

    restoreDefaults(Opt::AMIGA_WARP_MODE);
    restoreDefaults(Opt::AMIGA_WARP_BOOT);
    restoreDefaults(Opt::AMIGA_VSYNC);
    restoreDefaults(Opt::AMIGA_SPEED_BOOST);
    restoreDefaults(Opt::AMIGA_RUN_AHEAD);
    restoreDefaults(Opt::CIA_IDLE_SLEEP, cias);

    emit configChanged();
}

void
SiAmConfigController::restoreCompatibilityDefaults()
{
    static const std::vector<isize> cias   = { CiaA, CiaB };
    static const std::vector<isize> drives = { 0, 1, 2, 3 };

    restoreDefaults(Opt::BLITTER_ACCURACY);
    restoreDefaults(Opt::MEM_SLOW_RAM_MIRROR);
    restoreDefaults(Opt::MEM_SLOW_RAM_DELAY);
    restoreDefaults(Opt::CIA_TODBUG, cias);
    restoreDefaults(Opt::AGNUS_PTR_DROPS);
    restoreDefaults(Opt::CIA_ECLOCK_SYNCING, cias);
    restoreDefaults(Opt::DC_SPEED);
    restoreDefaults(Opt::DRIVE_MECHANICS, drives);
    restoreDefaults(Opt::DC_LOCK_DSKSYNC);
    restoreDefaults(Opt::DC_AUTO_DSKSYNC);
    restoreDefaults(Opt::KBD_ACCURACY);
    restoreDefaults(Opt::DENISE_CLX_SPR_SPR);
    restoreDefaults(Opt::DENISE_CLX_SPR_PLF);
    restoreDefaults(Opt::DENISE_CLX_PLF_PLF);

    emit configChanged();
}

void
SiAmConfigController::restoreAudioDefaults()
{
    static const std::vector<isize> drives = { 0, 1, 2, 3 };
    static const std::vector<isize> hds    = { 0, 1, 2, 3 };

    restoreDefaults(Opt::AUD_VOL0);
    restoreDefaults(Opt::AUD_VOL1);
    restoreDefaults(Opt::AUD_VOL2);
    restoreDefaults(Opt::AUD_VOL3);
    restoreDefaults(Opt::AUD_PAN0);
    restoreDefaults(Opt::AUD_PAN1);
    restoreDefaults(Opt::AUD_PAN2);
    restoreDefaults(Opt::AUD_PAN3);
    restoreDefaults(Opt::AUD_VOLL);
    restoreDefaults(Opt::AUD_VOLR);
    restoreDefaults(Opt::AUD_FILTER_TYPE);
    restoreDefaults(Opt::AUD_BUFFER_SIZE);
    restoreDefaults(Opt::AUD_SAMPLING_METHOD);
    restoreDefaults(Opt::AUD_ASR);
    restoreDefaults(Opt::AUD_FASTPATH);
    restoreDefaults(Opt::DRIVE_PAN, drives);
    restoreDefaults(Opt::DRIVE_STEP_VOLUME, drives);
    restoreDefaults(Opt::DRIVE_POLL_VOLUME, drives);
    restoreDefaults(Opt::DRIVE_INSERT_VOLUME, drives);
    restoreDefaults(Opt::DRIVE_EJECT_VOLUME, drives);
    restoreDefaults(Opt::HDR_PAN, hds);
    restoreDefaults(Opt::HDR_STEP_VOLUME, hds);

    emit configChanged();
}

void
SiAmConfigController::restoreVideoDefaults()
{
    restoreDefaults(Opt::MON_PALETTE);
    restoreDefaults(Opt::MON_BRIGHTNESS);
    restoreDefaults(Opt::MON_CONTRAST);
    restoreDefaults(Opt::MON_SATURATION);
    restoreDefaults(Opt::MON_CENTER);
    restoreDefaults(Opt::MON_HCENTER);
    restoreDefaults(Opt::MON_VCENTER);
    restoreDefaults(Opt::MON_ZOOM);
    restoreDefaults(Opt::MON_HZOOM);
    restoreDefaults(Opt::MON_VZOOM);

    emit configChanged();
}

void
SiAmConfigController::restoreServerDefaults()
{
    // Every server option is registered per server (ServerType: 0 = RSH,
    // 1 = RPC, 2 = GDB, 3 = PROM, 4 = SER, 5 = MCP), matching the per-server
    // accessors above. GDB is included even though the panel doesn't show it.
    static const std::vector<isize> servers = { Rsh, Rpc, Gdb, Prom, Ser, Mcp };

    restoreDefaults(Opt::SRV_ENABLE, servers);
    restoreDefaults(Opt::SRV_TRANSPORT, servers);
    restoreDefaults(Opt::SRV_PORT, servers);
    restoreDefaults(Opt::SRV_VERBOSE, servers);

    emit configChanged();
}

QColor
SiAmConfigController::dmaColor(Opt opt) const
{
    // vAmiga packs XRAY_COLORx as r<<24 | g<<16 | b<<8 (see
    // RgbColor(u32 rgba) in Core/Components/Denise/Colors.h) -- a different
    // layout than SiC64ConfigController::dmaColor's r<<16 | g<<8 | b, so
    // that shift pattern can't be copied verbatim here.
    u32 v = (u32)get(opt);
    return QColor((v >> 24) & 0xFF, (v >> 16) & 0xFF, (v >> 8) & 0xFF);
}

void
SiAmConfigController::setDmaColor(Opt opt, const QColor &c)
{
    set(opt, (i64(c.red()) << 24) | (i64(c.green()) << 16) | (i64(c.blue()) << 8));
}

//
// Summary
//

namespace {

// Checks whether the machine is configured with the given preset options
bool matches(VAmiga &core, const OptionList &options, const std::vector<Opt> &ignore = {})
{
    for (auto &[option, value, id] : options) {

        if (std::ranges::find(ignore, option) != ignore.end()) continue;

        // Options for all components are checked for the first component
        if (core.get(option, std::max(id, isize(0))) != value) return false;
    }
    return true;
}

// Returns the preset that fits the current configuration, or -1
template <class Preset> int currentPreset(VAmiga &core, Preset last, const std::vector<Opt> &ignore = {})
{
    for (long i = 0; i <= long(last); i++) {

        if (matches(core, VAmiga::presetOptions(Preset(i)), ignore)) return int(i);
    }
    return -1;
}

QString memorySize(i64 kb)
{
    return kb >= 1024 && kb % 1024 == 0 ?
    QString("%1 MB").arg(kb / 1024) : QString("%1 KB").arg(kb);
}

QString spelledOut(int number)
{
    static const char *words[] = { "Zero", "One", "Two", "Three", "Four" };
    return number >= 0 && number <= 4 ? words[number] : QString::number(number);
}

QString list(QStringList items)
{
    if (items.size() < 2) return items.join("");

    auto last = items.takeLast();
    return items.join(", ") + " and " + last;
}

// Checks if a machine with a CD-ROM drive has a matching extended Rom. Returns a
// description of the problem or an empty string if everything is fine.
QString extRomProblem(VAmiga &core)
{
    using namespace retro::vault;

    QString name;
    std::vector<u32> crcs;
    i64 start;

    switch (MotherboardModel(core.get(Opt::MOBO_MODEL))) {

        case MotherboardModel::CD32:

            name = "CD32 Extended Rom";
            crcs = { CRC32_CD32_EXT_ROM_40_060 };
            start = 0xE0;
            break;

        case MotherboardModel::CDTV:

            name = "CDTV Extended Rom";
            crcs = { CRC32_CDTV_EXT_ROM_1_0, CRC32_CDTV_EXT_ROM_2_3, CRC32_CDTV_EXT_ROM_2_7 };
            start = 0xF0;
            break;

        default:
            return {};
    }

    if (std::ranges::find(crcs, core.mem.getExtTraits().crc) == crcs.end()) {
        return "No " + name + " installed";
    }
    if (core.get(Opt::MEM_EXT_START) != start) {
        return name + " not mapped to $" + QString::number(start, 16).toUpper() + "0000";
    }
    return {};
}

}

QVariantMap
SiAmConfigController::summary() const
{
    QVariantMap result;

    try {

        auto &core = SiAmController::core();
        auto value = [&](Opt opt, isize id = 0) { return core.get(opt, id); };
        bool pal = value(Opt::AMIGA_VIDEO_FORMAT) == i64(TV::PAL);

        // The video format is not part of the model (see setupModel), and the
        // address of the extension Rom depends on the installed Rom
        auto model = currentPreset(core, ModelPreset::CDTV, { Opt::AMIGA_VIDEO_FORMAT, Opt::MEM_EXT_START });

        result["model"]         = modelIndex(model);
        result["monitorPreset"] = currentPreset(core, MonitorPreset::CRT);
        result["profilePreset"] = currentPreset(core, ProfilePreset::PRODUCTIVITY);
        result["title"]         = model < 0 ? QString("Custom Amiga") :
        QString::fromUtf8(ModelPresetEnum::help(ModelPreset(model)));

        //
        // Machine
        //

        QVariantList features;
        auto add = [&](const QString &text, bool warning = false) {
            features.append(QVariantMap { { "text", text }, { "warning", warning } });
        };

        static const char *cpus[] = {
            "68000", "68010", "68EC020", "68020", "68EC030", "68030", "68EC040", "68LC040", "68040"
        };
        auto cpu = value(Opt::CPU_REVISION);
        auto mhz = (pal ? 7.09379 : 7.15909) * double(std::max(i64(1), value(Opt::CPU_OVERCLOCKING)));
        add(QString("Motorola %1 CPU at %2 MHz")
            .arg(cpu >= 0 && cpu < 9 ? cpus[cpu] : "680x0")
            .arg(std::lround(mhz)));

        auto rom = core.mem.getRomTraits();
        if (rom.crc != 0) {

            // Highlight a Rom that none of the models shipped with
            bool original = false;
            for (long i = 0; i <= long(ModelPreset::CDTV); i++) {
                for (auto crc : VAmiga::shippedRoms(ModelPreset(i))) original |= crc == rom.crc;
            }
            add(QString::fromUtf8(rom.title), !original);

        } else {

            add("No Kickstart Rom installed", true);
        }

        // Highlight a missing extended Rom. Without it, the machine ignores all discs.
        if (auto problem = extRomProblem(core); !problem.isEmpty()) add(problem, true);

        auto agnus = AgnusRevision(value(Opt::AGNUS_REVISION));
        auto denise = DeniseRev(value(Opt::DENISE_REVISION));
        bool ecs = agnus == AgnusRevision::ECS_1MB || agnus == AgnusRevision::ECS_2MB;

        if (agnus == AgnusRevision::AGA || denise == DeniseRev::AGA) add("AGA Chip Set");
        else if (ecs && denise == DeniseRev::ECS) add("ECS Agnus with ECS Denise");
        else if (ecs) add("ECS Agnus with OCS Denise");
        else add("OCS Agnus with OCS Denise");

        add(memorySize(value(Opt::MEM_CHIP_RAM)) + " Chip RAM");

        auto addRam = [&](Opt opt, const char *name) {
            if (auto kb = value(opt); kb > 0) add(memorySize(kb) + " " + name);
        };
        addRam(Opt::MEM_SLOW_RAM, "Slow RAM");
        addRam(Opt::MEM_FAST_RAM, "Fast RAM");
        addRam(Opt::MEM_MOBO_RAM, "Motherboard RAM");
        addRam(Opt::MEM_Z3_RAM, "Zorro III RAM");

        QStringList types;
        QMap<QString, int> drives;
        int hds = 0;

        for (isize i = 0; i < 4; i++) {

            if (value(Opt::HDC_CONNECT, i)) hds++;
            if (!value(Opt::DRIVE_CONNECT, i)) continue;

            auto type = FloppyDriveType(value(Opt::DRIVE_TYPE, i));
            QString name = type == FloppyDriveType::HD_35 ? QString::fromUtf8("3.5\u2033 HD") :
            type == FloppyDriveType::DD_525 ? QString::fromUtf8("5.25\u2033") : QString::fromUtf8("3.5\u2033");

            if (!drives.contains(name)) types.append(name);
            drives[name]++;
        }
        for (auto &type : types) {

            auto count = drives[type];
            add(QString("%1 %2 floppy drive%3").arg(spelledOut(count), type, count == 1 ? "" : "s"));
        }
        if (hds > 0) add(QString("%1 hard drive%2").arg(spelledOut(hds), hds == 1 ? "" : "s"));

        add(pal ? "PAL video (50 Hz)" : "NTSC video (60 Hz)");
        if (value(Opt::MON_FLICKER_FIXER)) add("Flicker fixer");

        result["features"] = features;

        //
        // Monitor
        //

        QStringList monitor, effects;

        if (value(Opt::MON_SCANLINES)) effects.append("scanlines");
        if (value(Opt::MON_DOTMASK)) effects.append("dot mask");
        if (value(Opt::MON_BLOOM)) effects.append("bloom");
        monitor.append(effects.isEmpty() ? QString("Flat-panel picture") : "CRT look with " + list(effects));

        switch (vamiga::Palette(value(Opt::MON_PALETTE))) {

            case vamiga::Palette::RGB:          monitor.append("RGB colors"); break;
            case vamiga::Palette::BLACK_WHITE:  monitor.append("Black-and-white picture"); break;
            case vamiga::Palette::PAPER_WHITE:  monitor.append("Paper-white picture"); break;
            case vamiga::Palette::GREEN:        monitor.append("Green monochrome picture"); break;
            case vamiga::Palette::AMBER:        monitor.append("Amber monochrome picture"); break;
            case vamiga::Palette::SEPIA:        monitor.append("Sepia picture"); break;
            default:                            monitor.append("Composite colors"); break;
        }

        switch (value(Opt::MON_UPSCALER)) {

            case 1:     monitor.append(QString::fromUtf8("EPX upscaler (2\u00d7)")); break;
            case 2:     monitor.append(QString::fromUtf8("xBR upscaler (4\u00d7)")); break;

            default:

                monitor.append(value(Opt::MON_BLUR) && value(Opt::MON_BLUR_RADIUS) > 0 ?
                               "Soft pixels" : "Sharp pixels");
        }
        result["monitor"] = monitor;

        //
        // Profile
        //

        QStringList profile, warp, timing, accuracy;

        // Speed
        if (auto boot = value(Opt::AMIGA_WARP_BOOT); boot > 0) {
            warp.append(QString("%1-second warp boot").arg(boot));
        }
        switch (Warp(value(Opt::AMIGA_WARP_MODE))) {

            case Warp::AUTO:    warp.append("warp during disk access"); break;
            case Warp::ALWAYS:  warp.append("permanent warp"); break;
            default:            break;
        }
        auto speed = warp.isEmpty() ? QString("No warp mode") : list(warp);
        profile.append(speed.left(1).toUpper() + speed.mid(1));

        // Responsiveness
        if (auto frames = value(Opt::AMIGA_RUN_AHEAD); frames > 0) {
            timing.append(QString("%1-frame run-ahead").arg(frames));
        }
        if (value(Opt::AMIGA_VSYNC)) timing.append("VSYNC");
        profile.append(timing.isEmpty() ? QString("No run-ahead") : list(timing));

        // Accuracy
        accuracy.append(value(Opt::BLITTER_ACCURACY) >= 2 ? "Accurate blitter" : "Fast blitter");
        switch (auto dc = value(Opt::DC_SPEED)) {

            case -1:    accuracy.append("turbo floppy drives"); break;
            case 1:     accuracy.append(value(Opt::DRIVE_MECHANICS) ?
                                        "authentic drive mechanics" : "original floppy speed"); break;
            default:    accuracy.append(QString::fromUtf8("%1\u00d7 floppy speed").arg(dc)); break;
        }
        profile.append(accuracy.join(", "));
        result["profile"] = profile;

    } catch (...) { }

    return result;
}

void
SiAmConfigController::setupModel(int model)
{
    if (model < 0 || model >= int(models.size())) return;

    try {

        auto &core = SiAmController::core();
        auto format = core.get(Opt::AMIGA_VIDEO_FORMAT);

        // The core installs the Rom the model shipped with, or removes the
        // installed Rom if none is available
        core.set(models[model].second);

        if (core.mem.getRomTraits().crc == 0) parent->media()->installAros();

        core.set(Opt::AMIGA_VIDEO_FORMAT, format);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to set up the machine."), e.what());
    }

    queryRoms();
    emit configChanged();
}

void
SiAmConfigController::setupMonitor(int monitor)
{
    try {

        SiAmController::core().set(MonitorPreset(monitor));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to set up the monitor."), e.what());
    }
    emit configChanged();
}

void
SiAmConfigController::setupProfile(int profile)
{
    try {

        SiAmController::core().set(ProfilePreset(profile));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to apply the profile."), e.what());
    }
    emit configChanged();
}

void
SiAmConfigController::setupStandardConfig()
{
    set(Opt::AMIGA_VIDEO_FORMAT, (i64)TV::PAL);
    setupModel(modelIndex((int)ModelPreset::A2000));
    setupMonitor((int)MonitorPreset::TFT);
    setupProfile((int)ProfilePreset::DEFAULT);
}
