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

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

QuickStart &
QuickStart::instance()
{
    static QuickStart *inst = new QuickStart();
    return *inst;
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

QUrl
QuickStart::create(const QList<QUrl> &urls, const QString &platformKey, const QString &model)
{
    LogTask task("Creating a virtual machine from dropped files...");

    const auto platform =
    platformKey == "amiga" ? Platform::AMIGA :
    platformKey == "atari" ? Platform::ATARI2600 : Platform::C64;

    try {

        // Collect the files that belong to the platform
        auto sorted = urls;
        sortNaturally(sorted);

        MachineFactory::Spec spec {

            .platform = platform,
            .model    = model.toStdString(),
            .rom      = platform == Platform::AMIGA ? "aros" : "mega"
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
        auto path = MachineFactory::create(defaultPath(name).toStdString(), spec);

        return QUrl::fromLocalFile(QString::fromStdString(path.string()));

    } catch (const std::exception &e) {

        emit HubController::instance().showError("Failed to create virtual machine.", e.what());
        return QUrl();
    }
}

QString
QuickStart::defaultFolder()
{
    // The app's data folder (e.g., ~/Library/Application Support/dirkwhoffmann/Silicium)
    auto appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(appData).filePath("Machines");
}

QString
QuickStart::displayFolder() const
{
    auto folder = defaultFolder();
    auto home = QDir::homePath();

    if (folder.startsWith(home)) folder.replace(0, home.size(), "~");
    return QDir::toNativeSeparators(folder);
}

// Strips characters a file name can't hold
static QString
stripIllegalCharacters(QString name)
{
    static const QRegularExpression illegal(R"([/\\:*?"<>|])");
    return name.remove(illegal).simplified();
}

QString
QuickStart::defaultPath(const QString &name)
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

    name = stripIllegalCharacters(name);
    return name.isEmpty() ? "Untitled" : name;
}
