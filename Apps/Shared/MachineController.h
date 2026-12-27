// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Controller.h"
#include "RVMFile.h"
#include <QUrl>
#include <filesystem>
#include <optional>

/* Base class of the controllers that run a virtual machine (SiC64Controller,
 * SiAmController, Si2600Controller).
 *
 * It takes care of the RVM the machine is stored in: saving the workspace,
 * saving and restoring snapshots, "Save As", and hibernating. The class doesn't
 * know the emulator core. It reaches it by the functions starting with "core",
 * which the derived classes provide.
 */
class MachineController : public Controller {

    Q_OBJECT

protected:

    // Location of an RVM and a copy of its manifest
    struct RVM {

        std::filesystem::path path;
        retro::vault::Manifest manifest;
    };

    /* The RVM this machine is stored in. The core owns the RVM. The copy is
     * taken when the RVM is opened (see parseArguments in the derived classes)
     * and renewed whenever the core reports a change (see refreshRVM).
     */
    std::optional<RVM> rvm;

private:

    /* Saves that the emulator thread carries out. A flag is set while one is
     * under way. A workspace save (see saveWorkspaceAsync), a "Save As" (see
     * saveAsAsync), and a hibernation (see hibernate) end with the HIBERNATED
     * message (see hibernateDidFinish), a snapshot save with SNAPSHOT_SAVED
     * (see snapshotDidSave). A hibernation that adds a snapshot sets
     * m_savingSnapshot, too.
     */
    bool m_savingWorkspace = false;
    bool m_savingAs = false;
    bool m_savingSnapshot = false;
    bool m_hibernating = false;


    //
    // Methods
    //

public:

    using Controller::Controller;


    //
    // Querying the RVM
    //

public:

    // Indicates whether the machine is stored in an RVM
    Q_PROPERTY(bool hasRVM READ hasRVM NOTIFY rvmChanged)

    // Indicates that nothing can be saved into the RVM. Also true without an RVM
    Q_PROPERTY(bool readOnly READ getReadOnly NOTIFY rvmChanged)

    Q_PROPERTY(QString uuid READ getUUID NOTIFY rvmChanged)
    Q_PROPERTY(QString name READ getName NOTIFY rvmChanged)

    bool hasRVM() const { return rvm.has_value(); }
    bool getReadOnly() const { return !rvm || rvm->manifest.isReadOnly(); }
    QString getUUID() const;
    QString getName() const;

    // Returns the location of the machine (empty if there is none)
    std::filesystem::path getRVMPath() const { return rvm ? rvm->path : std::filesystem::path(); }


    //
    // Saving the machine
    //

public:

    // Indicates whether the emulator thread is saving
    bool busy() const override { return m_savingWorkspace || m_savingAs || m_savingSnapshot || m_hibernating; }

    /* Ask the emulator thread to save the workspace or a snapshot. The
     * functions return at once; busy() is true until the core reports the
     * result (see hibernateDidFinish, snapshotDidSave). They return false if
     * nothing was started.
     *
     * saveAsAsync() stores the machine in a new RVM and continues with it.
     * The snapshots and screenshots are taken along.
     *
     * saveSnapshotAsync() deletes the oldest snapshots if the storage is full
     * and the preferences say so. Otherwise it emits snapshotLimitReached(),
     * so the user can decide, and starts nothing.
     */
    Q_INVOKABLE bool saveWorkspaceAsync();
    Q_INVOKABLE bool saveAsAsync(const QUrl &url);
    Q_INVOKABLE bool saveSnapshotAsync();

    // Proposes a location for saveAsAsync()
    Q_INVOKABLE QUrl saveAsUrl() const;

    /* Saves a snapshot and/or the workspace before the window closes. Returns at
     * once; hibernated() says when it is over.
     */
    Q_INVOKABLE void hibernate(bool hibernateSnapshot, bool hibernateWorkspace);


    //
    // Managing snapshots
    //

public:

    // Restores the latest snapshot
    Q_INVOKABLE void revertSnapshot();

    // Shows the snapshot folder in the file browser
    Q_INVOKABLE void browseSnapshots();

    // Indicates whether the snapshot storage has reached its limit
    Q_INVOKABLE bool isSnapshotStorageFull() const;

    // Deletes the oldest snapshots until 'count' are left
    Q_INVOKABLE void shrinkSnapshotStorage(int count);


    //
    // Processing messages (called by the derived classes)
    //

protected:

    // Called when the emulator thread reports the result of a snapshot save
    void snapshotDidSave(std::exception_ptr exception);

    /* Called when the emulator thread reports that it has hibernated. This
     * ends every save into the RVM (see hibernate, saveWorkspaceAsync,
     * saveAsAsync). A failing save is reported by this message only.
     */
    void hibernateDidFinish(std::exception_ptr exception);

    // Renews the copy of the RVM's details (see rvm)
    void refreshRVM();

    // Hands the snapshot capacity from the preferences to the core
    void applySnapshotLimit();


    //
    // Accessing the core (provided by the derived classes)
    //

protected:

    // Returns the RVM the core works with
    virtual std::optional<RVM> coreRVM() const = 0;

    // Start a save on the emulator thread
    virtual void coreSaveWorkspace() = 0;
    virtual void coreSaveAs(const std::filesystem::path &path) = 0;
    virtual void coreHibernate(bool workspace, bool snapshot) = 0;
    virtual void coreSaveSnapshot() = 0;

    // Manage the snapshots of the RVM. SNAPSHOT_RESTORED reports the end of a load
    virtual void coreLoadSnapshot(const utl::UUID &uuid) = 0;
    virtual void coreRemoveSnapshot(const utl::UUID &uuid) = 0;
    virtual void coreSetSnapshotLimit(int count) = 0;

    // The name "Save As" proposes for a machine that has none
    virtual QString defaultName() const { return { }; }

private:

    // Proposes a location for "Save As". A read-only machine may reside in a
    // temporary folder, so the user's documents folder is proposed instead.
    static QUrl proposeSaveAsUrl(const std::filesystem::path &rvm, const QString &name, bool readOnly);

    /* Converts the location the user has chosen for "Save As" to a path. The
     * core refuses to replace an existing item. The file dialog has asked the
     * user already, so the item is moved to the trash, unless it is the
     * machine itself ('rvm'). Throws an exception if that fails.
     */
    static std::filesystem::path prepareSaveAs(const QUrl &url, const std::filesystem::path &rvm);


    //
    // Signals
    //

signals:

    // The RVM or its manifest has changed
    void rvmChanged();

    // Emitted when hibernate() is done, however it went
    void hibernated();

    // Emitted when the user has to be asked before the oldest snapshot goes
    void snapshotLimitReached();
};
