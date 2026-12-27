// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Assets.h"
#include "HubController.h"
#include "AppController.h"
#include "Backends.h"
#include "Logger.h"
#include "MachineFactory.h"
#include "Images/ImageError.h"

// #include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QFileInfo>
#include <QProcess>
#include <csignal>

using retro::vault::ImageError;
using retro::vault::PlatformEnum;

namespace fs = std::filesystem;

static QString
emulatorExecutable(Platform platform)
{
    auto &prefs = Preferences::instance();

    switch (platform) {

        case Platform::AMIGA:       return prefs.getAmigaExecutable();
        case Platform::ATARI2600:   return prefs.getAtariExecutable();
        default:                    return prefs.getC64Executable();
    }
}

static QString
emulatorParameters(Platform platform)
{
    auto &prefs = Preferences::instance();

    switch (platform) {

        case Platform::AMIGA:       return prefs.getAmigaParameters();
        case Platform::ATARI2600:   return prefs.getAtariParameters();
        default:                    return prefs.getC64Parameters();
    }
}

HubController &
HubController::instance()
{
    static HubController *inst = new HubController();
    return *inst;
}

HubController::HubController() : Controller()
{
    // Propagate preference changes to running emulator instances. Silicium and
    // the emulators share one settings file, so rather than shipping values we tell
    // each instance which group changed and let it re-read that group from
    // disk (see broadcastPrefsChange and Preferences::reloadGroup).
    auto &prefs = preferences();
    connect(&prefs, &Preferences::generalPrefsChanged,    this, [this] { broadcastPrefsChange("general"); });
    connect(&prefs, &Preferences::appearancePrefsChanged, this, [this] { broadcastPrefsChange("appearance"); });
    connect(&prefs, &Preferences::controlsPrefsChanged,   this, [this] { broadcastPrefsChange("controls"); });
    connect(&prefs, &Preferences::devicesPrefsChanged,    this, [this] { broadcastPrefsChange("devices"); });
    connect(&prefs, &Preferences::screenshotPrefsChanged, this, [this] { broadcastPrefsChange("screenshots"); });
    connect(&prefs, &Preferences::advancedPrefsChanged,   this, [this] { broadcastPrefsChange("advanced"); });
    connect(&prefs, &Preferences::emulatorPrefsChanged,   this, [this] { broadcastPrefsChange("emulators"); });
    connect(&prefs, &Preferences::miscPrefsChanged,       this, [this] { broadcastPrefsChange("misc"); });

    /* Rebuild the sidebar whenever the options that shape it change. The
     * general group carries vmSortMode and hideShowcases, both of which
     * HubSidebarModel::rebuild() reads; nothing else in the
     * group affects the sidebar, but rebuilding for those too costs a model
     * reset on a settings toggle and keeps this free of a second list to
     * maintain. Expansion state lives outside the model (see
     * HubSidebarModel::expanded) and survives the reset, as does the
     * selection.
     */
    connect(&prefs, &Preferences::generalPrefsChanged, this, [this] { m_sidebarController.rebuild(); });

    // Gather live data from the selected machine
    connect(this, &HubController::selectionChanged,     this, &HubController::updateMetricsClient);
    connect(this, &HubController::openChanged,          this, &HubController::updateMetricsClient);
    connect(this, &HubController::liveDataChanged,      this, &HubController::updateMetricsClient);
    connect(&m_metricsClient, &MetricsClient::portNeeded, this, [this](int proposal) {
        if (auto *proc = findProcess(m_metricsSource)) sendRpc(proc->process, "provideMetrics", proposal);
    });
    connect(&m_metricsClient, &MetricsClient::received, &m_metricsHistory, &MetricsHistory::add);
}

HubController::~HubController()
{

}

void
HubController::setupShowcases()
{
    m_showcases = std::filesystem::temp_directory_path() / "Showcases";

    /* Start from scratch. Assets::extract() overwrites but never deletes, so
     * wiping first is what keeps a showcase removed from the resources from
     * lingering in temp across runs.
     */
    std::filesystem::remove_all(m_showcases);

    Assets::extract(":/Showcases", m_showcases);

    // Register all showcases
    for (const auto &entry : std::filesystem::directory_iterator(m_showcases)) {

        if (entry.is_directory() && entry.path().extension() == RVMFile::suffix) {

            /* The showcases are unpacked from Qt resources, which carry no
             * extended attributes, so the package flag has to be reapplied
             * to each fresh extraction (see utl::setPackageBit).
             */
            utl::setPackageBit(entry.path());

            try {

                library.addVirtualMachine(entry.path());

            } catch (std::exception &e) {

                qCWarning(siLog) << "Failed to add VM " << entry.path().string();
                qCWarning(siLog) << e.what();
            }
        }
    }
}

void
HubController::setupUserVMs()
{
    auto list = readVmList();

    for (const QString &str : list) {

        auto url = QUrl::fromLocalFile(str);

        try {

            auto path = std::filesystem::path(url.toLocalFile().toStdString());
            library.addVirtualMachine(path);

        } catch (std::exception &e) {

            qCWarning(siLog) << "Failed to add VM " << url;
            qCWarning(siLog) << e.what();
        }
    }

    /* Add the machines in Silicium's own folder that are missing in the list.
     * Normally, there are none. The user hardly knows this folder and could not
     * get rid of them otherwise.
     */
    std::error_code ec;
    for (const auto &entry : fs::directory_iterator(fs::path(MachineFactory::defaultFolder().toStdU16String()), ec)) {

        const auto &path = entry.path();
        if (!RVMFile::about(path) || library.lookupVirtualMachine(path)) continue;

        try {

            library.addVirtualMachine(path);
            qCInfo(siLog).noquote() << "Added an unlisted VM:" << QString::fromStdU16String(path.u16string());

        } catch (const std::exception &e) {

            qCWarning(siLog).noquote() << "Failed to add VM" << QString::fromStdU16String(path.u16string());
            qCWarning(siLog) << e.what();
        }
    }
}

