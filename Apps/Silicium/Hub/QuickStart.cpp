// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "QuickStart.h"
#include "HubController.h"
#include "Logger.h"
#include "MachineFactory.h"
#include "Preferences.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

QuickStart &
QuickStart::instance()
{
    static QuickStart *inst = new QuickStart();
    return *inst;
}

QuickStart::QuickStart()
{
    // Bindings on launchSetting() follow the quick start settings
    connect(&Preferences::instance(), &Preferences::emulatorPrefsChanged, this, [this] {
        m_revision++;
        emit revisionChanged();
    });
}

// Sorts files naturally, so that "disk2" comes before "disk10"
static void
sortNaturally(QList<QUrl> &urls)
{
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);

    std::stable_sort(urls.begin(), urls.end(), [&](const QUrl &a, const QUrl &b) {
        return collator.compare(a.fileName(), b.fileName()) < 0;
    });
}

QVariantMap
QuickStart::classify(const QList<QUrl> &urls) const
{
    int amiga = 0, c64 = 0, atari = 0, machines = 0;
    QStringList names;

    auto sorted = urls;
    sortNaturally(sorted);

    for (const auto &url : sorted) {

        if (!url.isLocalFile()) continue;

        const auto path = url.toLocalFile();

        if (QFileInfo(path).suffix().compare("rvm", Qt::CaseInsensitive) == 0) {
            machines++;
            continue;
        }

        auto kind = MachineFactory::classify(path.toStdString());
        auto platform = MachineFactory::platformOf(kind);
        if (!platform) continue;

        (*platform == Platform::AMIGA ? amiga : *platform == Platform::ATARI2600 ? atari : c64)++;
        names << url.fileName();
    }

    return {
        { "amiga", amiga }, { "c64", c64 }, { "atari", atari }, { "machines", machines }, { "names", names } };
}

// The models and Roms on offer, as { value, text } pairs
using Choices = std::vector<std::pair<QString, QString>>;

static const Choices amigaModels = {

    { "a500", "Amiga 500" }, { "a1000", "Amiga 1000" }, { "a2000", "Amiga 2000" },
    { "a500+", "Amiga 500+" }, { "a600", "Amiga 600" }, { "a1200", "Amiga 1200" },
    { "a3000", "Amiga 3000" }, { "a4000", "Amiga 4000" }
};

static const Choices c64Models = {

    { "early", "Early C64" }, { "c64", "C64" }, { "c64ii", "C64 II" }
};

// The Atari consoles differ in the TV standard only
static const Choices atariModels = {

    { "auto", "Automatic" }, { "ntsc", "NTSC" }, { "pal", "PAL" }, { "secam", "SECAM" }
};

static const Choices &
modelChoices(const QString &platform)
{
    return platform == "amiga" ? amigaModels : platform == "atari" ? atariModels : c64Models;
}

static bool
contains(const Choices &choices, const QString &value)
{
    return std::ranges::any_of(choices, [&](const auto &c) { return c.first == value; });
}

static Platform
platformOf(const QString &key)
{
    return key == "amiga" ? Platform::AMIGA : key == "atari" ? Platform::ATARI2600 : Platform::C64;
}

// The free Roms that stand in for missing originals
static QString
freeRom(const QString &platform)
{
    return platform == "amiga" ? "aros" : platform == "atari" ? "" : "mega";
}

QString
QuickStart::settingModel(const QString &platform) const
{
    auto &prefs = Preferences::instance();

    const auto model =
    platform == "amiga" ? prefs.getQuickStartAmigaModel() :
    platform == "atari" ? prefs.getQuickStartAtariModel() : prefs.getQuickStartC64Model();

    if (contains(modelChoices(platform), model)) return model;
    return platform == "amiga" ? "a500" : platform == "atari" ? "auto" : "c64";
}

QString
QuickStart::settingRom(const QString &platform) const
{
    auto &prefs = Preferences::instance();

    if (platform == "amiga") {

        const auto rom = prefs.getQuickStartAmigaRom();
        return QStringList { "native", "aros", "kickslopstart", "diag" }.contains(rom) ? rom : "aros";
    }
    if (platform == "c64") {

        const auto rom = prefs.getQuickStartC64Rom();
        return QStringList { "native", "mega" }.contains(rom) ? rom : "mega";
    }
    return "";
}

QString
QuickStart::effectiveRom(const QString &platform, const QString &model, const QString &rom) const
{
    if (rom == "native" && !MachineFactory::nativeRoms(platformOf(platform), model.toStdString())) {
        return freeRom(platform);
    }
    return rom;
}

QString
QuickStart::modelText(const QString &platform, const QString &model) const
{
    for (const auto &[value, text] : modelChoices(platform)) if (value == model) return text;
    return model;
}

QString
QuickStart::romText(const QString &platform, const QString &model, const QString &rom) const
{
    if (platform == "amiga") {

        if (rom == "native") return QString::fromStdString(MachineFactory::nativeRomName(model.toStdString()));
        if (rom == "aros") return "Aros ROM";
        if (rom == "kickslopstart") return "Kickslopstart";
        if (rom == "diag") return "DiagROM";
    }
    if (platform == "c64") {

        if (rom == "native") return "Original ROMs";
        if (rom == "mega") return "OpenROMs";
    }
    return rom;
}

