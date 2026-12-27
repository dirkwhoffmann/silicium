// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600Controller.h"
#include "AppController.h"
#include "MachineFactory.h"
#include "Logger.h"
#include "Preferences.h"
#include "SleepGuard.h"
#include "RVMFile.h"
#include "Carts/CartManager.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QCursor>
#include <QDesktopServices>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QTimer>

using namespace tiara;
using retro::vault::RVMFile;

// Receives messages from the emulator thread and passes them to the GUI thread
static void
process(const void *listener, const Message msg, std::exception_ptr exception)
{
    // Don't crash if the application has gone
    if (!QCoreApplication::instance()) return;

    auto *con = static_cast<Si2600Controller *>(const_cast<void *>(listener));

    QMetaObject::invokeMethod(con, [con, msg, exception, attachment = std::string(msg.str ? msg.str : "")] {
        con->process(msg, attachment, exception);
    }, Qt::QueuedConnection);
}

Si2600Controller::Si2600Controller()
{
    LogTask task("Creating Si2600Controller...");

    connect(&inputManager, &InputManager::captureMouseChanged, this, &Si2600Controller::captureChanged);
    connect(&m_tickTimer, &QTimer::timeout, this, &Si2600Controller::tick);

    m_configController    = std::make_unique<Si2600ConfigController>(this);
    m_infoController      = std::make_unique<Si2600InfoController>(this);
    m_activityController  = std::make_unique<Si2600ActivityController>(this);
    m_cpuController       = std::make_unique<Si2600CPUController>(this);
    m_memoryController    = std::make_unique<Si2600MemoryController>(this);
    m_piaController       = std::make_unique<Si2600PIAController>(this);
    m_tiaController       = std::make_unique<Si2600TIAController>(this);
    m_audioController     = std::make_unique<Si2600AudioController>(this);
    m_xrayController      = std::make_unique<Si2600XRayController>(this);
    m_logicAnalyzerController = std::make_unique<Si2600LogicAnalyzerController>(this);
    m_eventController = std::make_unique<Si2600EventController>(this);
    m_mediaController     = std::make_unique<Si2600MediaController>(this);

    connect(m_mediaController.get(), &Si2600MediaController::cartridgeChanged,
            m_configController.get(), &Si2600ConfigController::romConfigChanged);

    // Store the shader settings in the core when the user changes them
    m_shaderModel = std::make_unique<ShaderModel>(this);
    connect(m_shaderModel.get(), &ShaderModel::valueEdited, this, [](const QString &key, const QString &value) {

        auto &settings = core().shaderSettings;
        if (value.isEmpty()) {
            settings.reset(key.toStdString());
        } else {
            settings.set(key.toStdString(), value.toStdString());
        }
    });
    connect(m_shaderModel.get(), &ShaderModel::allEdited, this, [this] {
        core().shaderSettings.set(m_shaderModel->settings().pairs());
    });

    // Let the window know what the subcontrollers report
    for (auto *child : findChildren<Controller *>(Qt::FindDirectChildrenOnly)) adopt(child);
}

Si2600Controller &
Si2600Controller::instance()
{
    static Si2600Controller controller;
    return controller;
}

Tiara &
Si2600Controller::core()
{
    static Tiara core;
    return core;
}

void
Si2600Controller::initialize()
{
    // Registers the listener, too
    core().launch(this, ::process);

    // Find the cartridges in the library
    auto romDir = AppController::romLibraryDir(Platform::ATARI2600);
    QDir().mkpath(romDir);

    auto &cartManager = retro::vault::CartManager::shared();
    cartManager.addFolder(std::filesystem::path(romDir.toStdWString()));
    cartManager.scanFolders();
}