QString
HubController::vState() const
{
    return QString::fromUtf8(VMStateEnum::key(lookupState(m_vUUID)));
}

VMState
HubController::lookupState(UUID uuid) const
{
    if (auto *proc = findProcess(uuid)) return proc->state;

    return VMState::HIBERNATED;
}

const VMProcess *
HubController::findProcess(UUID uuid) const
{
    // A process has no UUID if its machine couldn't be added (see followRVM)
    if (!uuid) return nullptr;

    for (const auto &proc : m_processes) {
        if (proc.vUUID == uuid) return &proc;
    }

    return nullptr;
}

VMProcess *
HubController::findProcess(const QProcess *process)
{
    for (auto &proc : m_processes) {
        if (proc.process == process) return &proc;
    }

    return nullptr;
}

void
HubController::start() {
    LogTask task("Starting HubController...");

    try {

        // Initialize the VM library
        setupShowcases();
        setupUserVMs();

        // Update the sidebar model
        m_sidebarController.rebuild();

        // Persist all change
        commitLibrary();

    } catch (std::exception &e) {

        emit showError("Failed to start the hub controller.", e.what());
    }
}

void
HubController::stop()
{
    LogTask task("Stopping HubController...");
    writeVmList();

    /* Release the machines. It has to happen here rather than being left to
     * the process exit: instance() hands out a leaked 'new', so this object's
     * members are never destroyed. Strictly after writeVmList(), which reads
     * the library.
     *
     * Unconditional, unlike when a machine could be ZIP-backed: releasing one
     * then deleted the temp tree it had been unpacked into, which a running
     * emulator might still be working on. An RVM is now the folder itself, so
     * this drops in-memory state and touches nothing on disk.
     */
    library.clear();
}

void
HubController::setPanel(const QString &value)
{
    if (m_panel != value) {

        m_panel = value;
        emit panelChanged();
    }
}

void
HubController::setOverlay(const QString &value)
{
    if (m_overlay != value) {

        m_overlay = value;
        emit overlayChanged();
    }
}

void
HubController::setLiveData(bool value)
{
    if (m_liveData != value) {

        m_liveData = value;
        emit liveDataChanged();
    }
}

bool
HubController::vIsSelected(const QString &uuid) const
{
    return m_vInfo.value("uuid").toString() == uuid;
}

bool
HubController::sIsSelected(const QString &uuid) const
{
    return m_sInfo.value("uuid").toString() == uuid;
}

Manifest *
HubController::getManifest()
{
    if (auto *vm = library.lookupVirtualMachine(m_vUUID)) {
        return &vm->getManifest();
    }
    return nullptr;
}

void
HubController::validateSelection()
{
    if (m_vUUID && m_sUUID && !library.lookupSnapshot(m_sUUID)) {
        select(m_vUUID);
    } else if (m_vUUID && !library.lookupVirtualMachine(m_vUUID)) {
        select(UUID(0));
    }
}

QString
HubController::selected() const
{
    UUID uuid = m_sUUID ? m_sUUID : m_vUUID;
    return uuid ? QString::fromStdString(uuid.toString()) : QString("");
}

void
HubController::setSelected(const QString &value)
{
    // This is a Q_PROPERTY WRITE accessor, invoked directly by QML property
    // bindings -- an exception escaping here is exactly as fatal as one
    // escaping a signal handler. UUID::fromString() throws on a string that
    // contains something other than hex digits and dashes.
    try {

        select(UUID::fromString(value.toStdString()));

    } catch (const std::exception &e) {

        qCWarning(siLog).noquote() << "Failed to select" << value << ":" << e.what();
    }
}

