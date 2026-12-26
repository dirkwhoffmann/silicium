// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "AppController.h"
#include "HubControllerTypes.h"
#include "HubSidebarController.h"
#include "MetricsClient.h"
#include "MetricsHistory.h"
#include <QtQml>
#include <QQuickWindow>
#include <QJsonValue>

class QProcess;

class HubController : public Controller {

    Q_OBJECT

    // Subcontroller
    HubSidebarController m_sidebarController;

    // Quick references
    VirtualMachineLibrary &library = Silicium::instance().getLibrary();

    // Resource path to all pre-installed virtual machines
    std::filesystem::path m_showcases;

    // The running emulator processes and their reported states
    std::vector<VMProcess> m_processes;

    // Receives live data from the emulator of the selected machine
    MetricsClient m_metricsClient;
    const QProcess *m_metricsSource = nullptr;

    // The recent history of this data
    MetricsHistory m_metricsHistory;

    // The currently selected virtual machine and snapshot
    UUID m_vUUID;
    UUID m_sUUID;

    // Properties of the currently selected virtual machine and snapshot
    QVariantMap m_vInfo;
    QVariantMap m_sInfo;

    // The currently displayed panel
    QString m_panel = "splash";
    QString m_overlay = "";

    // Indicates whether live data is needed (true while the dashboard is visible)
    bool m_liveData = false;


    //
    // Initializing
    //

  public:

    static HubController &instance();

  private:

    HubController();
    ~HubController();

    void setupShowcases();
    void setupUserVMs();


    //
    // Accessing subcomponents
    //

  public:

    // Returns the sidebar controller
    Q_PROPERTY(HubSidebarController *sidebarController READ sidebarController CONSTANT)

    // Returns the current state of a tracked virtual machine
    VMState lookupState(UUID uuid) const;

  private:

    HubSidebarController *sidebarController() { return &m_sidebarController; }

    // Returns the tracked emulator process for a running machine
    const VMProcess *findProcess(UUID uuid) const;
    VMProcess *findProcess(const QProcess *process);

    // Shows an error if an emulator has crashed or ended with an error code
    void reportFailure(QProcess *process, int exitCode, bool crashed);


    //
    // Methods from Controller
    //

  public:

    Q_INVOKABLE void start() override;
    Q_INVOKABLE void stop() override;


    //
    // Managing panels
    //

  public:

    Q_PROPERTY(QString panel READ getPanel WRITE setPanel NOTIFY panelChanged)
    Q_PROPERTY(QString overlay READ getOverlay WRITE setOverlay NOTIFY overlayChanged)
    Q_PROPERTY(bool liveData READ getLiveData WRITE setLiveData NOTIFY liveDataChanged)
    Q_PROPERTY(MetricsHistory *metricsHistory READ metricsHistory CONSTANT)

  private:

    QString getPanel() const { return m_panel; }
    void setPanel(const QString &value);

    QString getOverlay() const { return m_overlay; }
    void setOverlay(const QString &value);

    bool getLiveData() const { return m_liveData; }
    void setLiveData(bool value);

    MetricsHistory *metricsHistory() { return &m_metricsHistory; }


    //
    // Querying meta data
    //

  public:

    // Returns the number of (open) virtual machines
    Q_PROPERTY(int vCount READ vCount NOTIFY libraryChanged)
    Q_PROPERTY(int numOpen READ numOpen NOTIFY openChanged)

    // Returns the UUID of the current selection (matches either m_vUUID or m_sUUID)
    Q_PROPERTY(QString selected READ selected WRITE setSelected NOTIFY selectionChanged)

    // Indicates whether a virtual machine, a snapshot, or any of them is selected
    Q_PROPERTY(bool vSelected READ vSelected NOTIFY selectionChanged)
    Q_PROPERTY(bool sSelected READ sSelected NOTIFY selectionChanged)

    // Indicates whether an item with a certain UUID is selected
    Q_INVOKABLE bool vIsSelected(const QString &uuid) const;
    Q_INVOKABLE bool sIsSelected(const QString &uuid) const;

    // Returns meta-information about the selected machine
    Q_PROPERTY(QVariantMap vInfo READ vInfo NOTIFY selectionChanged)
    Q_PROPERTY(int sCount READ sCount NOTIFY selectionChanged)

    // Returns meta-information about the selected snapshot
    Q_PROPERTY(QVariantMap sInfo READ sInfo NOTIFY selectionChanged)

    // Returns the run state of the selected machine
    Q_PROPERTY(QString vState READ vState NOTIFY stateChanged)

    // Indicates whether the selected machine has an open emulator window
    Q_PROPERTY(bool isOpen READ isOpen NOTIFY openChanged)

    // Returns the manifest of the selected virtual machine
    Manifest *getManifest();

    // Selects a virtual machine
    Q_INVOKABLE void select(const QString &quuid) { setSelected(quuid); }

    // Checks if the selected virtual machine still exists
    Q_INVOKABLE void validateSelection();

  private:

    QString selected() const;
    void setSelected(const QString &quuid);
    void select(UUID uuid);

    int vCount() const;
    int numOpen() const { return (int)m_processes.size(); }

    bool vSelected() const { return !m_vUUID.isZero() && m_sUUID.isZero(); }
    bool sSelected() const { return !m_sUUID.isZero(); }

    QVariantMap vInfo() const { return m_vInfo; }

    int sCount() const;
    QVariantMap sInfo() const { return m_sInfo; }

    QString vState() const;

    bool isOpen(UUID uuid) const { return findProcess(uuid) != nullptr; }
    bool isOpen() const { return isOpen(m_vUUID); }