bool
Si2600Controller::parseArguments(const QCoreApplication &app)
{
    /* Si2600 [options] [files...]
     *
     * Positional arguments:
     *   files          RVM, cartridges, or a snapshot to load. Cartridges
     *                  are run in a new machine, which is set up by the quick
     *                  start setting (see MachineFactory::machineForArguments).
     *                  A snapshot is opened in a new machine. Without files,
     *                  the new machine runs the built-in test cartridge.
     *
     * Options:
     *   -e, --exec <cmd>   Execute a command after startup. This option may be
     *                      specified multiple times and commands are executed
     *                      in the order they appear on the command line.
     */

    QCommandLineOption execOption(
            QStringList() << "e" << "exec",
            "Executes a command after startup. May be given multiple times.",
            "command");

    QCommandLineOption nativeOption(
            QStringList() << "n" << "native",
            "Enables native OS integration, such as the native menu bar on macOS. Defaults to true.",
            "true|false", "true");

    QCommandLineParser parser;
    parser.setApplicationDescription("Si2600 - Atari 2600 emulator");
    const QCommandLineOption helpOption = parser.addHelpOption();
    parser.addPositionalArgument("files", "The virtual machine (.rvm) or cartridges (.a26, .bin) to load.", "[files...]");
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

    const QStringList files = parser.positionalArguments();
    for (const QString &command : parser.values(execOption)) execCommands.push_back(command.toStdString());

    try {

        const auto file = MachineFactory::machineForArguments(Platform::ATARI2600, files);

        // Opened here to check it. The core opens it again (see windowDidOpen)
        RVMFile machine(file);
        if (!machine.getManifest().isAtari2600()) {
            throw std::runtime_error(tr("This virtual machine is not an Atari 2600.").toStdString());
        }
        rvm = RVMInfo { machine.root(), machine.getManifest() };
        return true;

    } catch (const std::exception &e) {

        errorMessage = MachineFactory::argumentsFailure(parser.positionalArguments());
        errorDetails = QString::fromUtf8(e.what());
        qCWarning(siLog).noquote() << errorMessage << errorDetails;
        return false;
    }
}

void
Si2600Controller::attachWindow(QQuickWindow *window)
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
Si2600Controller::setState(VMState state)
{
    if (m_state != state) {

        m_state = state;

        if (state == VMState::RUNNING && preferences().getPreventSleepWhileRunning()) {
            SleepGuard::preventSleep(this);
        } else {
            SleepGuard::allowSleep(this);
        }

        emit stateChanged();
    }
}

void
Si2600Controller::windowDidOpen()
{
    qCDebug(siLog) << "Opening the emulator window...";

    // Pass on the initial format
    core().setAsync(Opt::DASM_NUMBERS, m_format);

    if (rvm) {

        try {

            // Loads the workspace and switches the console on
            applySnapshotLimit();
            core().loadVm(rvm->path);
            refreshRVM();

        } catch (const std::exception &e) {

            emit showError(tr("Failed to load the virtual machine."), e.what());
        }
    }

    for (const auto &command : execCommands) core().execScriptAsync(command);

    // Start the renderer
    if (m_renderer) m_renderer->start();

    // Setup to receive input events. Let the first player use the keyboard
    inputManager.setDelegate(this);
    if (inputManager.getPort0() == 0 && inputManager.getPort1() == 0) inputManager.setPort0(2);

    // Setup the audio backend
    m_audio.setDelegate(this);
    m_audio.start();

    m_configIsDirty = m_infoIsDirty = m_retroShellIsDirty = true;

    // About once per frame
    m_tickTimer.start(16);
}

void
Si2600Controller::windowDidClose()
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

    core().halt();
}

void
Si2600Controller::notifyFatalError(const QString &title, const QString &text)
{
    const QJsonObject rpc {
        { "jsonrpc", "2.0" },
        { "method", "fatalError" },
        { "params", QJsonObject { { "title", title }, { "text", text } } }
    };
    const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

    try {

        core().sendRpc(packet.toStdString());

    } catch (std::exception &exc) {

        qCWarning(siLog).noquote() << "Failed to report fatal error:" << exc.what();
    }
}

QString
Si2600Controller::getUUID() const
{
    return rvm ? QString::fromStdString(rvm->manifest.uuid.toString()) : "";
}

QString
Si2600Controller::getName() const
{
    return rvm ? QString::fromStdString(rvm->manifest.name) : "";
}