void
HubController::select(UUID uuid)
{
    try {

    auto [vm, snap] = library.resolve(uuid);

    auto toPath = [](const std::filesystem::path &path) -> QString {
        return QString::fromStdString(path.string());
    };
    auto toUrl = [&toPath](const std::filesystem::path &path) -> QString {
        return "file://" + toPath(path);
    };

    m_vUUID = {};
    m_sUUID = {};
    m_vInfo.clear();
    m_sInfo.clear();

    if (vm) {

        //
        // Collect information about the selected machine
        //

        auto m = vm->getManifest();
        const auto *dateString = "yyyy-MM-dd hh:mm:ss";
        auto engine =
        m.isAmiga()     ? Assets::Icon::PoweredByVA :
        m.isAtari2600() ? Assets::Icon::PoweredByTiara : Assets::Icon::PoweredByVC;

        m_vUUID = m.uuid;

        m_vInfo["rvm"]       = toUrl(vm->getSourcePath());
        m_vInfo["rvmpath"]   = toPath(vm->getSourcePath());
        m_vInfo["version"]       = QString::fromStdString(m.version);
        m_vInfo["uuid"]          = QString::fromStdString(m.uuid.toString());
        m_vInfo["platform"]      = QString::fromUtf8(PlatformEnum::key(m.platform));
        m_vInfo["name"]          = QString::fromStdString(m.name);
        m_vInfo["engine"]        = Assets::getIconUrl(engine);
        m_vInfo["created"]       = QDateTime::fromSecsSinceEpoch(m.created).toString(dateString);
        m_vInfo["modified"]      = QDateTime::fromSecsSinceEpoch(m.modified).toString(dateString);
        m_vInfo["preinstalled"]  = m.isPreinstalled();
        m_vInfo["readonly"]      = vm->isReadOnly();
        m_vInfo["author"]        = QString::fromStdString(m.meta ? m.meta->author : "");
        m_vInfo["description"]   = QString::fromStdString(m.meta ? m.meta->description : "");

        QVariantList metaList;

        if (m.meta) {

            auto publish = [&](const char *key, const std::string &value) {

                if (value.empty()) return;

                QVariantMap item;
                item["key"]   = QString::fromUtf8(key);
                item["value"] = QString::fromStdString(value);
                metaList.append(item);
            };

            publish("Author", m.meta->author);
            publish("Description", m.meta->description);
        }

        m_vInfo["meta"] = metaList;

        if (const auto screenshot = vm->root() / RVMFile::workspaceDir / m.screenshot;
            !m.screenshot.empty() && std::filesystem::exists(screenshot)) {

            m_vInfo["screenshot"] = QString::fromStdString(m.screenshot.string());
            m_vInfo["screenshotUrl"] = toUrl(screenshot);
        }

        //
        // Collect information about the selected snapshot
        //

        if (snap) {

            m_sUUID = snap->uuid;

            m_sInfo["version"]       = QString::fromStdString(snap->version);
            m_sInfo["uuid"]          = QString::fromStdString(snap->uuid.toString());
            /* This used to be synthesized from the snapshot type ("Hibernation
             * State" / "User Snapshot"), which ignored the name the user can
             * set via renameSnapshot(). With one type there is nothing left to
             * synthesize, so show the real name and fall back to a generic
             * label while it is still unset (saveSnapshot does not assign one).
             */
            m_sInfo["name"]          = snap->name.empty() ?
                                       QString("Snapshot") :
                                       QString::fromStdString(snap->name);
            m_sInfo["platform"]      = QString::fromUtf8(PlatformEnum::key(snap->platform));
            m_sInfo["created"]       = QDateTime::fromSecsSinceEpoch(snap->created).toString(dateString);
            m_sInfo["modified"]      = QDateTime::fromSecsSinceEpoch(snap->modified).toString(dateString);

            if (const auto screenshot = vm->root() / RVMFile::snapshotDir / snap->screenshot;
                !snap->screenshot.empty() && std::filesystem::exists(screenshot)) {

                m_sInfo["screenshot"]    = QString::fromStdString(snap->screenshot.string());
                m_sInfo["screenshotUrl"] = toUrl(screenshot);
            }

            m_sInfo["binary"]        = QString::fromStdString(snap->binary.string());
        }
    }

    emit selectionChanged();
    emit stateChanged();

    } catch (std::exception &e) {

        emit showError("Failed to select virtual machine.", e.what());
    }
}

int
HubController::vCount() const
{
    return int(library.numVirtualMachines());
}

int
HubController::sCount() const
{
    if (auto *vm = library.lookupVirtualMachine(m_vUUID)) {
        return int(vm->getManifest().numSnapshots());
    }
    return 0;
}

std::vector<UUID>
HubController::openVMs() const
{
    std::vector<UUID> result;

    for (const auto &proc : m_processes) {
        result.push_back(proc.vUUID);
    }

    return result;
}

QString
HubController::addVM(const QUrl &url)
{
    try {

        auto path = std::filesystem::path(url.toLocalFile().toStdString());

        if (auto *vm = library.addVirtualMachine(path)) {

            // Rebuild the sidebar model
            m_sidebarController.rebuild();

            // Persist the change
            commitLibrary();

            return QString::fromStdString(vm->getManifest().uuid.toString());
        }

    } catch (const std::exception &e) {

        emit showError("Failed to Add Virtual Machine", e.what());
    }

    return QString::fromStdString(UUID().toString());
}

void
HubController::openVM(const QUrl &url)
{
    LogTask task("Opening a virtual machine by location...");

    const auto path = std::filesystem::path(url.toLocalFile().toStdString());

    /* A machine handed to us from outside -- by Finder, say -- may or may not
     * be one the library already holds, and addVM() refuses a path it knows
     * (VirtualMachineLibrary::addVirtualMachine throws VM_EXISTS). So look
     * first and register only what is genuinely new; adding blind would turn
     * reopening a known machine into an error about a duplicate.
     */
    QString quuid;

    if (const auto *vm = library.lookupVirtualMachine(path)) {

        quuid = QString::fromStdString(vm->getManifest().uuid.toString());

    } else {

        // addVM() reports its own failures and answers the null UUID
        quuid = addVM(url);
        if (!UUID::fromString(quuid.toStdString())) return;
    }

    select(quuid);
    open(quuid);
}

QString
HubController::cloneVM(const QString &quuid, const QUrl &cloneUrl)
{
    try {

        auto clonePath = std::filesystem::path(cloneUrl.toLocalFile().toStdString());
        auto uuid = UUID::fromString(quuid.toStdString());

        if (auto *vm = library.cloneVirtualMachine(uuid, clonePath)) {

            // Assign a unique name
            library.rename(*vm, clonePath.stem().string(), true);

            // Rebuild the sidebar model
            m_sidebarController.rebuild();

            // Persist the change
            commitLibrary();

            return QString::fromStdString(vm->getManifest().uuid.toString());
        }

    } catch (const std::exception &e) {

        emit showError("Failed to Clone Virtual Machine", e.what());
    }

    return QString::fromStdString(UUID().toString());
}

