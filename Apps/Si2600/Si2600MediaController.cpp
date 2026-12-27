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
    connect(&m_mediaFolder, &MediaFolder::changed, this, &Si2600MediaController::includedCartridgesChanged);
    connect(parent, &Si2600Controller::rvmChanged, this, [this, parent] {
        m_mediaFolder.setMachine(parent->getRVMPath());
    });
}

bool
Si2600MediaController::attachFromLibrary(const std::filesystem::path &path)
{
    try {

        Si2600Controller::core().cartPort.attachCartridge(path);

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

        Si2600Controller::core().cartPort.attachTestCartridge();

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

    // The cartridges of the virtual machine have their own menu
    if (m_mediaFolder.contains(url)) return true;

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

        Si2600Controller::core().cartPort.detachCartridge();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to detach the cartridge."), e.what());
    }

    refresh();
}

void
Si2600MediaController::addIncludedCartridges(const QList<QUrl> &urls)
{
    try {

        for (const auto &url : urls) m_mediaFolder.add(url);

    } catch (const std::exception &e) {

        m_mediaFolder.refresh();
        emit showError(tr("Failed to add the cartridge."), e.what());
    }
}

void
Si2600MediaController::browseIncludedMedia()
{
    try { m_mediaFolder.browse(); } catch (const std::exception &e) {

        emit showError(tr("Failed to open the media folder."), e.what());
    }
}

void
Si2600MediaController::clearRecentlyAttachedCartridges()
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
    {
        Si2600Controller::Suspended suspended;
        m_info = Si2600Controller::core().cartPort.getCartridgeTraits();
    }
    emit cartridgeChanged();
}