void
Si2600Controller::hibernate(bool hibernateSnapshot, bool hibernateWorkspace)
{
    /* hibernated() is emitted at the end, whatever happens, and at once if there
     * is nothing to do. A full snapshot storage loses its oldest snapshot
     * without asking.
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
        core().hibernateAsync(hibernateWorkspace, hibernateSnapshot);

    } catch (const std::exception &e) {

        m_hibernating = m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();

        emit showError(tr("Failed to hibernate."), e.what());
        emit hibernated();
    }
}

void
Si2600Controller::hibernateDidFinish(std::exception_ptr exception)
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
                showNotification(tr("Virtual machine saved"), tr("You are working with \"%1\" now.").arg(getName()));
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

bool
Si2600Controller::isSnapshotStorageFull() const
{
    return rvm && rvm->manifest.numSnapshots() >= preferences().getMaxSnapshots();
}

void
Si2600Controller::refreshRVM()
{
    if (auto info = core().getRVMInfo()) rvm = std::move(info);
    emit rvmChanged();
}

void
Si2600Controller::applySnapshotLimit()
{
    core().setSnapshotLimit(std::max(1, preferences().getMaxSnapshots()));
}

bool
Si2600Controller::saveWorkspaceAsync()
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
        core().hibernateAsync(true, false);
        return true;

    } catch (const std::exception &e) {

        m_savingWorkspace = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the workspace."), e.what());
        return false;
    }
}

QUrl
Si2600Controller::saveAsUrl() const
{
    // A machine without an RVM is named after the game
    auto name = getName();
    if (name.isEmpty()) name = m_mediaController->title();
    if (name.isEmpty()) name = "Atari 2600";

    return proposeSaveAsUrl(rvm ? rvm->path : std::filesystem::path(), name, getReadOnly());
}

bool
Si2600Controller::saveAsAsync(const QUrl &url)
{
    if (busy()) return false;

    try {

        const auto path = prepareSaveAs(url, rvm ? rvm->path : std::filesystem::path());

        m_savingAs = true;
        setStatus(tr("Saving virtual machine..."));
        emit busyChanged();

        /* The core creates the new RVM and switches to it, which it reports by
         * RVM_CHANGED. Success and failure are reported by HIBERNATED (see
         * hibernateDidFinish).
         */
        core().saveVmAsAsync(path);
        return true;

    } catch (const std::exception &e) {

        m_savingAs = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the virtual machine."), e.what());
        return false;
    }
}

bool
Si2600Controller::saveSnapshotAsync()
{
    if (busy()) return false;

    // The core deletes the oldest snapshot itself. Ask the user first if the preferences say so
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
        core().saveSnapshotAsync(Compressor::LZ4);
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
Si2600Controller::snapshotDidSave(std::exception_ptr exception)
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
Si2600Controller::browseSnapshots()
{
    try {

        if (!rvm) throw utl::IOError(utl::IOError::DIR_NOT_FOUND, "snapshots");
        const auto folder = rvm->path / RVMFile::snapshotDir;
        std::filesystem::create_directories(folder);

        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdWString(folder.wstring())))) {
            emit showError(tr("Failed to open the snapshot folder."), QString::fromStdString(folder.string()));
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to open the snapshot folder."), e.what());
    }
}

void
Si2600Controller::revertSnapshot()
{
    qCDebug(siLog) << "Reverting to latest snapshot...";

    auto *info = rvm ? rvm->manifest.lookupLatestSnapshot() : nullptr;

    if (!info) {

        emit showError(tr("Failed to load the snapshot."), tr("This virtual machine has no snapshots yet."));
        return;
    }

    // The outcome is reported by SNAPSHOT_RESTORED
    core().loadSnapshotAsync(info->uuid);
}