void
HubController::moveVM(const QString &quuid, const QUrl &url)
{
    namespace fs = std::filesystem;

    try {

        auto uuid = UUID::fromString(quuid.toStdString());
        auto *vm = library.lookupVirtualMachine(uuid);
        if (!vm) return;

        // Only proceed if the machine is idle
        if (isOpen(uuid)) throw ImageError(ImageError::VM_RUNNING);

        const auto source = vm->getSourcePath();
        auto target = fs::path(url.toLocalFile().toStdString());
        target.replace_extension(".rvm");

        std::error_code ec;
        if (fs::equivalent(source, target, ec)) return;
        if (fs::exists(target)) {
            throw std::runtime_error(target.filename().string() + " already exists in this folder.");
        }

        // Move the machine on disk. A plain rename fails across volumes, in
        // which case the machine is copied and the original removed.
        fs::rename(source, target, ec);
        if (ec) {

            fs::copy(source, target, fs::copy_options::recursive);
            fs::remove_all(source);
        }

        // Remember what is on screen
        const bool selected = m_vUUID == uuid;
        const bool expanded = m_sidebarController.m_sidebarModel.isExpanded(uuid);
        const auto *snap = selected ? vm->lookupSnapshot(m_sUUID) : nullptr;
        const auto binary = snap ? snap->binary : fs::path();

        // Re-add the machine from its new location, which changes its UUIDs
        library.removeVirtualMachine(uuid);
        const auto &manifest = library.addVirtualMachine(target)->getManifest();

        // Update the sidebar
        m_sidebarController.rebuild();
        if (expanded) m_sidebarController.m_sidebarModel.expand(manifest.uuid);

        // Let the selection follow the machine
        if (selected) {

            auto newUUID = manifest.uuid;
            for (const auto &info : manifest.snapshots.get()) {
                if (!binary.empty() && info.binary == binary) newUUID = info.uuid;
            }
            select(newUUID);

        } else {

            validateSelection();
        }

        // Persist the change
        commitLibrary();

    } catch (const std::exception &e) {

        emit showError("Failed to move virtual machine.", e.what());
    }
}

QUrl
HubController::folderOf(const QString &quuid) const
{
    auto uuid = UUID::fromString(quuid.toStdString());

    if (auto *vm = library.lookupVirtualMachine(uuid)) {
        return QUrl::fromLocalFile(QString::fromStdString(vm->getSourcePath().parent_path().string()));
    }
    return QUrl();
}

void
HubController::showInFinder(const QString &quuid)
{
    auto uuid = UUID::fromString(quuid.toStdString());

    if (auto *vm = library.lookupVirtualMachine(uuid)) {

        auto path = QString::fromStdString(vm->getSourcePath().string());

#if defined(Q_OS_MACOS)
        // Opens a Finder window with the machine selected
        QProcess::startDetached("open", { "-R", path });
#elif defined(Q_OS_WIN)
        QProcess::startDetached("explorer", { "/select,", QDir::toNativeSeparators(path) });
#else
        // Other file managers can't select a file; open the folder instead
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
#endif
    }
}

void
HubController::copyPath(const QString &quuid)
{
    auto uuid = UUID::fromString(quuid.toStdString());

    if (auto *vm = library.lookupVirtualMachine(uuid)) {

        auto path = QString::fromStdString(vm->getSourcePath().string());
        QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(path));
    }
}

void
HubController::renameVM(const QString &quuid, const QString &qname)
{
    try {

        auto uuid = UUID::fromString(quuid.toStdString());
        auto name = qname.toStdString();

        if (auto [vm, snap] = library.resolve(uuid); vm) {

            // Rename virtual machine
            library.rename(uuid, name);

            // Update sidebar
            m_sidebarController.refresh(uuid);

            // Persist the change
            commitLibrary();

            // Inform the running emulator
            notifyRVMChanged(vm->getManifest().uuid);
        }

    } catch (std::exception &e) {

        emit showError("Failed to rename virtual machine.", e.what());
    }
}

bool
HubController::isOwned(const VirtualMachine &vm)
{
    if (vm.isPreinstalled()) return false;

    const auto folder = fs::path(MachineFactory::defaultFolder().toStdU16String());

    // Fails if the folder does not exist, in which case nothing is owned
    std::error_code ec;
    return fs::equivalent(vm.getSourcePath().parent_path(), folder, ec);
}

bool
HubController::ownsVM(const QString &quuid) const
{
    auto *vm = library.lookupVirtualMachine(UUID::fromString(quuid.toStdString()));
    return vm && isOwned(*vm);
}

std::vector<UUID>
HubController::customVMs(const QString &section) const
{
    auto uuid = UUID::fromString(section.toStdString());

    return library.collect([&](const VirtualMachine &vm) {

        if (vm.isPreinstalled()) return false;
        if (uuid == HubSidebarModel::UUID_C64) return vm.getManifest().isC64();
        if (uuid == HubSidebarModel::UUID_AMIGA) return vm.getManifest().isAmiga();
        if (uuid == HubSidebarModel::UUID_ATARI) return vm.getManifest().isAtari2600();
        return true;
    });
}

int
HubController::numRemovedByReset(const QString &quuid) const
{
    return int(std::ranges::count_if(customVMs(quuid), [&](const auto &uuid) { return !isOpen(uuid); }));
}

