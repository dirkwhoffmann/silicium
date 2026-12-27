// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600ConfigController.h"
#include "Si2600Controller.h"
#include "AppController.h"
#include "MediaArchive.h"
#include "Carts/CartDetector.h"
#include "Carts/CartManager.h"
#include "tiaraconfig.h"
#include <QRegularExpression>
#include <filesystem>

using namespace tiara;
using retro::vault::CartManager;

namespace {

namespace fs = std::filesystem;

fs::path
toPath(const QUrl &url)
{
    return fs::path(url.toLocalFile().toStdWString());
}

// The name of a cartridge, split up for display
struct CartName { QString title, vendor, number; };

/* Splits the name of a database entry. A typical one reads like this:
 *
 *     Dig Dug (1983) (Atari - GCC, Douglas B. Macrae) (CX2677, CX2677P) (PAL)
 *
 * The company and the part numbers are moved out of the title, which keeps the
 * short name of the vendor. All other remarks stay, because they tell the
 * variants of a game apart. Names of a different form are used as they are.
 */
CartName
splitName(const QString &name, const QString &vendor)
{
    static const QRegularExpression pattern(
        R"(^(.*? \((?:\d\d-\d\d-)?(?:\d\d){1,2}\)) \(([^()]+)\)(?: \(((?=[^()]*\d)[A-Z0-9][A-Z0-9 .,-]*)\))?(.*)$)");

    auto match = pattern.match(name);
    if (vendor.isEmpty() || !match.hasMatch() || !match.captured(2).startsWith(vendor, Qt::CaseInsensitive)) return { name, "", "" };

    return {
        match.captured(1) + " (" + vendor + ")" + match.captured(4), match.captured(2), match.captured(3)
    };
}

// Splits the name of the attached cartridge
CartName
splitName(const CartPortInfo &info)
{
    if (auto traits = CartManager::resolve(info.sha1)) return splitName(traits->name, traits->vendor);
    return { QString::fromStdString(info.title), "", "" };
}

}

Si2600ConfigController::Si2600ConfigController(Si2600Controller *parent)
    : Controller(parent), parent(parent)
{
    connect(this, &Si2600ConfigController::configChanged,
            this, &Si2600ConfigController::summaryChanged);
    connect(this, &Si2600ConfigController::romConfigChanged,
            this, &Si2600ConfigController::summaryChanged);
}

int
Si2600ConfigController::maxRunAhead() const
{
    return RUN_AHEAD_FRAMES;
}

int
Si2600ConfigController::maxRunBehind() const
{
    return RUN_BEHIND_FRAMES;
}

bool
Si2600ConfigController::hasCartridge() const
{
    return parent->media()->cartridgeAttached();
}

QString
Si2600ConfigController::cartTitle() const
{
    return splitName(parent->media()->info()).title;
}

QString
Si2600ConfigController::cartVendor() const
{
    auto &info = parent->media()->info();

    if (!hasCartridge()) return "";
    return CartManager::resolve(info.sha1) ? splitName(info).vendor : tr("Unknown cartridge");
}

QString
Si2600ConfigController::cartNumber() const
{
    return splitName(parent->media()->info()).number;
}

QString
Si2600ConfigController::cartType() const
{
    if (!hasCartridge()) return "";

    auto type = parent->media()->info().type;
    return QString("%1 (%2)").arg(CartTypeEnum::key(type), CartTypeEnum::help(type));
}

QStringList
Si2600ConfigController::availableCartridges() const
{
    QStringList result;

    for (auto &info : CartManager::shared().getCarts()) {
        result << splitName(QString::fromStdString(info.name), QString::fromStdString(info.vendor)).title;
    }
    return result;
}