void
Si2600Controller::shrinkSnapshotStorage(int count)
{
    // Delete the oldest snapshots (the list is ordered newest first)
    try {

        while (rvm && rvm->manifest.numSnapshots() > count) {

            auto *oldest = rvm->manifest.lookupSnapshot(rvm->manifest.numSnapshots() - 1);
            if (!oldest) break;

            core().removeSnapshot(oldest->uuid);
            refreshRVM();
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to delete a snapshot."), e.what());
    }
}

void
Si2600Controller::rpcReceive(const string &payload)
{
    if (payload.empty()) return;

    // Surface all received RPC traffic in the logger window as debug output.
    qCDebug(siLog).noquote() << "RPC recv:" << payload;

    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(payload));
    if (!doc.isObject()) return;

    const QJsonObject rpc = doc.object();
    const QString method = rpc["method"].toString();

    if (method == "prefsChanged") {

        // Re-read the changed settings group from the shared file.
        preferences().reloadGroup(rpc["params"].toString());

    } else if (method == "raise") {

        // The Hub found this instance already running and wants its window
        // brought to the front instead of launching a second one.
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
Si2600Controller::provideMetrics(int port)
{
    const auto state = core().remoteManager.getInfo().promInfo.state;

    if (state == SrvState::LISTENING || state == SrvState::CONNECTED) {

        const QJsonObject rpc {
            { "jsonrpc", "2.0" },
            { "method", "metricsPort" },
            { "params", m_configController->promServerPort() }
        };
        const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

        try {
            core().sendRpc(packet.toStdString());
        } catch (const std::exception &exc) {
            qCWarning(siLog).noquote() << "Failed to report the metrics port:" << exc.what();
        }

    } else if (!m_configController->promServerEnable() || state == SrvState::INVALID) {

        m_configController->setPromServerPort(port);
        m_configController->setPromServerEnable(true);
    }
}

void
Si2600Controller::powerOnOrOff()
{
    isPoweredOn() ? core().powerOffAsync() : run();
}

void
Si2600Controller::run()
{
    try {

        core().runAsync();

    } catch (const std::exception &e) {

        emit showError(tr("The emulator refuses to run."), e.what());
    }
}

void
Si2600Controller::pause()
{
    core().pauseAsync();
}

void
Si2600Controller::reset()
{
    core().hardResetAsync();
    run();
}

void
Si2600Controller::softReset()
{
    core().softResetAsync();
}

void
Si2600Controller::brk()
{
    core().breakAsync();
}

void
Si2600Controller::stepOver()
{
    if (isPaused()) core().stepOverAsync();
}

void
Si2600Controller::stepInto()
{
    if (isPaused()) core().stepIntoAsync();
}

void
Si2600Controller::stepCycle()
{
    if (isPaused()) core().stepCycleAsync();
}

void
Si2600Controller::finishLine()
{
    if (isPaused()) core().finishLineAsync();
}

void
Si2600Controller::finishFrame()
{
    if (isPaused()) core().finishFrameAsync();
}

void
Si2600Controller::toggleWarp()
{
    auto always = Warp(m_configController->warpMode()) == Warp::ALWAYS;
    m_configController->setWarpMode(int(always ? Warp::NEVER : Warp::ALWAYS));
}

void
Si2600Controller::setSwitch(PanelSwitch s, bool value)
{
    core().setSwitchAsync(s, value);
    m_infoIsDirty = true;
}

void
Si2600Controller::pressButton(PanelSwitch s)
{
    setSwitch(s, true);
    QTimer::singleShot(100, this, [this, s] { setSwitch(s, false); });
}

void
Si2600Controller::toggleSwitch(PanelSwitch s)
{
    setSwitch(s, !core().getSwitch(s));
}

void
Si2600Controller::setRenderer(Si2600Renderer *ptr)
{
    if (m_renderer != ptr) {

        m_renderer = ptr;
        emit rendererChanged();
    }
}

void
Si2600Controller::setRetroShell(bool value)
{
    if (m_retroShell != value) {

        m_retroShell = value;
        updateKeyboardCapture();
        emit retroShellChanged();
    }
}

void
Si2600Controller::setDebugPanel(bool value)
{
    if (m_debugPanel != value) {

        m_debugPanel = value;
        emit debugPanelChanged();
    }
}

void
Si2600Controller::setFormat(int value)
{
    if (m_format != value) {

        m_format = value;
        emit formatChanged();

        // The values of this option match the values of m_format
        core().setAsync(Opt::DASM_NUMBERS, value);

        refreshInspectors();
    }
}

void
Si2600Controller::refreshInspectors()
{
    for (auto *child : findChildren<Si2600InspectorController *>(Qt::FindDirectChildrenOnly)) {
        if (child->isActive()) child->refresh();
    }
}

void
Si2600Controller::updateKeyboardCapture()
{
    /* The machine gets the keyboard if the window is active and RetroShell is
     * closed. Otherwise, a typed command would control the console, too.
     */
    const bool capture = m_window && m_window->isActive() && !m_retroShell;

    // The window won't see the release of a key that is still held down
    if (inputManager.getCaptureKeyboard() && !capture) releaseHeldKeys();

    inputManager.setCaptureKeyboard(capture);
}

QString
Si2600Controller::getRetroShellText() const
{
    return QString::fromStdString(core().shellText());
}

int
Si2600Controller::getCursorPos() const
{
    return int(core().shellCursor());
}

void
Si2600Controller::pressRetroShellKey(int key, int modifiers, const QString &text)
{
    const bool shift = modifiers & Qt::ShiftModifier;
    const bool ctrl  = modifiers & Qt::ControlModifier;

    auto rsKey = [&]() -> std::optional<RSKey> {

        if (ctrl) {

            switch (key) {

                case Qt::Key_A: return RSKey::HOME;
                case Qt::Key_E: return RSKey::END;
                case Qt::Key_K: return RSKey::CUT;
                default:        break;
            }
        }
        switch (key) {

            case Qt::Key_Up:        return RSKey::UP;
            case Qt::Key_Down:      return RSKey::DOWN;
            case Qt::Key_Left:      return RSKey::LEFT;
            case Qt::Key_Right:     return RSKey::RIGHT;
            case Qt::Key_PageUp:    return RSKey::PAGE_UP;
            case Qt::Key_PageDown:  return RSKey::PAGE_DOWN;
            case Qt::Key_Home:      return RSKey::HOME;
            case Qt::Key_End:       return RSKey::END;
            case Qt::Key_Backspace: return RSKey::BACKSPACE;
            case Qt::Key_Delete:    return RSKey::DEL;
            case Qt::Key_Return:
            case Qt::Key_Enter:     return RSKey::RETURN;
            case Qt::Key_Tab:
            case Qt::Key_Backtab:   return RSKey::TAB;
            default:                return { };
        }
    };

    if (key == Qt::Key_Escape) {
        setRetroShell(false);
    } else if (auto k = rsKey()) {
        core().pressAsync(*k, shift || key == Qt::Key_Backtab);
    } else if (!text.isEmpty()) {
        core().pressAsync(text.toUtf8().at(0));
    }

    m_retroShellIsDirty = true;
}

ControlPortDevice
Si2600Controller::connectedDevice(int port) const
{
    return ControlPortDevice(core().get(Opt::PORT_DEVICE, port));
}

void
Si2600Controller::keyEvent(QKeyEvent *event, bool down)
{
    switch (event->key()) {

        case Qt::Key_F1: holdSwitch(PanelSwitch::SELECT, down); return;
        case Qt::Key_F2: holdSwitch(PanelSwitch::RESET, down); return;
        case Qt::Key_F3: if (down) toggleColor(); return;
        case Qt::Key_F4: if (down) toggleDifficultyA(); return;
        case Qt::Key_F5: if (down) toggleDifficultyB(); return;

        default:
            break;
    }

    // Four rows of three keys. The number pad operates the right keypad.
    static const QMap<int, KeypadKey> left = {

        { Qt::Key_1, KeypadKey::KEY_1 }, { Qt::Key_2, KeypadKey::KEY_2 }, { Qt::Key_3, KeypadKey::KEY_3 },
        { Qt::Key_Q, KeypadKey::KEY_4 }, { Qt::Key_W, KeypadKey::KEY_5 }, { Qt::Key_E, KeypadKey::KEY_6 },
        { Qt::Key_A, KeypadKey::KEY_7 }, { Qt::Key_S, KeypadKey::KEY_8 }, { Qt::Key_D, KeypadKey::KEY_9 },
        { Qt::Key_Y, KeypadKey::KEY_STAR }, { Qt::Key_Z, KeypadKey::KEY_STAR },
        { Qt::Key_X, KeypadKey::KEY_0 }, { Qt::Key_C, KeypadKey::KEY_HASH }
    };
    static const QMap<int, KeypadKey> right = {

        { Qt::Key_7, KeypadKey::KEY_1 }, { Qt::Key_8, KeypadKey::KEY_2 }, { Qt::Key_9, KeypadKey::KEY_3 },
        { Qt::Key_4, KeypadKey::KEY_4 }, { Qt::Key_5, KeypadKey::KEY_5 }, { Qt::Key_6, KeypadKey::KEY_6 },
        { Qt::Key_1, KeypadKey::KEY_7 }, { Qt::Key_2, KeypadKey::KEY_8 }, { Qt::Key_3, KeypadKey::KEY_9 },
        { Qt::Key_0, KeypadKey::KEY_STAR }, { Qt::Key_Period, KeypadKey::KEY_0 }, { Qt::Key_Comma, KeypadKey::KEY_0 },
        { Qt::Key_Enter, KeypadKey::KEY_HASH }
    };

    const int port = event->modifiers() & Qt::KeypadModifier ? 1 : 0;
    const auto &map = port ? right : left;

    if (auto it = map.constFind(event->key()); it != map.constEnd()) {
        if (connectedDevice(port) == ControlPortDevice::KEYPAD) {

            core().keypadAsync(port, *it, down);
            down ? (void)m_heldKeypadKeys.insert({ port, *it }) : (void)m_heldKeypadKeys.erase({ port, *it });
        }
    }
}

void
Si2600Controller::holdSwitch(PanelSwitch s, bool down)
{
    setSwitch(s, down);
    down ? (void)m_heldSwitches.insert(s) : (void)m_heldSwitches.erase(s);
}

void
Si2600Controller::releaseHeldKeys()
{
    for (auto s : std::exchange(m_heldSwitches, {})) setSwitch(s, false);
    for (auto [port, key] : std::exchange(m_heldKeypadKeys, {})) core().keypadAsync(port, key, false);
}

void
Si2600Controller::capsLock(bool state)
{
    if (preferences().getCapsLockAction() == 1) {
        m_configController->setWarpMode(int(state ? Warp::ALWAYS : Warp::NEVER));
    }
}

void
Si2600Controller::mouseDxDy(int port, u64 timestamp, float dx, float dy)
{
    // 500 points turn the knob from one end to the other
    if (connectedDevice(port) == ControlPortDevice::PADDLES) core().movePaddleAsync(port, 0, dx / 250.0);
}

void
Si2600Controller::shakeDetected()
{
    if (preferences().getReleaseMouseByShaking()) {
        inputManager.setCaptureMouse(false);
    }
}

void
Si2600Controller::mouseButton(int port, u64 timestamp, int button, bool down)
{
    switch (connectedDevice(port)) {

        case ControlPortDevice::PADDLES:

            core().paddleButtonAsync(port, button == 0 ? 0 : 1, down);
            break;

        case ControlPortDevice::JOYSTICK:

            core().joystickAsync(port, down ? GamePadAction::PRESS_FIRE : GamePadAction::RELEASE_FIRE);
            break;

        default:
            break;
    }
}

void
Si2600Controller::joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5])
{
    auto bits = [](bool s[5]) { return u8(s[0] | s[1] << 1 | s[2] << 2 | s[3] << 3 | s[4] << 4); };

    switch (connectedDevice(port)) {

        case ControlPortDevice::PADDLES:

            // The knobs are turned by movePaddles()
            if (state[4] != prev[4]) core().paddleButtonAsync(port, 0, state[4]);
            break;

        case ControlPortDevice::JOYSTICK:

            core().joystickStateAsync(port, bits(state), bits(prev));
            break;

        default:
            break;
    }
}

