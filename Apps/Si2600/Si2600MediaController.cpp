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
#include "MediaArchive.h"
#include <filesystem>

using namespace tiara;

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
    try {

        const MediaFile file(url);
        if (!attachFromLibrary(file.path())) return false;

    } catch (const std::exception &e) {

        emit showError(tr("Failed to attach the cartridge."), e.what());
        return false;
    }

    // Remember the archive if the cartridge was unpacked from there
    const auto str = MediaArchive::archiveUrl(url).toString();
    m_recentCartridges.removeAll(str);
    m_recentCartridges.prepend(str);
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
Si2600MediaController::clearRecentCartridges()
{
    m_recentCartridges.clear();
    emit recentCartridgesChanged();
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