bool
Si2600ConfigController::isCartridge(const QUrl &url) const
{
    // No cartridge is larger than that (see CartManager::scanFolders)
    constexpr auto maxCartSize = 1024 * 1024;

    if (!url.isLocalFile()) return false;

    // The user chooses the cartridge if there are several
    if (MediaArchive::isArchive(url)) {
        try { return !MediaArchive(url).entries(Si2600MediaController::cartridgeSuffixes()).empty(); } catch (...) { return false; }
    }

    const auto path = toPath(url);

    std::error_code ec;
    if (!fs::is_regular_file(path, ec) || fs::file_size(path, ec) > maxCartSize || ec) return false;

    const auto suffix = path.extension().string();
    if (suffix == ".a26" || suffix == ".bin") return true;
    if (retro::vault::CartDetector::typeOf(path) != CartType::UNKNOWN) return true;

    const auto info = CartManager::identify(path);
    return info && info->listed;
}

void
Si2600ConfigController::loadCartridge(const QUrl &url)
{
    if (!parent->media()->attachCartridge(url)) return;

    try { copyToLibrary(MediaFile(url).path()); } catch (const std::exception &e) {
        emit showError(tr("Failed to add the cartridge to the library."), e.what());
    }
}

void
Si2600ConfigController::installCartridge(int index)
{
    const auto carts = CartManager::shared().getCarts();
    if (index < 0 || index >= int(carts.size())) return;

    parent->media()->attachFromLibrary(carts[usize(index)].path);
}

void
Si2600ConfigController::installTestCartridge()
{
    parent->media()->attachTestCartridge();
}

void
Si2600ConfigController::deleteCartridge()
{
    parent->media()->detachCartridge();
}

void
Si2600ConfigController::copyToLibrary(const fs::path &path)
{
    const auto info = CartManager::identify(path);
    if (!info || !info->listed) return;

    // Cartridges are named by SHA-1
    const auto dir = fs::path(AppController::romLibraryDir(Platform::ATARI2600).toStdWString());
    const auto dest = dir / (info->sha1 + ".a26");

    // Already there
    std::error_code ec;
    if (fs::exists(dest, ec)) return;

    if (!fs::copy_file(path, dest, ec)) {

        emit showError(tr("Failed to add the cartridge to the library."), QString::fromStdString(ec.message()));
        return;
    }

    // Make it show up in the list
    CartManager::shared().scanFolders();
    emit romConfigChanged();
}

i64
Si2600ConfigController::get(Opt opt, isize id) const
{
    try { return Si2600Controller::core().get(opt, id); } catch (...) { return 0; }
}

void
Si2600ConfigController::set(Opt opt, i64 value)
{
    /* A control that follows the machine also writes back what it was just
     * told, e.g., a combo box whose index is bound to the option. Such a write
     * changes nothing. Skip it.
     */
    if (get(opt) != value) Si2600Controller::core().setAsync(opt, value);
}

void
Si2600ConfigController::set(Opt opt, i64 value, isize id)
{
    if (get(opt, id) != value) Si2600Controller::core().setAsync(opt, value, id);
}

void
Si2600ConfigController::restoreDefaults(std::initializer_list<Opt> options)
{
    for (auto opt : options) Si2600Controller::core().setAsync(opt, Tiara::getDefault(opt));
}

QVariantList
Si2600ConfigController::colorPalette() const
{
    // The core delivers the colors in the texture format (ARGB)
    QVariantList result;
    for (int i = 0; i < 128; i++) {
        result.append(QColor::fromRgb(QRgb(Si2600Controller::core().tia.getColor(i))));
    }
    return result;
}

int
Si2600ConfigController::fps() const
{
    return (int)Si2600Controller::core().tia.getTraits().fps;
}

double
Si2600ConfigController::cpuFrequency() const
{
    return double(Si2600Controller::core().tia.getTraits().cpuFrequency);
}

int
Si2600ConfigController::scanlines() const
{
    return (int)Si2600Controller::core().tia.getTraits().height;
}

int
Si2600ConfigController::uniqueColors() const
{
    switch (Si2600Controller::core().tia.getTraits().palette) {

        case TIAPalette::NTSC:  return 128;
        case TIAPalette::PAL:   return 104;
        default:                return 8;
    }
}