void
Si2600Controller::movePaddles()
{
    if (!isRunning()) return;

    for (int port = 0; port < 2; port++) {

        auto &state = inputManager.portState(port);

        // It takes about a second to turn the knob from one end to the other
        if (state.joy[2] != state.joy[3] && connectedDevice(port) == ControlPortDevice::PADDLES) {
            core().movePaddleAsync(port, 0, state.joy[3] ? 0.03 : -0.03);
        }
    }
}

void
Si2600Controller::warpToCenter()
{
    if (m_window) QCursor::setPos(m_window->mapToGlobal(QPoint(m_window->width() / 2, m_window->height() / 2)));
}

void
Si2600Controller::linkAudioSink(QAudioSink *sink, QAudioFormat &format)
{
    core().setAsync(Opt::HOST_SAMPLE_RATE, format.sampleRate());

    sink->start([](QSpan<float> buffer) {
        core().copyInterleaved(buffer.data(), buffer.size() / 2);
    });
}

void
Si2600Controller::setInfoMessage(const QString &message)
{
    if (m_infoMessage == message) return;

    m_infoMessage = message;
    emit infoMessageChanged();
}

QString
Si2600Controller::pauseReason(const Message &msg)
{
    auto hex = [](u16 addr) { return QString("$%1").arg(QString::number(addr, 16).toUpper(), 4, '0'); };

    switch (msg.type) {

        case Msg::STEP:                 return tr("Step completed");
        case Msg::EOL_REACHED:          return tr("End of line reached");
        case Msg::EOF_REACHED:          return tr("End of frame reached");
        case Msg::BREAKPOINT_REACHED:   return tr("Breakpoint reached at %1").arg(hex(msg.cpu.pc));

        // The core reports the accessing instruction, not the watched address
        case Msg::WATCHPOINT_REACHED:   return tr("Watchpoint reached (PC = %1)").arg(hex(msg.cpu.pc));

        case Msg::CPU_JAMMED:           return tr("CPU jammed");

        case Msg::BEAMTRAP_REACHED: {

            // The message has no payload. A single trap tells the position.
            auto &traps = core().logicAnalyzer.beamtraps;
            auto trap = traps.elements() == 1 ? traps.guardNr(0) : std::nullopt;
            if (!trap) return tr("Beam trap reached");
            return tr("Beam trap reached at (%1,%2)").arg(trap->addr >> 16).arg(trap->addr & 0xFFFF);
        }

        default:
            return "";
    }
}

