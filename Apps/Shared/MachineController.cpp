// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "MachineController.h"
#include "Logger.h"
#include <QDesktopServices>
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <stdexcept>

namespace fs = std::filesystem;
using retro::vault::RVMFile;

QString
MachineController::getUUID() const
{
    return rvm ? QString::fromStdString(rvm->manifest.uuid.toString()) : "";
}

QString
MachineController::getName() const
{
    return rvm ? QString::fromStdString(rvm->manifest.name) : "";
}

void
MachineController::refreshRVM()
{
    if (auto info = coreRVM()) rvm = std::move(info);
    emit rvmChanged();
}

void
MachineController::applySnapshotLimit()
{
    coreSetSnapshotLimit(std::max(1, preferences().getMaxSnapshots()));
}

bool
MachineController::saveWorkspaceAsync()
{
    if (busy()) return false;

    try {

        m_savingWorkspace = true;
        setStatus(tr("Saving workspace..."));
        emit busyChanged();

        /* The core replaces the workspace and updates the manifest itself.
         * Success and failure are reported by HIBERNATED (see
         * hibernateDidFinish).
         */
        coreSaveWorkspace();
        return true;

    } catch (const std::exception &e) {

        m_savingWorkspace = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the workspace."), e.what());
        return false;
    }
}

bool
MachineController::saveAsAsync(const QUrl &url)
{
    if (busy()) return false;

    try {

        const auto path = prepareSaveAs(url, getRVMPath());

        m_savingAs = true;
        setStatus(tr("Saving virtual machine..."));
        emit busyChanged();

        /* The core creates the new RVM and switches to it, which it reports by
         * RVM_CHANGED. Success and failure are reported by HIBERNATED (see
         * hibernateDidFinish).
         */
        coreSaveAs(path);
        return true;

    } catch (const std::exception &e) {

        m_savingAs = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the virtual machine."), e.what());
        return false;
    }
}

QUrl
MachineController::saveAsUrl() const
{
    const auto name = getName();
    return proposeSaveAsUrl(getRVMPath(), name.isEmpty() ? defaultName() : name, getReadOnly());
}

bool
MachineController::saveSnapshotAsync()
{
    if (busy()) return false;

    // The core makes room itself. Ask the user first if the preferences say so
    if (isSnapshotStorageFull() && !preferences().getAutoDeleteSnapshots()) {

        emit snapshotLimitReached();
        return false;
    }

    try {

        m_savingSnapshot = true;
        setStatus(tr("Saving snapshot..."));
        emit busyChanged();

        // The core adds the snapshot to the manifest itself
        applySnapshotLimit();
        coreSaveSnapshot();
        return true;

    } catch (const std::exception &e) {

        m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the snapshot."), e.what());
        return false;
    }
}

void
MachineController::snapshotDidSave(std::exception_ptr exception)
{
    // The core reports every snapshot saved into the RVM (e.g., from RetroShell); only ours counts
    if (!m_savingSnapshot) return;

    m_savingSnapshot = false;
    if (!m_hibernating) setStatus({});
    emit busyChanged();

    if (exception) {

        emit showError(tr("Failed to save the snapshot."), errorText(exception));
        return;
    }

    // The core has told the Hub already
    refreshRVM();
}

void
MachineController::hibernate(bool hibernateSnapshot, bool hibernateWorkspace)
{
    /* The emulator thread reports the snapshot as soon as it is saved (see
     * snapshotDidSave) and the whole at the end (see hibernateDidFinish).
     * hibernated() is emitted when that has been dealt with, however it went,
     * and at once if there is nothing to do. A full snapshot storage loses its
     * oldest snapshot without asking, as this runs on quit, where a dialog would
     * have nowhere to go.
     */
    if (busy() || (!hibernateSnapshot && !hibernateWorkspace)) {

        emit hibernated();
        return;
    }

    try {

        m_hibernating = true;
        setStatus(tr("Hibernating..."));
        m_savingSnapshot = hibernateSnapshot;
        emit busyChanged();

        applySnapshotLimit();
        coreHibernate(hibernateWorkspace, hibernateSnapshot);

    } catch (const std::exception &e) {

        m_hibernating = m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();

        emit showError(tr("Failed to hibernate."), e.what());
        emit hibernated();
    }
}