void
Si2600ConfigController::restoreHardwareDefaults()
{
    restoreDefaults({
        Opt::TIA_REVISION,
        Opt::TIA_AUTO_DETECT,
        Opt::MEM_INIT_PATTERN
    });
}

void
Si2600ConfigController::restoreControllersDefaults()
{
    restoreDefaults({
        Opt::PORT_DEVICE,
        Opt::PORT_AUTO_DETECT,
        Opt::AUTOFIRE,
        Opt::AUTOFIRE_BURSTS,
        Opt::AUTOFIRE_BULLETS,
        Opt::AUTOFIRE_DELAY
    });
}

void
Si2600ConfigController::restorePerformanceDefaults()
{
    restoreDefaults({
        Opt::ATARI_WARP_MODE,
        Opt::ATARI_VSYNC,
        Opt::ATARI_SPEED_BOOST,
        Opt::ATARI_RUN_AHEAD,
        Opt::TIA_COLLISIONS
    });
}

void
Si2600ConfigController::setCollision(int bit, bool value)
{
    auto mask = collisions();
    set(Opt::TIA_COLLISIONS, i64(value ? mask | (1 << bit) : mask & ~(1 << bit)));
}

void
Si2600ConfigController::restoreAudioDefaults()
{
    restoreDefaults({
        Opt::AUD_VOL0,
        Opt::AUD_VOL1,
        Opt::AUD_PAN0,
        Opt::AUD_PAN1,
        Opt::AUD_VOL_L,
        Opt::AUD_VOL_R,
        Opt::AUD_ASR,
        Opt::AUD_SAMPLING,
        Opt::AUD_BUFFER_SIZE
    });
}

void
Si2600ConfigController::restoreVideoDefaults()
{
    restoreDefaults({
        Opt::MON_PALETTE,
        Opt::MON_BRIGHTNESS,
        Opt::MON_CONTRAST,
        Opt::MON_SATURATION,
        Opt::MON_HCENTER,
        Opt::MON_VCENTER,
        Opt::MON_HZOOM,
        Opt::MON_VZOOM,
        Opt::VID_WHITE_NOISE
    });
}

void
Si2600ConfigController::restoreServerDefaults()
{
    auto &core = Si2600Controller::core();

    for (auto server : { ServerType::RSH, ServerType::RPC, ServerType::PROM, ServerType::MCP }) {

        // ENABLE comes last, so the server restarts with the right settings
        for (auto opt : { Opt::SRV_TRANSPORT, Opt::SRV_PORT, Opt::SRV_ENABLE }) {
            core.setAsync(opt, Tiara::getDefault(opt, isize(server)), isize(server));
        }
    }
}

QList<bool>
Si2600ConfigController::xrayChannels() const
{
    QList<bool> result;
    for (isize i = 0; i < XRAY_CHANNEL_COUNT; i++) {
        result << bool(get(Opt(long(Opt::XRAY_CHANNEL0) + i)));
    }
    return result;
}

QList<QColor>
Si2600ConfigController::xrayColors() const
{
    QList<QColor> result;
    for (isize i = 0; i < XRAY_COLOR_COUNT; i++) {

        // Red is stored in the lowest byte
        auto value = u32(get(Opt(long(Opt::XRAY_COLOR0) + i)));
        result << QColor(value & 0xFF, (value >> 8) & 0xFF, (value >> 16) & 0xFF);
    }
    return result;
}

void
Si2600ConfigController::enableXrayChannel(int nr, bool value)
{
    if (nr >= 0 && nr < XRAY_CHANNEL_COUNT) set(Opt(long(Opt::XRAY_CHANNEL0) + nr), (i64)value);
}

void
Si2600ConfigController::cutXrayLayer(int nr, bool value)
{
    if (nr < 0 || nr >= XRAY_LAYER_COUNT) return;

    auto mask = i64(1) << nr;
    auto layers = get(Opt::XRAY_CUT_LAYERS);
    set(Opt::XRAY_CUT_LAYERS, value ? layers | mask : layers & ~mask);
}