void
Si2600Controller::process(const Message &msg, const std::string &attachment, std::exception_ptr exception)
{
    switch (msg.type) {

        case Msg::CONFIG:

            /* The panels show what the core holds, so the refresh also drops a
             * rejected value. This is an internal error, which only goes to the log.
             */
            m_configIsDirty = true;
            m_infoIsDirty = true;
            if (exception) logConfigError(msg.config, exception);
            break;

        case Msg::SHADER_SETTING:

            m_shaderIsDirty = true;
            break;

        case Msg::MON_SETTING:
        case Msg::PORT_DEVICE:

            m_configIsDirty = true;
            break;

        case Msg::VIDEO_FORMAT:

            if (m_renderer) m_renderer->updateVideoFormat();
            m_configIsDirty = true;
            m_infoIsDirty = true;
            break;

        case Msg::POWER:

            if (!msg.value) setInfoMessage("");
            setState(msg.value ? VMState::PAUSED : VMState::OFF);
            m_infoIsDirty = true;
            break;

        case Msg::RUN:

            setInfoMessage("");
            setState(VMState::RUNNING);
            m_infoIsDirty = true;
            break;

        case Msg::PAUSE:

            setState(VMState::PAUSED);
            m_infoIsDirty = true;
            break;

        case Msg::SHUTDOWN:

            setState(VMState::HALTED);
            break;

        case Msg::ABORT:

            qApp->exit(int(msg.value));
            break;

        case Msg::MUTE:

            m_infoController->setMute(msg.value != 0);
            break;

        case Msg::GUARD_UPDATED:

            emit guardsChanged();
            break;

        case Msg::RESET:
        case Msg::WARP:
        case Msg::TRACK:

            m_infoIsDirty = true;
            break;

        case Msg::STEP:
        case Msg::EOL_REACHED:
        case Msg::EOF_REACHED:
        case Msg::BREAKPOINT_REACHED:
        case Msg::WATCHPOINT_REACHED:
        case Msg::BEAMTRAP_REACHED:

            setInfoMessage(pauseReason(msg));
            break;

        case Msg::CPU_JAMMED:

            setInfoMessage(pauseReason(msg));
            m_infoIsDirty = true;
            break;

        case Msg::SNAPSHOT_SAVED:

            snapshotDidSave(exception);
            break;

        case Msg::HIBERNATED:

            hibernateDidFinish(exception);
            break;

        case Msg::RVM_CHANGED:
        case Msg::RVM_UPDATED:

            refreshRVM();
            break;

        case Msg::SRV_STATE:

            // Refreshes the server states of the statusbar and the config panel
            m_infoIsDirty = true;
            break;

        case Msg::SRV_RECEIVE:

            // Only the RPC server talks to the Hub. The others serve their own clients.
            if (msg.value == i64(ServerType::RPC)) rpcReceive(attachment);
            break;

        case Msg::SRV_SEND:

            if (msg.value == i64(ServerType::RPC)) qCDebug(siLog).noquote() << "RPC: Sent" << attachment;
            break;

        case Msg::SNAPSHOT_RESTORED:
        case Msg::WORKSPACE_LOADED:

            // Snapshots of the RVM are restored asynchronously
            if (exception) emit showError(tr("Failed to load the snapshot."), errorText(exception));

            // The number format belongs to the app
            core().setAsync(Opt::DASM_NUMBERS, m_format);

            m_mediaController->refresh();
            m_configIsDirty = true;
            m_infoIsDirty = true;
            break;

        case Msg::CRT_ATTACHED:

            // All failures are reported here, including those of a config script
            if (exception) emit showError(tr("Failed to attach the cartridge."), errorText(exception));

            m_mediaController->refresh();
            m_configIsDirty = true;
            m_infoIsDirty = true;
            break;

        case Msg::RSH_CLOSE:

            setRetroShell(false);
            break;

        case Msg::RSH_UPDATE:
        case Msg::RSH_SWITCH:
        case Msg::RSH_WAIT:
        case Msg::RSH_DONE:
        case Msg::RSH_ERROR:

            m_retroShellIsDirty = true;
            break;

        case Msg::QUEUE_FULL:

            qCWarning(siLog) << "The command queue is full. Commands are dropped.";
            break;

        default:
            break;
    }
}

