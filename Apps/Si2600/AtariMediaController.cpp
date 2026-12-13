// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "AtariMediaController.h"
#include "AtariController.h"
#include <filesystem>

using namespace tiara;

static std::filesystem::path
toPath(const QUrl &url)
{
    return std::filesystem::path(url.toLocalFile().toStdWString());
}

AtariMediaController::AtariMediaController(AtariController *parent)
    : Controller(parent), parent(parent)
{

}

bool
AtariMediaController::attachFromLibrary(const std::filesystem::path &path)
{
    try {

        AtariController::core().attachCartridge(path);

    } catch (const std::exception &) {

        // The core has sent a message. AtariController shows the error.
        return false;
    }

    // Switch on the console
    if (!AtariController::core().isPoweredOn()) parent->run();

    refresh();
    return true;
}

bool
AtariMediaController::attachTestCartridge()
{
    try {

        AtariController::core().attachTestCartridge();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to attach the test cartridge."), e.what());
        return false;
    }

    // Switch on the console
    if (!AtariController::core().isPoweredOn()) parent->run();

    refresh();
    return true;
}

bool
AtariMediaController::attachCartridge(const QUrl &url)
{
    if (!attachFromLibrary(toPath(url))) return false;

    m_recentCartridges.removeAll(url.toString());
    m_recentCartridges.prepend(url.toString());
    while (m_recentCartridges.size() > maxRecentCartridges) m_recentCartridges.removeLast();
    emit recentCartridgesChanged();

    return true;
}

void
AtariMediaController::detachCartridge()
{
    try {

        AtariController::core().detachCartridge();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to detach the cartridge."), e.what());
    }

    refresh();
}

void
AtariMediaController::attachRecentCartridge(int index)
{
    if (index < 0 || index >= m_recentCartridges.size()) return;

    attachCartridge(QUrl(m_recentCartridges.at(index)));
}

void
AtariMediaController::clearRecentCartridges()
{
    m_recentCartridges.clear();
    emit recentCartridgesChanged();
}

void
AtariMediaController::saveSnapshot(const QUrl &url)
{
    try {

        AtariController::core().saveSnapshot(toPath(url));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to save the snapshot."), e.what());
    }
}

void
AtariMediaController::loadSnapshot(const QUrl &url)
{
    try {

        // A snapshot can only be restored if the console is switched on
        if (!AtariController::core().isPoweredOn()) AtariController::core().run();
        AtariController::core().loadSnapshot(toPath(url));

    } catch (const std::exception &e) {

        emit showError(tr("Failed to load the snapshot."), e.what());
    }

    refresh();
}

void
AtariMediaController::open(const QUrl &url)
{
    Snapshot::isCompatible(toPath(url)) ? loadSnapshot(url) : (void)attachCartridge(url);
}

QString
AtariMediaController::typeName() const
{
    return cartridgeAttached() ? QString::fromUtf8(CartTypeEnum::key(m_info.type)) : QString();
}

void
AtariMediaController::refresh()
{
    m_info = AtariController::core().getCartridgeInfo();
    emit cartridgeChanged();
}