void
Si2600ConfigController::setXrayColor(int nr, const QColor &color)
{
    if (nr < 0 || nr >= XRAY_COLOR_COUNT) return;

    set(Opt(long(Opt::XRAY_COLOR0) + nr),
        (i64(0xFF) << 24) | (i64(color.blue()) << 16) | (i64(color.green()) << 8) | i64(color.red()));
}

//
// Summary
//

namespace {

// Returns the preset that fits the current configuration, or -1
template <class Preset> int currentPreset(Tiara &core, Preset last)
{
    for (long i = 0; i <= long(last); i++) {

        bool matches = true;
        for (auto &[option, value, id] : Tiara::presetOptions(Preset(i))) {

            // Options for all components are checked for the first component
            matches &= core.get(option, std::max(id, isize(0))) == value;
        }
        if (matches) return int(i);
    }
    return -1;
}

bool is50Hz(TIARevision revision)
{
    return
    revision == TIARevision::PAL ||
    revision == TIARevision::SECAM ||
    revision == TIARevision::NTSC50;
}

QString deviceName(ControlPortDevice device)
{
    switch (device) {

        case ControlPortDevice::JOYSTICK:   return "Joystick";
        case ControlPortDevice::PADDLES:    return "Paddles";
        case ControlPortDevice::KEYPAD:     return "Keypad";
        default:                            return "Nothing";
    }
}

}

QVariantMap
Si2600ConfigController::summary() const
{
    QVariantMap result;

    try {

        auto &core = Si2600Controller::core();
        auto value = [&](Opt opt, isize id = 0) { return core.get(opt, id); };
        auto revision = TIARevision(value(Opt::TIA_REVISION));
        bool pal = is50Hz(revision);

        result["revision"]      = int(revision);
        result["pal"]           = pal;
        result["monitorPreset"] = currentPreset(core, MonitorPreset::CRT);
        result["profilePreset"] = currentPreset(core, ProfilePreset::GAMING);

        //
        // Machine
        //

        QVariantList features;
        auto add = [&](const QString &text, bool warning = false) {
            features.append(QVariantMap { { "text", text }, { "warning", warning } });
        };

        static const char *tia[] = {
            "NTSC", "PAL", "SECAM", "NTSC colors, 50 Hz", "PAL colors, 60 Hz", "SECAM colors, 60 Hz"
        };

        add(QString("MOS 6507 CPU at %1 MHz").arg(cpuFrequency() / 1000000.0, 0, 'f', 2));
        add(QString("TIA (%1)").arg(int(revision) >= 0 && int(revision) < 6 ? tia[int(revision)] : "?"));
        add("MOS 6532 PIA with 128 bytes RAM");

        /*
        if (hasCartridge()) {

            auto title = cartTitle();
            auto type = cartType();
            if (title.isEmpty()) title = "Unknown cartridge";
            add(title);
            if (!type.isEmpty()) add("Cartridge type: " + type);

        } else {

            add("No cartridge inserted", true);
        }
        */

        add("Left port: " + deviceName(ControlPortDevice(value(Opt::PORT_DEVICE, 0))));
        add("Right port: " + deviceName(ControlPortDevice(value(Opt::PORT_DEVICE, 1))));
        add(QString("%1 frames per second").arg(fps()));
        add(QString("%1 scanlines per frame").arg(scanlines()));
        add(QString("%1 unique colors").arg(uniqueColors()));
        result["features"] = features;

        //
        // Monitor
        //

        QStringList monitor, effects;

        if (value(Opt::MON_SCANLINES)) effects.append("scanlines");
        if (value(Opt::MON_DOTMASK)) effects.append("dot mask");
        if (value(Opt::MON_BLOOM)) effects.append("bloom");

        if (effects.isEmpty()) {
            monitor.append("Flat-panel picture");
        } else {
            auto last = effects.takeLast();
            monitor.append("CRT look with " +
                           (effects.isEmpty() ? last : effects.join(", ") + " and " + last));
        }

        switch (tiara::Palette(value(Opt::MON_PALETTE))) {

            case tiara::Palette::BLACK_WHITE:  monitor.append("Black-and-white picture"); break;
            case tiara::Palette::PAPER_WHITE:  monitor.append("Paper-white picture"); break;
            case tiara::Palette::GREEN:        monitor.append("Green monochrome picture"); break;
            case tiara::Palette::AMBER:        monitor.append("Amber monochrome picture"); break;
            case tiara::Palette::SEPIA:        monitor.append("Sepia picture"); break;
            default:                           monitor.append("Color picture"); break;
        }

        switch (Upscaler(value(Opt::MON_UPSCALER))) {

            case Upscaler::EPX_2X:  monitor.append(QString::fromUtf8("EPX upscaler (2×)")); break;
            case Upscaler::XBR_4X:  monitor.append(QString::fromUtf8("xBR upscaler (4×)")); break;

            default:

                monitor.append(value(Opt::MON_BLUR) && value(Opt::MON_BLUR_RADIUS) > 0 ?
                               "Soft pixels" : "Sharp pixels");
        }
        result["monitor"] = monitor;

        //
        // Profile
        //

        QStringList profile, timing;

        // Speed
        profile.append(Warp(value(Opt::ATARI_WARP_MODE)) == Warp::ALWAYS ? "Permanent warp" : "No warp mode");

        // Responsiveness
        if (auto frames = value(Opt::ATARI_RUN_AHEAD); frames > 0) {
            timing.append(QString("%1-frame run-ahead").arg(frames));
        }
        if (value(Opt::ATARI_VSYNC)) timing.append("VSYNC");
        profile.append(timing.isEmpty() ? QString("No run-ahead") : timing.join(" and "));

        // Accuracy (the bits of the collision pairs offered on the Performance panel)
        constexpr i64 pairs = 0xEFFF;
        auto enabled = value(Opt::TIA_COLLISIONS) & pairs;
        profile.append(enabled == pairs ? "All collision checks" :
                       enabled == 0 ? "No collision checks" : "Some collision checks");

        result["profile"] = profile;

    } catch (...) { }

    return result;
}

