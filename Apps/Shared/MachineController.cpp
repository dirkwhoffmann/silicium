// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "MachineController.h"
#include "AppController.h"
#include "Logger.h"
#include "MachineFactory.h"
#include "SleepGuard.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QCursor>
#include <QDesktopServices>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <stdexcept>

namespace fs = std::filesystem;
using retro::vault::RVMFile;

MachineController::MachineController(QObject *parent) : Controller(parent)
{
    // Keep the mouseCaptured/keyboardCaptured properties in sync with the
    // input manager, which owns the actual capture state.
    connect(&inputManager, &InputManager::captureMouseChanged,    this, &MachineController::captureChanged);
    connect(&inputManager, &InputManager::captureKeyboardChanged, this, &MachineController::captureChanged);

    connect(&m_tickTimer, &QTimer::timeout, this, &MachineController::tick);
}

bool
MachineController::parseArguments(const QCoreApplication &app)
{
    /* <App> [options] [files...]
     *
     * Positional arguments:
     *   files          RVM to load, or media to run in a new machine, which is
     *                  set up by the quick start setting. Without files, the
     *                  new machine has no media. In Si2600, it runs the
     *                  built-in test cartridge (see
     *                  MachineFactory::machineForArguments).
     *
     * Options:
     *   -e, --exec <cmd>   Execute a command after startup. This option may be
     *                      specified multiple times and commands are executed
     *                      in the order they appear on the command line.
     *   -n, --native <b>   Use the native menu bar (macOS only).
     */

    const auto info = appInfo();

    QCommandLineOption execOption(
            QStringList() << "e" << "exec",
            "Executes a command after startup. May be given multiple times.",
            "command");

    QCommandLineOption nativeOption(
            QStringList() << "n" << "native",
            "Enables native OS integration, such as the native menu bar on macOS. Defaults to true.",
            "true|false", "true");

    QCommandLineParser parser;
    parser.setApplicationDescription(info.description);
    const QCommandLineOption helpOption = parser.addHelpOption();
    parser.addPositionalArgument("files", info.files, "[files...]");
    parser.addOption(execOption);
    parser.addOption(nativeOption);

    /* Don't use QCommandLineParser::process(): it quits the process on an
     * error, which tears down the half-initialized emulator and crashes.
     * Report the error through the error window instead.
     */
    if (!parser.parse(app.arguments())) {

        errorMessage = parser.errorText();
        qCWarning(siLog).noquote() << errorMessage;
        return false;
    }

    // Same reason: print the help and leave without running any destructors
    if (parser.isSet(helpOption)) {

        fputs(qPrintable(parser.helpText()), stdout);
        fflush(stdout);
        std::_Exit(0);
    }

    const QString native = parser.value(nativeOption).toLower();
    if (native != "true" && native != "false") {

        errorMessage = "Invalid value for --native: expected true or false";
        qCWarning(siLog).noquote() << errorMessage;
        return false;
    }

    AppController::instance().setNative(native == "true");

    // Only macOS has native menus
    AppController::instance().setCustomMenu(!OS_MACOS || native == "false");

    execCommands.clear();
    for (const QString &command : parser.values(execOption)) execCommands.push_back(command.toStdString());

    try {

        // Without a machine, run a new one set up by the quick start setting
        const auto path = MachineFactory::machineForArguments(info.platform, parser.positionalArguments());

        // Opened here to check it. The core opens it again (see windowDidOpen)
        RVMFile file(path);
        if (file.getManifest().platform != info.platform) {
            throw std::runtime_error(tr("This virtual machine is not %1.").arg(info.system).toStdString());
        }
        rvm = RVM { file.root(), file.getManifest() };
        return true;

    } catch (const std::exception &e) {

        errorMessage = MachineFactory::argumentsFailure(parser.positionalArguments());
        errorDetails = QString::fromUtf8(e.what());
        qCWarning(siLog).noquote() << errorMessage << errorDetails;
        return false;
    }
}

