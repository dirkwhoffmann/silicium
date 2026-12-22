// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600MediaController.h"
#include "Si2600Controller.h"
#include <filesystem>

using namespace tiara;

static std::filesystem::path
toPath(const QUrl &url)
{
    return std::filesystem::path(url.toLocalFile().toStdWString());
}

Si2600MediaController::Si2600MediaController(Si2600Controller *parent)
    : Controller(parent), parent(parent)
{

}

bool
Si2600MediaController::attachFromLibrary(const std::filesystem::path &path)
{
    try {

        Si2600Controller::core().attachCartridge(path);

    } catch (const std::exception &) {

        // The core has sent a message. Si2600Controller shows the error.
        return false;
    }

    // Switch on the console
    if (!Si2600Controller::core().isPoweredOn()) parent->run();

    refresh();
    return true;
}

bool
Si2600MediaController::attachTestCartridge()
{
    try {

        Si2600Controller::core().attachTestCartridge();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to attach the test cartridge."), e.what());
        return false;
    }

    // Switch on the console
    if (!Si2600Controller::core().isPoweredOn()) parent->run();

    refresh();
    return true;
}

bool
Si2600MediaController::attachCartridge(const QUrl &url)
{
    if (!attachFromLibrary(toPath(url))) return false;

    m_recentCartridges.removeAll(url.toString());
    m_recentCartridges.prepend(url.toString());
    while (m_recentCartridges.size() > maxRecentCartridges) m_recentCartridges.removeLast();
    emit recentCartridgesChanged();

    return true;
}

void
Si2600MediaController::detachCartridge()
{
    try {

        Si2600Controller::core().detachCartridge();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to detach the cartridge."), e.what());
    }

    refresh();
}

void
Si2600MediaController::attachRecentCartridge(int index)
{
    if (index < 0 || index >= m_recentCartridges.size()) return;

    attachCartridge(QUrl(m_recentCartridges.at(index)));
}

void
Si2600MediaController::clearRecentCartridges()
{
    m_recentCartridges.clear();
    emit recentCartridgesChanged();
}

void
Si2600MediaController::saveSnapshot(const QUrl &url)
{
    try {

        Si2600Controller::core().saveSnapshot(toPath(url));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to save the snapshot."), e.what());
    }
}

void
Si2600MediaController::loadSnapshot(const QUrl &url)
{
    try {

        // A snapshot can only be restored if the console is switched on
        if (!Si2600Controller::core().isPoweredOn()) Si2600Controller::core().run();
        Si2600Controller::core().loadSnapshot(toPath(url));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to load the snapshot."), e.what());
    }

    refresh();
}

void
Si2600MediaController::open(const QUrl &url)
{
    Snapshot::isCompatible(toPath(url)) ? loadSnapshot(url) : (void)attachCartridge(url);
}

QString
Si2600MediaController::typeName() const
{
    return cartridgeAttached() ? QString::fromUtf8(CartTypeEnum::key(m_info.type)) : QString();
}

void
Si2600MediaController::refresh()
{
    m_info = Si2600Controller::core().getCartridgeInfo();
    emit cartridgeChanged();
}