int
HubController::numTrashedByReset(const QString &quuid) const
{
    return int(std::ranges::count_if(customVMs(quuid), [&](const auto &uuid) {

        auto *vm = library.lookupVirtualMachine(uuid);
        return vm && !isOpen(uuid) && isOwned(*vm);
    }));
}

bool
HubController::removeIdleVM(UUID uuid)
{
    auto *vm = library.lookupVirtualMachine(uuid);
    if (!vm) return false;

    const auto path = vm->getSourcePath();
    std::error_code ec;

    // Nothing to do on disk if the user has already deleted the file
    if (isOwned(*vm) && fs::exists(path, ec)) {

        QFile file(QString::fromStdU16String(path.u16string()));
        if (!file.moveToTrash()) {
            throw std::runtime_error("\"" + path.filename().string() + "\" could not be moved to the trash. " +
                                     file.errorString().toStdString());
        }
        qCInfo(siLog).noquote() << "Moved to the trash:" << QString::fromStdU16String(path.u16string());
    }
    return library.removeVirtualMachine(uuid);
}

bool
HubController::removeVM(const QString &quuid)
{
    try {

        bool success = false;
        auto uuid = UUID::fromString(quuid.toStdString());

        if (auto [vm, snap] = library.resolve(uuid); vm) {

            if (snap) {

                // Remove snapshot
                auto vUUID = vm->getManifest().uuid;
                success = vm->deleteSnapshot(uuid);
                if (success) notifyRVMChanged(vUUID);

            } else {

                // Only proceed if the machine is idle
                if (isOpen(uuid)) throw ImageError(ImageError::VM_RUNNING);

                // Remove virtual machine
                success = removeIdleVM(uuid);
            }

            m_sidebarController.validate();
            validateSelection();

            // Persist the change (snapshots are not part of the path list)
            if (!snap) commitLibrary();
        }

        return success;

    } catch (std::exception &e) {

        emit showError("Failed to remove virtual machine.", e.what());
        return false;
    }
}

bool
HubController::resetLibrary(const QString &quuid)
{
    try {

        isize open = 0;
        std::exception_ptr failure;

        for (auto uuid : customVMs(quuid)) {

            if (isOpen(uuid)) { open++; continue; }

            // Carry on after an error. What has been removed must be persisted.
            try { removeIdleVM(uuid); } catch (...) { if (!failure) failure = std::current_exception(); }
        }

        m_sidebarController.validate();
        validateSelection();

        // Persist the change
        commitLibrary();

        // Throw if not all machines could be deleted
        if (failure) std::rethrow_exception(failure);
        if (open) throw ImageError(ImageError::VM_RUNNING);

        return true;

    } catch (std::exception &e) {

        emit showError("Failed to remove all virtual machines.", e.what());
        return false;
    }
}

void
HubController::open()
{
    open(m_vUUID, m_sUUID);
}

void
HubController::open(const QString &vQUUID, const QString &sQUUID)
{
    open(UUID::fromString(vQUUID.toStdString()), UUID::fromString(sQUUID.toStdString()));
}

void
HubController::closeWindow(const QString &uuid)
{
    shutdown(UUID::fromString(uuid.toStdString()));
}

void
HubController::closeAll()
{
    qDebug() << "Closing all managed windows...";

    for (const auto &uuid : openVMs()) {
        shutdown(uuid);
    }
}

void
HubController::open(UUID vUUID, UUID sUUID)
{
    LogTask task("Opening virtual machine...");

    try {

        if (auto *proc = findProcess(vUUID)) {

            qCDebug(siLog) << "Machine already running, raising its window.";
            sendRpc(proc->process, "raise");

            if (sUUID) {
                sendRpc(proc->process, "loadSnapshot", QString::fromStdString(sUUID.toString()));
            }

        } else {

            launch(vUUID, sUUID);
        }

    } catch (const std::exception &e) {

        emit showError("Failed to open virtual machine", e.what());
    }
}

void
HubController::launch(UUID vUUID, UUID sUUID)
{
    LogTask task("Launching new virtual machine...");

    try {

        // Lookup the virtual machine
        auto *vm = library.lookupVirtualMachine(vUUID);
        if (!vm) throw ImageError(ImageError::VM_NOT_FOUND, vUUID.toString());

        // Locate the emulator app
        auto &manifest = vm->getManifest();
        const QString exePath = Backends::resolve(manifest.platform, emulatorExecutable(manifest.platform));

        const QString rvmPath = QString::fromStdString(vm->root().string());

        // Create a new process
        auto *process = createProcess(vUUID, sUUID);

        // Assemble arguments and launch the process
        const QStringList argv = buildArguments(rvmPath, manifest, sUUID);
        qCDebug(siLog) << "Executing" << exePath << argv;
        process->start(exePath, argv);

    } catch (std::exception &e) {

        emit showError("Failed to open virtual machine.", e.what());
    }
}

