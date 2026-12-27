// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiC64MediaController.h"
#include "SiC64Controller.h"
#include "MediaArchive.h"
#include <QTimer>

using namespace vc64;

SiC64MediaController::SiC64MediaController(SiC64Controller *parent)
    : Controller(parent), parent(parent)
{
    connect(&m_includedDisks, &MediaFolder::changed, this, &SiC64MediaController::includedDisksChanged);
    connect(&m_includedTapes, &MediaFolder::changed, this, &SiC64MediaController::includedTapesChanged);
    connect(&m_includedCartridges, &MediaFolder::changed, this, &SiC64MediaController::includedCartridgesChanged);
    connect(parent, &SiC64Controller::rvmChanged, this, [this, parent] {
        for (auto *folder : { &m_includedDisks, &m_includedTapes, &m_includedCartridges }) {
            folder->setMachine(parent->getRVMPath());
        }
    });
}

void
SiC64MediaController::addIncluded(MediaFolder &folder, const QList<QUrl> &urls)
{
    try {

        for (const auto &url : urls) folder.add(url);

    } catch (const std::exception &e) {

        folder.refresh();
        emit showError(tr("Failed to add file."), e.what());
    }
}

void
SiC64MediaController::browseIncludedMedia()
{
    // All media reside in the same folder
    try { m_includedDisks.browse(); } catch (const std::exception &e) {

        emit showError(tr("Failed to open the media folder."), e.what());
    }
}

void
SiC64MediaController::insertDisk(int drive, const QUrl &url, bool wp)
{
    try {

        const MediaFile file(url);
        auto &core = SiC64Controller::core();

        if (drive == 8) core.drive8.insert(file.path(), wp);
        if (drive == 9) core.drive9.insert(file.path(), wp);

        // The media of the virtual machine have their own menus
        if (!m_includedDisks.contains(url)) noteRecentlyInsertedDisk(url);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to insert disk."), e.what());
    }
}

void
SiC64MediaController::flash(const QUrl &url)
{
    try {

        const MediaFile file(url);
        auto &core = SiC64Controller::core();

        core.c64.flash(file.path());
        core.keyboard.autoType("run\n");

    } catch (const std::exception &e) {

        emit showError(tr("Failed to flash file."), e.what());
    }
}

void
SiC64MediaController::noteRecentlyInsertedDisk(const QUrl &url)
{
    static constexpr int maxRecentDisks = 10;

    auto str = MediaArchive::archiveUrl(url).toString();
    if (m_recentDisks.contains(str)) return;

    if (m_recentDisks.size() >= maxRecentDisks) m_recentDisks.removeLast();
    m_recentDisks.prepend(str);

    emit recentDisksChanged();
}

void
SiC64MediaController::newDisk(int drive, int fsFormat, const QString &name)
{
    try {

        auto fmt = FSFormat(fsFormat);
        auto n = name.toStdString();
        auto &core = SiC64Controller::core();

        if (drive == 8) core.drive8.insertBlankDisk(fmt, n);
        if (drive == 9) core.drive9.insertBlankDisk(fmt, n);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to create disk."), e.what());
    }
}

bool
SiC64MediaController::hasModifiedDisk(int drive) const
{
    auto &core = SiC64Controller::core();

    return drive == 8 ?
        core.drive8.getInfo().hasModifiedDisk :
        core.drive9.getInfo().hasModifiedDisk;
}

void
SiC64MediaController::exportDisk(int drive, const QUrl &url)
{
    try {

        auto path = fs::u8path(url.toLocalFile().toUtf8().constData());
        auto &core = SiC64Controller::core();
        int slot = drive == 8 ? 0 : 1;

        if (drive == 8) core.drive8.save(path);
        if (drive == 9) core.drive9.save(path);

        core.putAsync(Cmd::DSK_UNMODIFIED, slot);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to export disk."), e.what());
    }
}

void
SiC64MediaController::exportDiskFolder(int drive, const QUrl &url)
{
    try {

        auto path = fs::u8path(url.toLocalFile().toUtf8().constData());
        auto &core = SiC64Controller::core();
        int slot = drive == 8 ? 0 : 1;

        if (drive == 8) core.drive8.saveFiles(path);
        if (drive == 9) core.drive9.saveFiles(path);

        core.putAsync(Cmd::DSK_UNMODIFIED, slot);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to export disk."), e.what());
    }
}

