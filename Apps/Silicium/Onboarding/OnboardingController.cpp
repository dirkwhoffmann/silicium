// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "OnboardingController.h"

#include "Assets.h"
#include "HubController.h"
#include "Logger.h"
#include "MachineFactory.h"
#include "QuickStart.h"
#include "Silicium.h"

#include <QDir>

using utl::IOError;
using retro::vault::Platform;
using namespace retro::vault;

OnboardingController::OnboardingController(QObject *parent) : Controller(parent)
{
    buildPageList();
}

OnboardingController *
OnboardingController::instance()
{
    static OnboardingController *inst = new OnboardingController();
    return inst;
}

QString
OnboardingController::nextPage() const
{
    int idx = int(m_pageList.indexOf(m_page));
    if (idx >= 0 && idx < m_pageList.size() - 1) return m_pageList[idx + 1];
    return QString();
}

QString
OnboardingController::prevPage() const
{
    int idx = int(m_pageList.indexOf(m_page));
    if (idx > 0) return m_pageList[idx - 1];
    return QString();
}

void
OnboardingController::next()
{
    setPage(nextPage());
}

void
OnboardingController::prev()
{
    setPage(prevPage());
}

bool
OnboardingController::hasNextPage() const
{
    return !m_pageList.empty() && m_page != m_pageList.last();
}

bool
OnboardingController::hasPrevPage() const
{
    return !m_pageList.empty() && m_page != m_pageList.first();
}

QUrl
OnboardingController::platformIcon() const
{
    if (m_platform == "c64") return Assets::getIconUrl(Assets::Icon::C64Logo);
    if (m_platform == "amiga") return Assets::getIconUrl(Assets::Icon::AmigaLogo);
    if (m_platform == "atari") return Assets::getIconUrl(Assets::Icon::AtariLogo);

    return QUrl("");
}

void
OnboardingController::setPage(const QString &value)
{
    if (value != "" && value != m_page) {

        m_page = value;
        emit pageChanged();
    }
}

int
OnboardingController::index() const
{
    return int(m_pageList.indexOf(m_page));
}

void
OnboardingController::setIndex(int value)
{
    if (value >= 0 && value <= m_pageList.size()) {
        setPage(m_pageList[value]);
    }
}

QString
OnboardingController::modelName() const
{
    // The Amiga models are named after their number ("a500+", "a1200", ...)
    if (m_platform == "amiga" && m_modelAmiga == "cdtv") return "Commodore CDTV";
    if (m_platform == "amiga") return "Amiga " + (m_modelAmiga == "cd32" ? "CD32" : m_modelAmiga.mid(1));

    if (m_platform == "atari") return "Atari 2600";

    return m_modelC64 == "early" ? "Early C64" : m_modelC64 == "c64ii" ? "C64 II" : "C64";
}

QString
OnboardingController::suggestedName() const
{
    // A name is taken if a machine in the library or a file bears it
    auto taken = [](const QString &name) {

        for (const auto *vm : Silicium::instance().getLibrary().getVirtualMachines()) {

            const auto other = QString::fromStdString(vm->getManifest().name);
            if (name.compare(other, Qt::CaseInsensitive) == 0) return true;
        }
        return QDir(MachineFactory::defaultFolder()).exists(name + ".rvm");
    };

    const auto base = modelName();
    auto result = base;

    for (int nr = 2; taken(result); nr++) result = base + "-" + QString::number(nr);
    return result;
}

void
OnboardingController::setName(const QString &value)
{
    if (value != m_name) {

        m_name = value;
        emit nameChanged();
    }
}

void
OnboardingController::setPlatform(const QString &value)
{
    if (value != m_platform) {

        m_platform = value;
        buildPageList();
        emit platformChanged();
    }
}

void
OnboardingController::setModelC64(const QString &value)
{
    if (value != m_modelC64) {

        m_modelC64 = value;
        emit modelC64Changed();
        romsMayHaveChanged();
    }
}

void
OnboardingController::setRomC64(const QString &value)
{
    if (value != m_romC64) {

        m_romC64 = value;
        emit romC64Changed();
    }
}

void
OnboardingController::setModelAmiga(const QString &value)
{
    if (value != m_modelAmiga) {

        m_modelAmiga = value;
        emit modelAmigaChanged();
        romsMayHaveChanged();
    }
}

void
OnboardingController::setModelAtari(const QString &value)
{
    if (value != m_modelAtari) {

        m_modelAtari = value;
        emit modelAtariChanged();
    }
}

void
OnboardingController::setRomAmiga(const QString &value)
{
    if (value != m_romAmiga) {

        m_romAmiga = value;
        emit romAmigaChanged();
    }
}

QString
OnboardingController::romC64() const
{
    // Fall back to the free Roms while the original ones are missing
    return m_romC64 == "native" && !hasNativeRomsC64() ? "mega" : m_romC64;
}

QString
OnboardingController::romAmiga() const
{
    // Fall back to the free Roms while the original one is missing
    return m_romAmiga == "native" && !hasNativeRomAmiga() ? "aros" : m_romAmiga;
}

bool
OnboardingController::hasNativeRomAmiga() const
{
    return MachineFactory::nativeRoms(Platform::AMIGA, m_modelAmiga.toStdString()).has_value();
}

QString
OnboardingController::nativeRomAmigaName() const
{
    return QString::fromStdString(MachineFactory::nativeRomName(m_modelAmiga.toStdString()));
}

bool
OnboardingController::hasNativeRomsC64() const
{
    return MachineFactory::nativeRoms(Platform::C64, m_modelC64.toStdString()).has_value();
}

void
OnboardingController::scanRoms()
{
    MachineFactory::scanRomLibraries();
    romsMayHaveChanged();
}

void
OnboardingController::romsMayHaveChanged()
{
    emit nativeRomsChanged();
    emit romAmigaChanged();
    emit romC64Changed();
}

void
OnboardingController::buildPageList()
{
    QStringList flow;

    flow << "welcome";

    if (m_platform == "amiga") {

        flow << "amigaModel";
        flow << "amigaRoms";

    } else if (m_platform == "c64") {

        flow << "c64Model";
        flow << "c64Roms";

    } else if (m_platform == "atari") {

        flow << "atariModel";
    }

    flow << "summary";

    if (m_pageList != flow) {

        m_pageList = flow;
    }
}

QUrl
OnboardingController::create()
{
    LogTask task("Creating new virtual machine...");

    try {

        const auto newName = name();
        MachineFactory::Spec spec { .name = newName.toStdString() };

        if (m_platform == "amiga") {

            spec.platform = Platform::AMIGA;
            spec.model    = m_modelAmiga.toStdString();
            spec.rom      = romAmiga().toStdString();

        } else if (m_platform == "atari") {

            spec.platform = Platform::ATARI2600;
            spec.model    = m_modelAtari.toStdString();

        } else {

            spec.platform = Platform::C64;
            spec.model    = m_modelC64.toStdString();
            spec.rom      = romC64().toStdString();
        }

        auto rvmPath = MachineFactory::create(MachineFactory::defaultPath(newName).toStdString(), spec);

        return QUrl::fromLocalFile(QString::fromStdString(rvmPath.string()));

    } catch (const std::exception &e) {

        // The Hub shows the error. Nobody listens to our own signal.
        emit HubController::instance().showError("Failed to create virtual machine.", e.what());
        return QUrl();
    }
}