QProcess *
HubController::createProcess(UUID vUUID, UUID sUUID)
{
    auto *process = new QProcess(this);

    // Let the emulator know who launched it (see Controller::launchedByHub)
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(hubVariable, "1");
    process->setProcessEnvironment(environment);

    // The emulators run their RPC server on the stdio transport, so JSON-RPC
    // packets arrive on the process's stdout. State changes come in
    // as newline-terminated "vmState" notifications -- pick them out
    // to keep our tracked state (and the sidebar icon) in sync.
    // Everything that doesn't parse as JSON (debug prints etc.) is
    // passed on to the log.
    connect(process, &QProcess::readyReadStandardOutput, this, [this, process]() {

        while (process->canReadLine()) {

            const QString line = QString::fromUtf8(process->readLine()).trimmed();
            if (line.isEmpty()) continue;

            QJsonParseError parseError;
            const auto doc = QJsonDocument::fromJson(line.toUtf8(), &parseError);

            if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {

                // qCDebug(siLog).noquote() << "Emulator:" << line;
                continue;
            }

            // Surface received RPC traffic in the logger window.
            qCDebug(siLog).noquote() << "RPC: Received" << line;

            /* Nothing above us can handle this: we are inside a slot,
             * so letting it escape would take down the event loop.
             * The packets that get here report real trouble in a
             * running machine (a reload finding a corrupted manifest, say),
             * which the user has to know about -- logging alone would
             * leave the Hub looking healthy while it is not.
             */
            try {
                processRpcPacket(process, doc.object());
            } catch (const std::exception &e) {
                qCWarning(siLog).noquote() << "RPC error:" << e.what();
                emit showError("The emulator reported a problem.", e.what());
            }

        }
    });

    connect(process, &QProcess::readyReadStandardError, this, [process]() {
        qCWarning(siLog).noquote() << "Emulator (stderr):" << QString::fromUtf8(process->readAllStandardError());
    });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {

        qCWarning(siLog) << "Emulator process error:" << error << process->errorString();

        // Killing a running emulator is reported as an error, too (see shutdown)
        if (error == QProcess::FailedToStart) {

            // QProcess::finished is not emitted in this case
            removeProcess(process);
            emit showError("Failed to launch the emulator", process->errorString());
        }
    });

    if (sUUID) {

        // Writing to the process's stdin before it has actually started
        // isn't guaranteed to arrive, so defer this until Qt confirms the
        // process is up -- the packet then sits in the pipe until the emulator's
        // RPC server (enabled by the first --exec commands in launch())
        // starts reading it, so it's safe to send this before that point.
        connect(process, &QProcess::started, this, [this, process, sUUID]() {
            sendRpc(process, "loadSnapshot", QString::fromStdString(sUUID.toString()));
        });
    }

    connect(process, &QProcess::finished, this, [this, process](int exitCode, QProcess::ExitStatus exitStatus) {

        qCDebug(siLog) << "Emulator finished with exit code" << exitCode
                       << "status" << (exitStatus == QProcess::NormalExit ? "NormalExit" : "CrashExit");

        reportFailure(process, exitCode, exitStatus == QProcess::CrashExit);
        removeProcess(process);
    });

    /* numOpen and isOpen are both derived from this vector and both notify
     * on openChanged, so every change to it has to say so -- a QML binding
     * re-reads the property only when the signal fires. Missing it here is
     * what made the quit dialog report 0 running machines however many were
     * actually up: the binding still held the value it read at startup.
     */
    m_processes.push_back({ process, vUUID, VMState::HIBERNATED });
    m_processes.back().uptime.start();
    emit openChanged();

    return process;
}

void
HubController::reportFailure(QProcess *process, int exitCode, bool crashed)
{
    auto *proc = findProcess(process);

    // Only proceed if something went wrong the user doesn't know about yet
    if (!proc || proc->closing || proc->failed || (!crashed && exitCode == 0)) return;

    // Show the app bundle rather than the executable inside of it
    QString path = process->program();
    if (auto pos = path.lastIndexOf(".app/Contents/MacOS/"); pos >= 0) path.truncate(pos + 4);

    const QString name = QFileInfo(path).completeBaseName();
    const bool launching = proc->uptime.elapsed() < 5000;

    QString text = crashed ?
        tr("%1 has crashed (signal %2).").arg(name).arg(exitCode) :
        tr("%1 has ended with error code %2.").arg(name).arg(exitCode);

#ifdef Q_OS_MACOS

    // macOS kills programs with a missing or broken code signature on launch
    if (crashed && launching && exitCode == SIGKILL) {
        text = tr("%1 was stopped right after it was started. "
                  "macOS does this if an app is not signed correctly.").arg(name);
    }

#endif

    text += "\n\n" + QDir::toNativeSeparators(path);

    qCWarning(siLog).noquote() << "Emulator failed:" << text;
    emit showError(launching ? tr("Failed to launch the emulator") : tr("The emulator quit unexpectedly"), text);
}

void
HubController::removeProcess(QProcess *process)
{
    // Not necessarily the machine the process was launched with
    auto *proc = findProcess(process);
    const UUID vUUID = proc ? proc->vUUID : UUID();

    std::erase_if(m_processes, [process](const auto &p) { return p.process == process; });
    emit openChanged();
    process->deleteLater();

    m_sidebarController.refresh(vUUID);
    if (vUUID == m_vUUID) emit stateChanged();
}

QStringList
HubController::buildArguments(const QString &rvmPath, const Manifest &manifest, UUID sUUID)
{
    QStringList argv;

    argv << rvmPath;

    // Parameters from the preferences (Advanced settings)
    argv << QProcess::splitCommand(emulatorParameters(manifest.platform));

    argv << "--exec" << "server rpc set TRANSPORT STDIO";
    argv << "--exec" << "server rpc set VERBOSE true";
    argv << "--exec" << "server rpc set ENABLE true";

    // Instruct the emulator to power up -- unless a specific snapshot was
    // requested, in which case the state it captures (including whether the
    // machine was running) replaces it, so booting fresh would just be
    // immediately overwritten. Si2600 powers up on its own when it loads a machine.
    if (!sUUID && !manifest.isAtari2600()) argv << "--exec" << "power on";

    return argv;
}