void
SiC64MediaController::ejectDisk(int drive)
{
    try {

        auto &core = SiC64Controller::core();

        if (drive == 8) core.drive8.ejectDisk();
        if (drive == 9) core.drive9.ejectDisk();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to eject disk."), e.what());
    }
}

void
SiC64MediaController::toggleWriteProtection(int drive)
{
    int slot = drive == 8 ? 0 : 1;
    SiC64Controller::core().putAsync(Cmd::DSK_TOGGLE_WP, slot);
}

void
SiC64MediaController::toggleUnsavedState(int drive)
{
    // Unlike DSK_TOGGLE_WP, the core has no single "toggle" command for the
    // modification flag -- DSK_MODIFIED and DSK_UNMODIFIED set it explicitly
    // in either direction -- so the toggle happens here, from the current
    // state.
    int slot = drive == 8 ? 0 : 1;
    bool modified = drive == 8 ? drive8Modified() : drive9Modified();
    SiC64Controller::core().putAsync(modified ? Cmd::DSK_UNMODIFIED : Cmd::DSK_MODIFIED, slot);
}

void
SiC64MediaController::toggleDrivePower(int drive)
{
    if (drive == 8) {
        parent->getConfigController()->setDrive8PowerSwitch(!parent->getConfigController()->drive8PowerSwitch());
    } else {
        parent->getConfigController()->setDrive9PowerSwitch(!parent->getConfigController()->drive9PowerSwitch());
    }
}

bool SiC64MediaController::drive8HasDisk() const { return SiC64Controller::core().drive8.getInfo().hasDisk; }
bool SiC64MediaController::drive9HasDisk() const { return SiC64Controller::core().drive9.getInfo().hasDisk; }
bool SiC64MediaController::drive8WriteProtected() const { return SiC64Controller::core().drive8.getInfo().hasProtectedDisk; }
bool SiC64MediaController::drive9WriteProtected() const { return SiC64Controller::core().drive9.getInfo().hasProtectedDisk; }
bool SiC64MediaController::drive8Modified() const { return SiC64Controller::core().drive8.getInfo().hasModifiedDisk; }
bool SiC64MediaController::drive9Modified() const { return SiC64Controller::core().drive9.getInfo().hasModifiedDisk; }
bool SiC64MediaController::drive8PoweredOn() const { return SiC64Controller::core().get(vc64::Opt::DRV_POWER_SWITCH, 0); }
bool SiC64MediaController::drive9PoweredOn() const { return SiC64Controller::core().get(vc64::Opt::DRV_POWER_SWITCH, 1); }

void
SiC64MediaController::insertTape(const QUrl &url)
{
    try {

        const MediaFile file(url);
        SiC64Controller::core().datasette.insertTape(file.path());

        if (!m_includedTapes.contains(url)) noteRecentlyInsertedTape(url);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to insert tape."), e.what());
    }
}

void
SiC64MediaController::noteRecentlyInsertedTape(const QUrl &url)
{
    static constexpr int maxRecentTapes = 10;

    auto str = MediaArchive::archiveUrl(url).toString();
    if (m_recentTapes.contains(str)) return;

    if (m_recentTapes.size() >= maxRecentTapes) m_recentTapes.removeLast();
    m_recentTapes.prepend(str);

    emit recentTapesChanged();
}

void
SiC64MediaController::ejectTape()
{
    try {

        SiC64Controller::core().datasette.ejectTape();

    } catch (const std::exception &e) {

        emit showError(tr("Failed to eject tape."), e.what());
    }
}

void
SiC64MediaController::exportTape(const QUrl &url)
{
    try {

        auto path = fs::u8path(url.toLocalFile().toUtf8().constData());
        SiC64Controller::core().datasette.exportTape(path);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to export tape."), e.what());
    }
}

void
SiC64MediaController::rewindTape()
{
    SiC64Controller::core().putAsync(Cmd::DATASETTE_REWIND);
}

void
SiC64MediaController::playOrStopTape()
{
    SiC64Controller::core().putAsync(SiC64Controller::core().datasette.getInfo().playKey ? Cmd::DATASETTE_STOP : Cmd::DATASETTE_PLAY);
}

bool SiC64MediaController::tapeInserted() const { return SiC64Controller::core().datasette.getInfo().hasTape; }
bool SiC64MediaController::tapePlaying() const { return SiC64Controller::core().datasette.getInfo().playKey; }