void
Si2600ConfigController::toggleVideoFormat()
{
    auto revision = TIARevision(get(Opt::TIA_REVISION));
    setupConsole(int(is50Hz(revision) ? TIARevision::NTSC : TIARevision::PAL));
}

void
Si2600ConfigController::setupConsole(int revision)
{
    try {

        Si2600Controller::core().set(Opt::TIA_REVISION, i64(revision));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to set up the console."), e.what());
    }
    emit configChanged();
}

int
Si2600ConfigController::model() const
{
    if (tiaAutoDetect()) return 0;

    switch (TIARevision(get(Opt::TIA_REVISION))) {

        case TIARevision::NTSC:  return 1;
        case TIARevision::PAL:   return 2;
        case TIARevision::SECAM: return 3;
        default:                 return -1;
    }
}

void
Si2600ConfigController::setupModel(int model)
{
    static constexpr TIARevision revisions[] = { TIARevision::NTSC, TIARevision::PAL, TIARevision::SECAM };

    if (model < 0 || model > 3) return;

    // The detection would replace the chosen console after a few frames
    setTiaAutoDetect(model == 0);
    if (model > 0) setupConsole(int(revisions[model - 1]));
}

void
Si2600ConfigController::setupMonitor(int monitor)
{
    try {

        Si2600Controller::core().set(MonitorPreset(monitor));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to set up the monitor."), e.what());
    }
    emit configChanged();
}

void
Si2600ConfigController::setupProfile(int profile)
{
    try {

        Si2600Controller::core().set(ProfilePreset(profile));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to apply the profile."), e.what());
    }
    emit configChanged();
}

void
Si2600ConfigController::setupStandardConfig()
{
    setupConsole(int(TIARevision::NTSC));
    setupMonitor(int(MonitorPreset::TFT));
    setupProfile(int(ProfilePreset::DEFAULT));
}