QVariantList
QuickStart::models(const QString &platform) const
{
    QVariantList result;
    for (const auto &[value, text] : modelChoices(platform)) {
        result << QVariantMap { { "value", value }, { "text", text } };
    }
    return result;
}

QVariantList
QuickStart::roms(const QString &platform, const QString &model) const
{
    QStringList values;
    if (platform == "amiga") values = { "native", "aros", "kickslopstart", "diag" };
    if (platform == "c64") values = { "native", "mega" };

    QVariantList result;
    for (const auto &value : values) {
        result << QVariantMap { { "value", value }, { "text", romText(platform, model, value) } };
    }
    return result;
}

QVariantMap
QuickStart::describe(const QString &platform, const QString &model, const QString &rom) const
{
    auto line = [](const QString &text, bool error = false) {
        return QVariantMap { { "text", text }, { "error", error } };
    };

    if (platform == "atari") {

        if (model == "auto") return line("The TV standard is detected from the game");
        return line("The game always runs in " + modelText(platform, model));
    }

    if (rom == "native") {

        const auto name = romText(platform, model, rom);
        const auto found = effectiveRom(platform, model, rom) == "native";

        if (platform == "amiga") {

            return found ? line(name + " from the Rom library")
                         : line(name + " is not in the Rom library. The Aros ROM is used instead.", true);
        }
        return found ? line("Original ROMs from the Rom library")
                     : line("The original ROMs are not in the Rom library. The OpenROMs are used instead.", true);
    }

    if (rom == "aros" || rom == "kickslopstart") return line("Free Kickstart replacement");
    if (rom == "diag") return line("Hardware diagnostics instead of Kickstart");
    if (rom == "mega") return line("Free replacement for the original ROMs");
    return line("");
}

QVariantMap
QuickStart::launchSetting(const QString &platform, const QString &model) const
{
    const auto m = model.isEmpty() ? settingModel(platform) : model;
    const auto r = effectiveRom(platform, m, settingRom(platform));

    return {

        { "model", m },
        { "rom", r },
        { "modelText", modelText(platform, m) },
        { "romText", romText(platform, m, r) }
    };
}

void
QuickStart::scanRoms()
{
    MachineFactory::scanRomLibraries();
    m_revision++;
    emit revisionChanged();
}

bool
QuickStart::optionKeyDown() const
{
    return QGuiApplication::queryKeyboardModifiers() & Qt::AltModifier;
}

QUrl
QuickStart::create(const QList<QUrl> &urls, const QString &platformKey, const QString &model)
{
    LogTask task("Creating a virtual machine from dropped files...");

    const auto platform = platformOf(platformKey);

    try {

        // Collect the files that belong to the platform
        auto sorted = urls;
        sortNaturally(sorted);

        // Set the machine up as the quick start setting says. The Rom
        // libraries are scanned first, so that original Roms are found.
        if (settingRom(platformKey) == "native") MachineFactory::scanRomLibraries();
        const auto setting = launchSetting(platformKey, model);

        MachineFactory::Spec spec {

            .platform = platform,
            .model    = setting["model"].toString().toStdString(),
            .rom      = setting["rom"].toString().toStdString()
        };

        QString firstName;

        for (const auto &url : sorted) {

            if (!url.isLocalFile()) continue;

            const auto path = url.toLocalFile().toStdString();
            if (MachineFactory::platformOf(MachineFactory::classify(path)) != platform) continue;

            if (firstName.isEmpty()) firstName = url.fileName();
            spec.media.push_back(path);
        }

        if (spec.media.empty()) {
            throw std::runtime_error("None of the files can be used with this machine.");
        }

        // Name the machine after the first file
        const auto name = machineName(firstName);
        spec.name = name.toStdString();

        // Create the machine in the default folder
        auto path = MachineFactory::create(MachineFactory::defaultPath(name).toStdString(), spec);

        return QUrl::fromLocalFile(QString::fromStdString(path.string()));

    } catch (const std::exception &e) {

        emit HubController::instance().showError("Failed to create virtual machine.", e.what());
        return QUrl();
    }
}

QString
QuickStart::displayFolder() const
{
    auto folder = MachineFactory::defaultFolder();
    auto home = QDir::homePath();

    if (folder.startsWith(home)) folder.replace(0, home.size(), "~");
    return QDir::toNativeSeparators(folder);
}

QString
QuickStart::machineName(const QString &fileName)
{
    auto name = QFileInfo(fileName).completeBaseName();

    // Separators become spaces
    name.replace('_', ' ');

    // Strip disk numbers, such as "disk1", "Disk 2 of 3" or "(Disk 1)"
    static const QRegularExpression disk(
        R"([\s\-]*[\(\[]?\s*disk\s*\d+(\s*of\s*\d+)?\s*[\)\]]?\s*$)",
        QRegularExpression::CaseInsensitiveOption);
    name.remove(disk);

    name = MachineFactory::stripIllegalCharacters(name);
    return name.isEmpty() ? "Untitled" : name;
}