void
Si2600Controller::logConfigError(const ConfigMsg &cfg, std::exception_ptr exception)
{
    const QString detail = cfg.option < 0 ?
        QStringLiteral("configuration scheme") :
        QString::fromUtf8(OptEnum::key(Opt(cfg.option))) + " = " + QString::number(cfg.value) +
        (cfg.id >= 0 ? " (component " + QString::number(cfg.id) + ")" : QString());

    qCWarning(siLog).noquote() << "Failed to change the configuration." << detail + ": " + errorText(exception);
}

void
Si2600Controller::tick()
{
    if (m_retroShellIsDirty) {

        m_retroShellIsDirty = false;
        emit retroShellTextChanged();
    }

    if (m_configIsDirty) {

        m_configIsDirty = false;
        emit m_configController->configChanged();
    }

    if (m_shaderIsDirty) {

        m_shaderIsDirty = false;
        m_shaderModel->setPairs(core().shaderSettings.get());
    }

    if (m_infoIsDirty) {

        m_infoIsDirty = false;
        m_infoController->refresh();

        // Show the result of a step without delay
        refreshInspectors();
    }

    m_activityController->update();
    m_cpuController->tick();
    m_memoryController->tick();
    m_piaController->tick();
    m_tiaController->tick();
    m_audioController->tick();
    m_xrayController->tick();
    m_logicAnalyzerController->tick();
    m_eventController->tick();
}