void
SiC64MediaController::attachCartridge(const QUrl &url)
{
    try {

        const MediaFile file(url);
        SiC64Controller::core().expansionPort.attachCartridge(file.path());

        if (!m_includedCartridges.contains(url)) noteRecentlyAttachedCartridge(url);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to attach cartridge."), e.what());
    }
}

void
SiC64MediaController::noteRecentlyAttachedCartridge(const QUrl &url)
{
    static constexpr int maxRecentCartridges = 10;

    auto str = MediaArchive::archiveUrl(url).toString();
    if (m_recentCartridges.contains(str)) return;

    if (m_recentCartridges.size() >= maxRecentCartridges) m_recentCartridges.removeLast();
    m_recentCartridges.prepend(str);

    emit recentCartridgesChanged();
}

void
SiC64MediaController::detachCartridge()
{
    SiC64Controller::core().expansionPort.detachCartridge();
    SiC64Controller::core().hardResetAsync();
}

void
SiC64MediaController::attachReu(int capacity)
{
    try {

        SiC64Controller::core().expansionPort.attachReu(capacity);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to attach REU."), e.what());
    }
}

void
SiC64MediaController::attachGeoRam(int capacity)
{
    try {

        SiC64Controller::core().expansionPort.attachGeoRam(capacity);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to attach GeoRAM."), e.what());
    }
}

void
SiC64MediaController::attachIsepic()
{
    SiC64Controller::core().expansionPort.attachIsepicCartridge();
}

void
SiC64MediaController::exportCartridge(const QUrl &url)
{
    try {

        auto path = fs::u8path(url.toLocalFile().toUtf8().constData());
        SiC64Controller::core().expansionPort.exportCRT(path);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to export cartridge."), e.what());
    }
}

void
SiC64MediaController::pressCartridgeButton(int nr)
{
    SiC64Controller::core().putAsync(Cmd::CRT_BUTTON_PRESS, nr);

    QTimer::singleShot(500, this, [nr]() {
        SiC64Controller::core().putAsync(Cmd::CRT_BUTTON_RELEASE, nr);
    });
}

void
SiC64MediaController::setCartridgeSwitch(int pos)
{
    auto &core = SiC64Controller::core();

    if (pos < 0) core.putAsync(Cmd::CRT_SWITCH_LEFT);
    else if (pos > 0) core.putAsync(Cmd::CRT_SWITCH_RIGHT);
    else core.putAsync(Cmd::CRT_SWITCH_NEUTRAL);

    // No message is emitted for switch changes (unlike CRT_ATTACHED), so
    // the menu's checkmark needs an explicit nudge to refresh.
    emit driveStateChanged();
}

bool SiC64MediaController::cartridgeAttached() const { return SiC64Controller::core().expansionPort.getCartridgeTraits().type != vc64::CartridgeType::NONE; }
bool SiC64MediaController::cartridgeIsReu() const { return SiC64Controller::core().expansionPort.getCartridgeTraits().type == vc64::CartridgeType::REU; }
bool SiC64MediaController::cartridgeIsGeoRam() const { return SiC64Controller::core().expansionPort.getCartridgeTraits().type == vc64::CartridgeType::GEO_RAM; }
bool SiC64MediaController::cartridgeIsIsepic() const { return SiC64Controller::core().expansionPort.getCartridgeTraits().type == vc64::CartridgeType::ISEPIC; }
int SiC64MediaController::cartridgeMemory() const { return (int)(SiC64Controller::core().expansionPort.getCartridgeTraits().memory / 1024); }
int SiC64MediaController::cartridgeButtons() const { return (int)SiC64Controller::core().expansionPort.getCartridgeTraits().buttons; }
int SiC64MediaController::cartridgeSwitches() const { return (int)SiC64Controller::core().expansionPort.getCartridgeTraits().switches; }
int SiC64MediaController::cartridgeSwitchPos() const { return (int)SiC64Controller::core().expansionPort.getInfo().switchPos; }

void
SiC64MediaController::clearRecentlyInsertedDisks()
{
    m_recentDisks.clear();
    emit recentDisksChanged();
}

void
SiC64MediaController::clearRecentlyInsertedTapes()
{
    m_recentTapes.clear();
    emit recentTapesChanged();
}

void
SiC64MediaController::clearRecentlyAttachedCartridges()
{
    m_recentCartridges.clear();
    emit recentCartridgesChanged();
}