void
MachineController::attachWindow(QQuickWindow *window)
{
    m_window = window;
    inputManager.setCaptureWindow(window);
    if (!m_window) return;

    if (m_window->isSceneGraphInitialized()) {
        windowDidOpen();
    } else {
        connect(m_window, &QQuickWindow::sceneGraphInitialized, this, [this]() { windowDidOpen(); });
    }

    connect(m_window, &QObject::destroyed, this, [this]() { windowDidClose(); });
    connect(m_window, &QQuickWindow::activeChanged, this, [this]() { updateKeyboardCapture(); });

    updateKeyboardCapture();
}

void
MachineController::windowDidOpen()
{
    qCDebug(siLog) << "Opening the emulator window...";

    // Catch all exceptions. A corrupted RVM can throw here, and Qt doesn't
    // tolerate an exception that leaves a signal handler (see attachWindow)
    try {

        /* The core takes the RVM over. It loads the workspace, saves
         * snapshots into the RVM, tells the Hub whenever it is written, and
         * serves the Hub's requests to restore one of its snapshots.
         */
        if (rvm) {

            applySnapshotLimit();
            coreLoadVm(rvm->path);
            refreshRVM();
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to load the virtual machine."), e.what());
    }

    corePowerOn();

    for (const auto &command : execCommands) {

        qCDebug(siLog).noquote() << "Executing command: '" << command << "'";
        coreExecScript(command);
    }

    if (m_renderer) m_renderer->start();

    // Setup to receive input events
    inputManager.setDelegate(this);

    // Setup the audio backend
    m_audio.setDelegate(this);
    m_audio.start();

    // About once per frame
    m_tickTimer.start(16);
}

void
MachineController::windowDidClose()
{
    qCDebug(siLog) << "Closing the emulator window...";

    SleepGuard::allowSleep(this);

    m_tickTimer.stop();

    // The window is gone, together with the renderer
    m_window = nullptr;
    m_renderer = nullptr;

    inputManager.removeDelegate(this);

    m_audio.removeDelegate(this);
    m_audio.stop();

    // Halt the emulator thread. The core itself is a static singleton, so we
    // stop it rather than destroy it.
    coreHalt();
}

void
MachineController::setRenderer(Renderer *ptr)
{
    if (m_renderer != ptr) {

        m_renderer = ptr;
        emit rendererChanged();
    }
}

void
MachineController::powerOn()
{
    try {
        coreRun();
    } catch (const std::exception &e) {
        emit showError(tr("The emulator refuses to power on."), e.what());
    }
}

void
MachineController::powerOff()
{
    corePowerOff();
}

void
MachineController::run()
{
    try {
        coreRun();
    } catch (const std::exception &e) {
        emit showError(tr("The emulator refuses to run."), e.what());
    }
}

void
MachineController::pause()
{
    corePause();
}

void
MachineController::reset()
{
    coreHardReset();
    run();
}

void
MachineController::softReset()
{
    coreSoftReset();
}

void
MachineController::powerOnModel(int model)
{
    // The hardware can only be changed while the machine is switched off. The
    // core carries out the requests one after another.
    powerOff();
    setupModel(model);
    powerOn();
}

void
MachineController::didPowerOff()
{
    setInfoMessage("");
    setState(VMState::OFF);
}

void
MachineController::didRun()
{
    setInfoMessage("");
    setState(VMState::RUNNING);
}

void
MachineController::didPause()
{
    setState(VMState::PAUSED);
}

void
MachineController::didShutdown()
{
    setState(VMState::HALTED);
}

void
MachineController::setState(VMState state)
{
    // Keep the computer awake while the machine is running
    if (state == VMState::RUNNING && preferences().getPreventSleepWhileRunning()) {
        SleepGuard::preventSleep(this);
    } else {
        SleepGuard::allowSleep(this);
    }

    if (m_state != state) {

        m_state = state;
        emit stateChanged();
    }
}

void
MachineController::setInfoMessage(const QString &message)
{
    if (m_infoMessage == message) return;

    m_infoMessage = message;
    emit infoMessageChanged();
}

void
MachineController::setDebugPanel(bool value)
{
    if (m_debugPanel != value) {

        m_debugPanel = value;
        emit debugPanelChanged();
    }
}

void
MachineController::setFormat(int value)
{
    if (m_format != value) {

        m_format = value;
        emit formatChanged();

        refreshInspectors();
    }
}

void
MachineController::setRetroShell(bool value)
{
    if (m_retroShell != value) {

        m_retroShell = value;
        updateKeyboardCapture();
        emit retroShellChanged();
    }
}

void
MachineController::pressRetroShellKey(int key, int modifiers, const QString &text)
{
    if (key == Qt::Key_Escape) {

        setRetroShell(false);

    } else if (!corePressShellKey(key, modifiers) && !text.isEmpty()) {

        // Not a special key
        corePressShellKey(text.toUtf8().at(0));
    }

    m_retroShellIsDirty = true;
}

void
MachineController::updateKeyboardCapture()
{
    /* Decides who owns the keyboard: the virtual machine, or the app.
     *
     * The window has to be active, so keystrokes never reach the machine from
     * behind another window. And nothing in the app may be taking text --
     * RetroShell is a console, and while it is up the keys are its own. The
     * emulator does not merely stop consuming them then, it stops receiving
     * them (see InputManager::keyDownEventFilter), because otherwise a typed
     * command would land in both places at once.
     *
     * Derived here from the two states rather than tracked as its own flag, so
     * it cannot fall out of step with either.
     */
    const bool capture = m_window && m_window->isActive() && !m_retroShell;

    // Lift all keys when the keyboard is taken away. The machine won't see
    // their releases any more, which would leave them stuck.
    if (keyboardCaptured() && !capture) releaseHeldKeys();

    inputManager.setCaptureKeyboard(capture);
}

void
MachineController::shakeDetected()
{
    if (preferences().getReleaseMouseByShaking()) {
        inputManager.setCaptureMouse(false);
    }
}

void
MachineController::warpToCenter()
{
    if (m_window) {

        // Calculate the center of the window in local coordinates
        QPoint localCenter(m_window->width() / 2, m_window->height() / 2);

        // Map local center to global screen coordinates
        QPoint globalCenter = m_window->mapToGlobal(localCenter);

        // Warp the cursor back to the center
        QCursor::setPos(globalCenter);
    }
}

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

void
MachineController::notifyFatalError(const QString &title, const QString &text)
{
    // The Hub's error dialog takes a title and a body
    notifyHub("fatalError", QJsonObject { { "title", title }, { "text", text } });
}

void
MachineController::notifyHub(const QString &method, const QJsonValue &params)
{
    const QJsonObject rpc {
        { "jsonrpc", "2.0" },
        { "method", method },
        { "params", params }
    };
    const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

    // Never throw from here. A fatal error is reported on a path that has already
    // gone wrong, and losing the report is better than causing a second failure.
    try {

        coreSendRpc(packet.toStdString());

    } catch (const std::exception &e) {

        qCWarning(siLog).noquote() << "Failed to send" << method << "to the Hub:" << e.what();
    }
}

void
MachineController::provideMetrics(int port)
{
    const auto server = coreMetricsServer();

    if (server.running) {

        notifyHub("metricsPort", server.port);

    } else if (!server.enabled || server.failed) {

        coreStartMetricsServer(port);
    }
}

void
MachineController::rpcDidReceive(const std::string &payload)
{
    if (payload.empty()) return;

    // Surface all received RPC traffic in the logger window as debug output
    qCDebug(siLog).noquote() << "RPC recv:" << payload;

    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(payload));
    if (!doc.isObject()) return;

    const QJsonObject rpc = doc.object();
    const QString method = rpc["method"].toString();

    if (method == "prefsChanged") {

        // Re-read the changed settings group from the shared file
        preferences().reloadGroup(rpc["params"].toString());

    } else if (method == "raise") {

        // The Hub found this instance already running and wants its window
        // brought to the front instead of launching a second one
        if (m_window) {

            m_window->raise();
            m_window->requestActivate();
        }

    } else if (method == "provideMetrics") {

        provideMetrics(rpc["params"].toInt());
    }

    // loadSnapshot and rvmChanged are handled by the core (see RpcServer)
}

void
MachineController::rpcDidSend(const std::string &payload)
{
    if (payload.empty()) return;

    // Surface all sent RPC traffic in the logger window as debug output
    qCDebug(siLog).noquote() << "RPC: Sent" << payload;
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
