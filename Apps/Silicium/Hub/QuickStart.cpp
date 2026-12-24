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
#include "MediaArchive.h"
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
    std::vector<utl::fs::path> discs;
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

        auto add = [&](MachineFactory::MediaKind kind, const QString &name) {

            auto platform = MachineFactory::platformOf(kind);
            if (!platform) return;

            (*platform == Platform::AMIGA ? amiga : *platform == Platform::ATARI2600 ? atari : c64)++;
            if (kind == MachineFactory::MediaKind::AMIGA_CD) discs.push_back(path.toStdString());
            names << name;
        };

        if (MediaArchive::isArchive(url)) {

            // Look inside. Archives that can't be read are ignored like any other unknown file.
            try {
                for (const auto &[name, kind] : MachineFactory::classifyArchive(path.toStdString())) add(kind, name);
            } catch (const std::exception &e) {
                qCWarning(siLog) << "Can't read" << url.fileName() << ":" << e.what();
            }

        } else {

            add(MachineFactory::classify(path.toStdString()), url.fileName());
        }
    }

    return {

        { "amiga", amiga },
        { "c64", c64 },
        { "atari", atari },
        { "discs", int(discs.size()) },
        { "discModel", discs.empty() ? QString() : QString::fromStdString(MachineFactory::discModel(discs)) },
        { "machines", machines },
        { "names", names }
    };
}

// The display names of the models (see MachineFactory::quickStartModels)
using Choices = std::vector<std::pair<QString, QString>>;

static const Choices amigaModels = {

    { "a500", "Amiga 500" }, { "a1000", "Amiga 1000" }, { "a2000", "Amiga 2000" },
    { "a500+", "Amiga 500+" }, { "a600", "Amiga 600" }, { "a1200", "Amiga 1200" },
    { "a3000", "Amiga 3000" }, { "a4000", "Amiga 4000" },
    { "cd32", "CD32" }, { "cdtv", "CDTV" }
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

static Platform
platformOf(const QString &key)
{
    return key == "amiga" ? Platform::AMIGA : key == "atari" ? Platform::ATARI2600 : Platform::C64;
}

QString
QuickStart::settingModel(const QString &platform) const
{
    return QString::fromStdString(MachineFactory::quickStartModel(platformOf(platform)));
}

QString
QuickStart::settingRom(const QString &platform) const
{
    return QString::fromStdString(MachineFactory::quickStartRom(platformOf(platform)));
}

QString
QuickStart::effectiveRom(const QString &platform, const QString &model, const QString &rom) const
{
    return QString::fromStdString(MachineFactory::effectiveRom(platformOf(platform), model.toStdString(), rom.toStdString()));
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
QuickStart::models(const QString &platform, bool disc) const
{
    QVariantList result;
    for (const auto &[value, text] : modelChoices(platform)) {
        if (disc && !MachineFactory::playsDiscs(value.toStdString())) continue;
        result << QVariantMap { { "value", value }, { "text", text } };
    }
    return result;
}

QVariantList
QuickStart::roms(const QString &platform, const QString &model) const
{
    QVariantList result;
    for (const auto &rom : MachineFactory::quickStartRoms(platformOf(platform))) {

        const auto value = QString::fromStdString(rom);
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

    // The default setting. Falling back to the free Roms is no error, except for
    // the models that need two Roms.
    if (rom == "native") {

        const auto name = romText(platform, model, rom);
        const auto found = effectiveRom(platform, model, rom) == "native";

        if (platform == "amiga") {

            // Two Roms are needed. Either one may be missing.
            if (MachineFactory::playsDiscs(model.toStdString()) && !found) {
                return line("The " + model.toUpper() + " needs two ROMs from the Rom library. The Aros ROM is used instead.", true);
            }
            return found ? line(name + " from the Rom library")
                         : line(name + " is not in the Rom library. The Aros ROM is used instead.");
        }
        return found ? line("Original ROMs from the Rom library")
                     : line("The original ROMs are not in the Rom library. The OpenROMs are used instead.");
    }

    if (rom == "aros" || rom == "kickslopstart") return line("Free Kickstart replacement");
    if (rom == "diag") return line("Hardware diagnostics instead of Kickstart");
    if (rom == "mega") return line("Free replacement for the original ROMs");
    return line("");
}

QVariantMap
QuickStart::launchSetting(const QString &platform, const QString &model, bool disc) const
{
    const auto m = model.isEmpty() ? settingModel(platform) : model;
    const auto r = disc ? QString("native") : effectiveRom(platform, m, settingRom(platform));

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

        std::vector<utl::fs::path> files;
        for (const auto &url : urls) {
            if (url.isLocalFile()) files.push_back(url.toLocalFile().toStdString());
        }

        // Set the machine up as the quick start setting says
        auto spec = MachineFactory::quickStart(platform, files, model.toStdString());
        const auto name = QString::fromStdString(spec.name);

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