    // Returns a vector with all open virtual machines
    std::vector<UUID> openVMs() const;


    //
    // Managing virtual machines
    //

  public:

    // Adds a virtual machine to the library
    Q_INVOKABLE QString addVM(const QUrl &url);

    // Opens the machine stored at the given location, adding it if it is new
    Q_INVOKABLE void openVM(const QUrl &url);

    // Duplicates the virtual machine before adding
    Q_INVOKABLE QString cloneVM(const QString &quuid, const QUrl &cloneUrl);

    // Moves a virtual machine to another location on disk
    Q_INVOKABLE void moveVM(const QString &quuid, const QUrl &url);

    // Returns the folder a virtual machine is stored in
    Q_INVOKABLE QUrl folderOf(const QString &quuid) const;

    // Shows a virtual machine in the Finder (or the platform's file manager)
    Q_INVOKABLE void showInFinder(const QString &quuid);

    // Copies the location of a virtual machine to the clipboard
    Q_INVOKABLE void copyPath(const QString &quuid);

    // Renames a virtual machine or a snapshot
    Q_INVOKABLE void renameVM(const QString &quuid, const QString &name);

    /* Checks whether a virtual machine is stored in Silicium's own folder (see
     * MachineFactory::defaultFolder()). The user has not chosen this place and
     * hardly knows it, so the file has to go when the machine is removed.
     */
    Q_INVOKABLE bool ownsVM(const QString &quuid) const;

    // Counts the machines resetLibrary() would remove
    Q_INVOKABLE int numRemovedByReset(const QString &quuid) const;

    // Counts the machines resetLibrary() would also move to the trash
    Q_INVOKABLE int numTrashedByReset(const QString &quuid) const;

    /* Removes a virtual machine or a snapshot. A machine in Silicium's own
     * folder is moved to the trash. All others remain on disk.
     */
    Q_INVOKABLE bool removeVM(const QString &quuid);

    // Removes all custom virtual machines of a sidebar section (see removeVM)
    Q_INVOKABLE bool resetLibrary(const QString &quuid);

    /* Opens a virtual machine based on the current selection.
     *
     * Case 1: A virtual machine is selected
     *
     * - If the machine is already running, its window is brought to the front.
     * - Otherwise, a new machine is launched and booted from scratch.
     *
     * Case 2: A snapshot is selected
     *
     * - If the corresponding machine is already running, its window is brought to
     *   the front and the snapshot is restored.
     * - Otherwise, a new machine is launched with the machine initialized from
     *   the snapshot.
     */
    Q_INVOKABLE void open();
    Q_INVOKABLE void open(const QString &vQUUID, const QString &sQUUID = "");

    // Closes a window or all windows
    Q_INVOKABLE void closeWindow(const QString &uuid);
    Q_INVOKABLE void closeAll();

  private:

    void open(UUID vUUID, UUID sUUID);

    // Returns the custom virtual machines of a sidebar section
    std::vector<UUID> customVMs(const QString &section) const;

    // Checks whether a virtual machine is stored in Silicium's own folder
    static bool isOwned(const VirtualMachine &vm);

    // Removes an idle machine from the library, and from disk if it is owned
    bool removeIdleVM(UUID uuid);

    // Launches a new virtual machine in a new emulator window
    void launch(UUID vUUID, UUID sUUID);

    // Creates and wires up a QProcess for a new emulator instance
    QProcess *createProcess(UUID vUUID, UUID sUUID);

    // Cleans up after an emulator that has exited or could not be started
    void removeProcess(QProcess *process);

    // Assembles the emulator command line parameters
    static QStringList buildArguments(const QString &rvmPath, const Manifest &manifest, UUID sUUID);

    // Processes a JSON-RPC packet received from an emulator process
    void processRpcPacket(QProcess *process, const QJsonObject &rpc);

    /* Follows an emulator that has switched to another RVM ("Save As", or a
     * machine loaded in RetroShell). The RVM is added to the library if it is
     * new, and the process is linked to it from now on.
     */
    void followRVM(VMProcess &proc, const std::filesystem::path &path, bool savedAs);

    // Sends a "prefsChanged" RPC notification to all running emulator processes
    void broadcastPrefsChange(const QString &group);

    // Sends a fire-and-forget JSON-RPC notification to all running emulator processes
    void broadcastRpc(const QString &method, const QJsonValue &params = QJsonValue());

    // Sends a fire-and-forget JSON-RPC notification to a single process
    void sendRpc(QProcess *process, const QString &method, const QJsonValue &params = QJsonValue());

    // Tells an emulator instance that its RVM is outdated
    void notifyRVMChanged(UUID vUUID);

    // Connects the metrics client to the emulator of the selected machine
    void updateMetricsClient();

    // Shuts down a launched machine
    void shutdown(UUID uuid);


    //
    // Persisting data
    //

    // Persists the current sidebar model and emits the libraryChanged signal
    void commitLibrary();

  private:

    // Loads the virtual machine path list from the QSettings
    QStringList readVmList() const;

    // Save the virtual machine path list in the QSettings
    void writeVmList();


    //
    // Signals
    //

  signals:

    void panelChanged();
    void overlayChanged();
    void liveDataChanged();
    void selectionChanged();
    void stateChanged();
    void libraryChanged();
    void openChanged();
    void ambiguousUUID(const QUrl &url);
    void snapshotSaved(const QString &vUUID, const QString &sUUID);

    // The selection has moved to the machine an emulator has switched to
    void rvmFollowed(const QString &vUUID);
};