void
HubController::processRpcPacket(QProcess *process, const QJsonObject &rpc)
{
    const QString method = rpc["method"].toString();

    if (method == "vmState") {

        auto state = VMStateEnum::parseEnum(rpc["params"].toString().toStdString());
        if (!state) return;

        for (auto &proc : m_processes) {

            if (proc.process != process) continue;

            proc.state = *state;

            if (proc.vUUID == m_vUUID) emit stateChanged();

            m_sidebarController.refresh(proc.vUUID);
            break;
        }
        return;
    }

    if (method == "persist") {

        /* The instance saved into the machine we handed it, so the tree on
         * disk is already correct and there is nothing here to write: this
         * exists to stop *us* describing the machine wrongly. Our in-memory
         * manifest predates their write, and every panel in the Hub is drawn
         * from it. Manifest::generation is what makes that staleness
         * detectable rather than assumed.
         *
         * Back when a machine could be ZIP-backed this also packed the
         * archive, since only the Hub knew where it was. Writing from both
         * sides is now just a way to race the emulator for its own manifest.
         */
        for (auto &proc : m_processes) {

            if (proc.process != process) continue;

            if (auto *vm = library.resolve(proc.vUUID).first) {

                if (vm->isOutdated()) vm->reload();

                m_sidebarController.rebuild();
                if (proc.vUUID == m_vUUID) select(m_vUUID);
            }
            break;
        }
        return;
    }

    if (method == "rvmChanged") {

        // Set only for a snapshot save, and names the snapshot that appeared
        // (see SiC64Controller::notifyRVMChanged).
        const QJsonObject params = rpc["params"].toObject();
        const QString kind = params["kind"].toString();

        /* Parsed defensively: this packet arrives on another process's stdout,
         * and UUID::fromString() throws on anything that is not hex. We are
         * inside a Qt slot here, so an escaping exception would abort the Hub
         * rather than surface as an error. A nil UUID simply means "no
         * snapshot to reveal", which is also the workspace-save case.
         */
        UUID sUUID;
        try {

            sUUID = UUID::fromString(params["uuid"].toString().toStdString());

        } catch (const std::exception &e) {

            qCWarning(siLog).noquote() << "Malformed snapshot uuid in rvmChanged packet:" << e.what();
        }

        for (auto &proc : m_processes) {

            if (proc.process != process) continue;

            // The RVM was rewritten on disk by the emulator instance that
            // owns it (workspace or snapshot save). Our in-memory manifest
            // for that machine is now stale -- re-read it and, if it's the
            // one currently on screen, refresh the detail view too.
            auto *vm = library.resolve(proc.vUUID).first;
            if (vm) {

                vm->reload();

                /* Rebuilt, not refreshed: a saved snapshot adds a row to the
                 * sidebar, and refresh() only re-emits dataChanged for rows
                 * that already exist -- it cannot make a new one appear, nor
                 * update the parent's cached numChildren. A workspace save
                 * can reorder rows too, since it bumps the manifest's
                 * modification date and that is one of the sort keys.
                 *
                 * Resetting the model is safe here: expansion state lives in
                 * HubSidebarModel's own 'expanded' set rather than in the
                 * rebuilt items, and the delegate derives its selection by
                 * comparing UUIDs (not by row index), so neither is lost.
                 */
                m_sidebarController.rebuild();

                if (kind == "snapshot" && sUUID) {

                    // Expand whatever hides the new row, so it is genuinely
                    // on screen and not merely present in the model.
                    m_sidebarController.reveal(sUUID);

                    /* Selection follows the new snapshot only while its
                     * machine is the one already on screen. A background
                     * instance saving a snapshot (a hibernation autosave, say)
                     * must not yank the user away from whatever they are
                     * currently inspecting.
                     */
                    if (proc.vUUID == m_vUUID) select(sUUID);

                    emit snapshotSaved(QString::fromStdString(proc.vUUID.toString()),
                                       QString::fromStdString(sUUID.toString()));

                } else if (proc.vUUID == m_vUUID) {

                    // Refresh the detail view against the reloaded manifest.
                    select(m_vUUID);
                }
            }
            break;
        }
        return;
    }

    if (method == "rvmSwitched") {

        // The emulator works on another RVM now
        const QJsonObject params = rpc["params"].toObject();
        const auto path = std::filesystem::path(params["path"].toString().toStdU16String());

        if (auto *proc = findProcess(process); proc && !path.empty()) {
            followRVM(*proc, path, params["reason"].toString() == "saveAs");
        }
        return;
    }

    if (method == "metricsPort") {

        if (process == m_metricsSource) m_metricsClient.setPort(rpc["params"].toInt());
        return;
    }

    if (method == "fatalError") {

        // An emulator instance hit something it cannot carry on from and handed
        // us the message to show, because its own window is in no state to
        // show it (see SiC64Controller::notifyFatalError).
        const QJsonObject params = rpc["params"].toObject();
        const QString title = params["title"].toString();
        const QString text = params["text"].toString();

        qCCritical(siLog).noquote() << "Emulator reported a fatal error:" << title << "-" << text;
        if (auto *proc = findProcess(process)) proc->failed = true;
        emit showError(title, text);
        return;
    }

    qCDebug(siLog).noquote() << "Unhandled RPC packet:"
                             << QJsonDocument(rpc).toJson(QJsonDocument::Compact);
}