void
MachineController::hibernateDidFinish(std::exception_ptr exception)
{
    if (!m_hibernating) {

        // A workspace save has ended (see saveWorkspaceAsync). The core has told the Hub already.
        if (m_savingWorkspace) {

            m_savingWorkspace = false;
            setStatus({});
            emit busyChanged();
            if (exception) emit showError(tr("Failed to save the workspace."), errorText(exception));
        }

        // The same for "Save As" (see saveAsAsync)
        if (m_savingAs) {

            m_savingAs = false;
            setStatus({});
            emit busyChanged();

            if (exception) {
                emit showError(tr("Failed to save the virtual machine."), errorText(exception));
            } else {
                emit showNotification(tr("Virtual machine saved"), tr("You are working with \"%1\" now.").arg(getName()));
            }
        }
        return;
    }

    // A snapshot that was not reached because of an error is still marked
    m_hibernating = m_savingSnapshot = false;
    setStatus({});
    emit busyChanged();

    if (exception) emit showError(tr("Failed to hibernate."), errorText(exception));

    emit hibernated();
}

void
MachineController::revertSnapshot()
{
    qCDebug(siLog) << "Reverting to latest snapshot...";

    /* "Latest" deliberately spans both pools: lookupLatestSnapshot() weighs
     * the newest auto snapshot against the newest user one and hands back
     * whichever is more recent. Reverting means going back to the last state
     * that was captured, not the last one the user captured by hand.
     */
    auto *info = rvm ? rvm->manifest.lookupLatestSnapshot() : nullptr;

    if (!info) {

        emit showError(tr("Failed to load the snapshot."), tr("This virtual machine has no snapshots yet."));
        return;
    }

    /* The core looks the snapshot up in the RVM. The outcome is reported with a
     * SNAPSHOT_RESTORED message.
     */
    try {

        coreLoadSnapshot(info->uuid);

    } catch (const std::exception &e) {

        emit showError(tr("Failed to load the snapshot."), e.what());
    }
}

bool
MachineController::isSnapshotStorageFull() const
{
    return rvm && rvm->manifest.numSnapshots() >= preferences().getMaxSnapshots();
}

void
MachineController::shrinkSnapshotStorage(int count)
{
    // Delete the oldest snapshots (the list is ordered newest first)
    try {

        while (rvm && rvm->manifest.numSnapshots() > count) {

            auto *oldest = rvm->manifest.lookupSnapshot(rvm->manifest.numSnapshots() - 1);
            if (!oldest) break;

            coreRemoveSnapshot(oldest->uuid);
            refreshRVM();
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to delete a snapshot."), e.what());
    }
}

void
MachineController::browseSnapshots()
{
    try {

        if (!rvm) throw utl::IOError(utl::IOError::DIR_NOT_FOUND, "snapshots");
        const auto folder = rvm->path / RVMFile::snapshotDir;
        fs::create_directories(folder);

        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdWString(folder.wstring())))) {
            emit showError(tr("Failed to open the snapshot folder."), QString::fromStdString(folder.string()));
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to open the snapshot folder."), e.what());
    }
}

QUrl
MachineController::proposeSaveAsUrl(const std::filesystem::path &rvm, const QString &name, bool readOnly)
{
    const auto folder = readOnly || rvm.empty() ?
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) :
        QString::fromStdU16String(rvm.parent_path().u16string());

    // Machine names may contain characters that file names must not
    auto file = name.isEmpty() ? QString("Virtual Machine") : name;
    file.replace(QRegularExpression(R"([/\\:*?"<>|])"), "-");

    return QUrl::fromLocalFile(folder + "/" + file + ".rvm");
}

std::filesystem::path
MachineController::prepareSaveAs(const QUrl &url, const std::filesystem::path &rvm)
{
    if (!url.isLocalFile()) throw std::runtime_error("Not a local file: " + url.toString().toStdString());

    const auto path = fs::path(url.toLocalFile().toStdU16String());
    std::error_code ec;

    // Only replace what the user was asked about. The core adds a missing suffix.
    if (path.extension() == ".rvm" && fs::exists(path, ec) && !fs::equivalent(path, rvm, ec)) {

        QFile item(url.toLocalFile());
        if (!item.moveToTrash()) {
            throw std::runtime_error("The existing virtual machine could not be moved to the trash. " +
                                     item.errorString().toStdString());
        }
    }
    return path;
}