void
HubController::followRVM(VMProcess &proc, const std::filesystem::path &path, bool savedAs)
{
    const UUID oldUUID = proc.vUUID;
    UUID newUUID;
    bool added = false;
    QString name;

    try {

        auto *vm = library.lookupVirtualMachine(path);

        if (!vm) {

            vm = library.addVirtualMachine(path);
            added = true;

        } else if (savedAs) {

            // The machine has been overwritten on disk
            vm->reload();
        }

        newUUID = vm->getManifest().uuid;
        name = QString::fromStdString(vm->getManifest().name);

    } catch (const std::exception &e) {

        /* The machine can't be managed. The process stays without a machine.
         * Leaving it linked to the old one would report that one as running.
         */
        emit showError("Failed to add virtual machine.", e.what());
    }

    // The emulator reports the RVM it was launched with, too
    if (newUUID == oldUUID && !added && !savedAs) return;

    proc.vUUID = newUUID;

    m_sidebarController.rebuild();

    // The selection follows the machine if it was on screen. If an overwritten
    // machine was on screen, the detail view is updated.
    if (newUUID && m_vUUID && (m_vUUID == oldUUID || (savedAs && m_vUUID == newUUID))) {

        m_sidebarController.reveal(newUUID);
        select(newUUID);
        emit rvmFollowed(QString::fromStdString(newUUID.toString()));

    } else {

        validateSelection();
    }

    emit openChanged();
    emit stateChanged();
    if (added) commitLibrary();

    if (newUUID && (added || savedAs)) {
        emit showNotification(savedAs ? "Machine saved" : "Machine loaded",
                              (savedAs ? QString("Saved as \"%1\" and added to your library") :
                                         QString("\"%1\" has been added to your library")).arg(name));
    }
}

void
HubController::broadcastPrefsChange(const QString &group)
{
    broadcastRpc("prefsChanged", group);
}

void
HubController::broadcastRpc(const QString &method, const QJsonValue &params)
{
    for (auto &proc : m_processes) {

        sendRpc(proc.process, method, params);
    }
}

void
HubController::sendRpc(QProcess *process, const QString &method, const QJsonValue &params)
{
    if (!process || process->state() != QProcess::Running) return;

    // Fire-and-forget JSON-RPC notification (no "id", so the emulator's RPC server
    // sends no reply). The newline lets the receiver frame the packet.
    QJsonObject rpc {
        { "jsonrpc", "2.0" },
        { "method", method }
    };
    if (!params.isNull()) rpc["params"] = params;

    const QByteArray compact = QJsonDocument(rpc).toJson(QJsonDocument::Compact);
    process->write(compact + '\n');

    // Surface sent RPC traffic in the logger window.
    qCDebug(siLog).noquote() << "RPC: Sent" << compact;
}

void
HubController::notifyRVMChanged(UUID vUUID)
{
    /* The Hub and a running emulator instance each hold their own RVMFile for the
     * same file on disk. Whenever the Hub writes -- a rename, a deleted
     * snapshot -- the instance's copy silently goes stale, and it keeps making
     * decisions from the manifest it read at startup: counting a snapshot the
     * user just deleted, and so refusing to save a new one against a capacity
     * that is no longer full.
     *
     * This is the mirror image of the notification the emulator sends the other
     * way after it writes (see SiC64Controller::notifyRVMChanged), and it
     * carries no params for the same reason that one carries a kind: there is
     * nothing to reveal or select here, the receiver simply re-reads.
     */
    for (auto &proc : m_processes) {

        if (proc.vUUID == vUUID) sendRpc(proc.process, "rvmChanged");
    }
}

void
HubController::updateMetricsClient()
{
    const auto *proc = m_liveData ? findProcess(m_vUUID) : nullptr;
    const auto *source = proc ? proc->process : nullptr;

    if (m_metricsSource == source) return;

    m_metricsSource = source;
    m_metricsClient.stop();
    m_metricsHistory.stop();

    if (source) {

        auto *vm = library.lookupVirtualMachine(m_vUUID);
        if (vm) m_metricsHistory.start(vm->getManifest().platform);
        m_metricsClient.start();
    }
}

void
HubController::shutdown(UUID uuid)
{
    // Cleanup (erasing the process's m_processes entry, refreshing the
    // sidebar, updating vInfo if this machine is selected) happens in the
    // QProcess::finished handler installed in launch(), triggered once the
    // process actually exits below.
    //
    // Uses kill() (SIGKILL) rather than terminate() (SIGTERM): the emulator doesn't
    // install a signal handler yet, so terminate() is silently ignored and
    // the process lingers -- confirmed by hand while testing this. Revisit
    // once the emulator has a JSON-RPC link and can be asked to close gracefully.
    if (auto *proc = findProcess(uuid)) {

        // No openChanged here: nothing has changed yet. The process is still
        // in the vector at this point and only leaves it when the kill lands
        // and the finished handler runs, which is where the signal belongs.
        findProcess(proc->process)->closing = true;
        proc->process->kill();

    } else {

        emit showError("Failed to shutdown virtual machine.", "Machine not found.");
    }
}

void
HubController::commitLibrary()
{
    // Persist all changes
    writeVmList();

    // Signal the change
    emit libraryChanged();
}

QStringList
HubController::readVmList() const
{
    return preferences().readVmList();
}

void
HubController::writeVmList()
{
    QStringList vmList;

    for (auto *vm : library.getVirtualMachines()) {

        if (!vm->isPreinstalled()) {
            vmList.append(QString::fromStdString(vm->getSourcePath().string()));
        }
    }

    preferences().writeVmList(vmList);
}
