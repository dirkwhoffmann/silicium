// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "C64Controller.h"
#include "SiC64Renderer.h"
#include "Logger.h"
#include "OpenRoms.h"
#include "AppController.h"
#include "Preferences.h"
#include "SleepGuard.h"
#include "Images/ImageError.h"
#include "Roms/RomManager.h"
#include "utl/abilities/Hashable.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QCursor>
#include <QDesktopServices>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QStandardPaths>
#include <fstream>
#include <exception>

using namespace vc64;
using retro::vault::ImageError;
using retro::vault::SnapshotInfo;
using retro::vault::Platform;

// Receives messages from the emulator thread and marshals them onto the GUI thread
static void
process(const void *listener, const Message msg, std::exception_ptr exception)
{
    /* Nothing to marshal onto once the application is gone.
     *
     * main() detaches the core on aboutToQuit, so this should not be
     * reached -- but the cost of being wrong is a crash report on the
     * user's screen, and the check is one comparison on a path that is
     * already crossing a thread boundary. QMetaObject::invokeMethod()
     * reads the receiver's thread data, which does not survive
     * ~QCoreApplication.
     */
    if (!QCoreApplication::instance()) return;

    auto *con = static_cast<C64Controller *>(const_cast<void *>(listener));

    // Process message on the GUI thread
    QMetaObject::invokeMethod(con, [con, msg, exception, att = std::string(msg.str ? msg.str : "")] {
        con->process(msg, att, exception);
    }, Qt::QueuedConnection);
}

C64Controller::C64Controller()
{
    LogTask task("Creating C64Controller...");

    // Keep the mouseCaptured/keyboardCaptured properties in sync with the
    // input manager, which owns the actual capture state.
    connect(&inputManager, &InputManager::captureMouseChanged,    this, &C64Controller::captureChanged);
    connect(&inputManager, &InputManager::captureKeyboardChanged, this, &C64Controller::captureChanged);

    m_configController    = make_unique<SiC64ConfigController>(this);
    m_infoController      = make_unique<SiC64InfoController>(this);
    m_activityController  = make_unique<SiC64ActivityController>(this);
    m_keyboardController  = make_unique<SiC64KeyboardController>(this);
    m_eventController     = make_unique<SiC64EventController>(this);
    m_ciaController       = make_unique<SiC64CIAController>(this);
    m_xrayController      = make_unique<SiC64XRayController>(this);
    m_cpuController       = make_unique<SiC64CPUController>(this);
    m_memoryController    = make_unique<SiC64MemoryController>(this);
    m_vicController       = make_unique<SiC64VICController>(this);
    m_sidController       = make_unique<SiC64SIDController>(this);
    m_mediaController     = make_unique<C64MediaController>(this);

    /* The window is handed this controller and nothing else, so what the
     * ones above report -- a disk that will not insert, a ROM that will not
     * load -- would otherwise have no listener. Every one of them is a child
     * of ours, so adopting them all keeps a new one from being forgotten.
     */
    for (auto *child : findChildren<Controller *>(Qt::FindDirectChildrenOnly)) {
        adopt(child);
    }
}

void
C64Controller::setFormat(int value)
{
    if (m_format != value) {

        m_format = value;
        emit formatChanged();

        // The disassembler reads its number format straight from the
        // DASM_NUMBERS config option, whose values (0 = hex, 1 = hex padded,
        // 2 = decimal, 3 = decimal padded) line up with m_format.
        m_configController->setDasmNumbers(value);

        // Reformat any inspector panels that are currently showing
        m_eventController->refresh();
        m_ciaController->refresh();
        m_cpuController->refresh();
        m_memoryController->refresh();
        m_vicController->refresh();
        m_sidController->refresh();
    }
}

C64Controller &
C64Controller::instance()
{
    static C64Controller controller;
    return controller;
}

VirtualC64 &
C64Controller::core()
{
    static VirtualC64 core;
    return core;
}

void
C64Controller::initialize()
{
    // Registering the listener and starting the emulator thread happen together
    core().launch(this, ::process);

    // Point RomManager at the Rom library and scan it once. Nothing but this
    // class and SiC64ConfigController::copyToLibrary() ever write here, so
    // there's nothing to watch for and nothing that would need a rescan later.
    auto romDir = romLibraryDir();
    QDir().mkpath(romDir);
    installOpenRomFiles(romDir);

    auto &romManager = retro::vault::RomManager::shared();
    romManager.addFolder(fs::path(romDir.toStdString()));
    romManager.scanFolders();
}

QString
C64Controller::romLibraryDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/roms/c64";
}

void
C64Controller::installOpenRomFiles(const QString &dir)
{
    auto write = [&](const unsigned char *data, utl::isize size) {

        auto fnv = utl::Hashable::fnv64((const utl::u8 *)data, size);
        auto path = fs::path(dir.toStdString()) / (QString::number(fnv, 16).toStdString() + ".rom");

        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out.write((const char *)data, size);
    };

    write(basic_generic, sizeof(basic_generic));
    write(chargen_openroms, sizeof(chargen_openroms));
    write(kernel_generic, sizeof(kernel_generic));
}

bool
C64Controller::getReadOnly() const
{
    return capsule ? capsule->isReadOnly() : false;
}

QString
C64Controller::getUUID() const
{
    return capsule ? QString::fromStdString(capsule->getManifest().uuid.toString()) : "";
}

QString
C64Controller::getName() const
{
    return capsule ? QString::fromStdString(capsule->getManifest().name) : "";
}

bool
C64Controller::parseArguments(const QCoreApplication &app)
{
    /* SiC64 [options] [capsule]
     *
     * Positional arguments:
     *   capsule            Capsule to load.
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
    parser.setApplicationDescription("SiC64 - Commodore 64 emulator");
    const QCommandLineOption helpOption = parser.addHelpOption();
    parser.addPositionalArgument("capsule", "The capsule to load.");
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

    const QStringList positionalArgs = parser.positionalArguments();
    const QString capsulePath = positionalArgs.isEmpty() ? QString() : positionalArgs.first();

    execCommands.clear();
    for (const QString &command : parser.values(execOption)) {
        printf("Argument: %s\n", command.toStdString().c_str());
        execCommands.push_back(command.toStdString());
    }

    printf("Capsule: %s\n", capsulePath.toStdString().c_str());

    if (capsulePath.isEmpty()) {
        errorMessage = "No capsule specified";
        qCWarning(siLog).noquote() << errorMessage;
        return false;
    }

    try {

        capsule = make_unique<CapsuleFile>(capsulePath.toStdString());
        return true;

    } catch (std::exception &e) {

        errorMessage = QString::fromUtf8(e.what());
        qCWarning(siLog).noquote() << "Failed to open capsule:" << errorMessage;
        return false;
    }
}

void
C64Controller::start()
{
    qCDebug(siLog) << "Starting C64Controller...";
}

void
C64Controller::stop()
{
    qCDebug(siLog) << "Stopping C64Controller...";
}

void
C64Controller::setState(VMState state)
{
    if (m_state != state) {

        m_state = state;
        emit stateChanged();
    }
}

bool
C64Controller::mouseCaptured()
{
    return inputManager.getCaptureMouse();
}

bool
C64Controller::keyboardCaptured()
{
    return inputManager.getCaptureKeyboard();
}

void
C64Controller::captureMouse()
{
    inputManager.setCaptureMouse(true);
}

void
C64Controller::releaseMouse()
{
    inputManager.setCaptureMouse(false);
}

void
C64Controller::attachWindow(QQuickWindow *window)
{
    m_window = window;
    inputManager.setCaptureWindow(window);
    if (!m_window) return;

    if (m_window->isSceneGraphInitialized()) {
        qCDebug(siLog) << "windowDidOpen() (scene graph already initialized)";
        windowDidOpen();

    } else {
        connect(m_window, &QQuickWindow::sceneGraphInitialized, this, [this]() {
            qCDebug(siLog) << "windowDidOpen()";
            windowDidOpen();
        });
    }

    connect(m_window, &QObject::destroyed, this, [this]() {
        qCDebug(siLog) << "windowDidClose()";
        windowDidClose();
    });

    connect(m_window, &QQuickWindow::activeChanged, this, [this]() {
        updateKeyboardCapture();
    });

    updateKeyboardCapture();
}

void
C64Controller::updateKeyboardCapture()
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
    inputManager.setCaptureKeyboard(m_window && m_window->isActive() && !m_retroShell);
}

void
C64Controller::setRetroShell(bool value)
{
    if (m_retroShell != value) {

        m_retroShell = value;
        updateKeyboardCapture();
        emit retroShellChanged();
    }
}

void
C64Controller::setDebugPanel(bool value)
{
    if (m_debugPanel != value) {

        m_debugPanel = value;
        emit debugPanelChanged();
    }
}

void
C64Controller::warpToCenter()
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
C64Controller::getRetroShellText()
{
    return QString::fromStdString(core().retroShell.text());
}

int
C64Controller::getCursorPos()
{
    const auto &info = core().retroShell.getInfo();
    return (int)info.cursorRel;
}

void
C64Controller::pressRetroShellKey(int key, int modifiers, const QString &text)
{
    const bool shift = modifiers & Qt::ShiftModifier;
    const bool ctrl  = modifiers & Qt::ControlModifier;

    if (ctrl) {

        switch (key) {

            case Qt::Key_A: core().retroShell.press(RSKey::HOME, shift); return;
            case Qt::Key_E: core().retroShell.press(RSKey::END, shift); return;
            case Qt::Key_K: core().retroShell.press(RSKey::CUT, shift); return;
            default:        break;
        }
    }

    switch (key) {

        case Qt::Key_Up:        core().retroShell.press(RSKey::UP, shift); break;
        case Qt::Key_Down:      core().retroShell.press(RSKey::DOWN, shift); break;
        case Qt::Key_Left:      core().retroShell.press(RSKey::LEFT, shift); break;
        case Qt::Key_Right:     core().retroShell.press(RSKey::RIGHT, shift); break;
        case Qt::Key_PageUp:    core().retroShell.press(RSKey::PAGE_UP, shift); break;
        case Qt::Key_PageDown:  core().retroShell.press(RSKey::PAGE_DOWN, shift); break;
        case Qt::Key_Home:      core().retroShell.press(RSKey::HOME, shift); break;
        case Qt::Key_End:       core().retroShell.press(RSKey::END, shift); break;
        case Qt::Key_Backspace: core().retroShell.press(RSKey::BACKSPACE, shift); break;
        case Qt::Key_Delete:    core().retroShell.press(RSKey::DEL, shift); break;
        case Qt::Key_Return:    core().retroShell.press(RSKey::RETURN, shift); break;
        case Qt::Key_Enter:     core().retroShell.press(RSKey::RETURN, shift); break;
        case Qt::Key_Tab:       core().retroShell.press(RSKey::TAB, shift); break;
        case Qt::Key_Backtab:   core().retroShell.press(RSKey::TAB, true); break;
        case Qt::Key_Escape:    setRetroShell(false); break;

        default:
            if (!text.isEmpty()) {
                char c = text.toUtf8().at(0);
                core().retroShell.press(c);
            }
            break;
    }

    m_retroShellIsDirty = true;
}

void
C64Controller::windowDidOpen()
{
    // Power on the emulator
    core().c64.installOpenRoms();

    // A corrupted capsule can throw here. This runs inside a Qt signal handler
    // (see attachWindow()), and Qt does not tolerate an exception escaping
    // one, so the failure must be caught here rather than left to propagate.
    try {

        core().c64.loadWorkspace(*capsule);

    } catch (const std::exception &e) {

        showError("Failed to load workspace.", e.what());
    }

    core().powerOnAsync();

    for (const auto &command : execCommands) {

        qCDebug(siLog).noquote() << "Executing command: '" << command << "'";
        core().retroShell.execScriptAsync(command);
    }

    // Start the renderer
    startRenderer();

    // Setup to receive input events
    inputManager.setDelegate(this);

    // Setup the audio backend
    m_audio.setDelegate(this);
    m_audio.start();
}

void
C64Controller::windowDidClose()
{
    stopRenderer();

    inputManager.removeDelegate(this);

    m_audio.removeDelegate(this);
    m_audio.stop();

    // Halt the emulator thread. The core itself is a static singleton (see
    // core()), so unlike OldC64Controller::windowDidClose() -- which deletes
    // its per-VM core -- we stop it rather than destroy it.
    core().halt();
}

void
C64Controller::setRenderer(SiC64Renderer *ptr)
{
    if (m_renderer != ptr) {

        m_renderer = ptr;
        emit rendererChanged();
    }
}

void
C64Controller::startRenderer()
{
    if (m_renderer) m_renderer->start();
}

void
C64Controller::stopRenderer()
{
    if (m_renderer) m_renderer->stop();
}

bool
C64Controller::detectShakeDxDy(float dx, float dy)
{
    return core().controlPort1.mouse.detectShakeDxDy(dx, dy);
}

void
C64Controller::shakeDetected()
{
    if (preferences().getReleaseMouseByShaking()) {
        inputManager.setCaptureMouse(false);
    }
}

void
C64Controller::keyDown(QKeyEvent *event, KeyModifier modifiers)
{
    if (keyboardCaptured()) {
        m_keyboardController->keyDown(event, modifiers);
    }
}

void
C64Controller::keyUp(QKeyEvent *event, KeyModifier modifiers)
{
    if (keyboardCaptured()) {
        m_keyboardController->keyUp(event, modifiers);
    }
}

void
C64Controller::keyCombo(KeyCombo combo, int count)
{
    if (mouseCaptured()) {
        m_keyboardController->keyCombo(combo, count);
    }
}

void
C64Controller::capsLock(bool state)
{
    switch (preferences().getCapsLockAction()) {

        case 1:
            m_configController->setWarpMode(int(state ? Warp::ALWAYS : Warp::NEVER));
            break;

        default:
            break;
    }
}

void
C64Controller::mouseDxDy(int port, u64 timestamp, float dx, float dy)
{
    auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;

    cp.mouse.setDxDy(dx, dy);
}

void
C64Controller::mouseButton(int port, u64 timestamp, int button, bool down)
{
    auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;
    auto action = button == 0 ? GamePadAction::PRESS_LEFT : GamePadAction::PRESS_RIGHT;

    cp.mouse.trigger(action);
}

void
C64Controller::joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5])
{
    auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;

    cp.joystick.trigger({ state[0], state[1], state[2], state[3], state[4] },
                        { prev[0], prev[1], prev[2], prev[3], prev[4] });
}

void
C64Controller::linkAudioSink(QAudioSink *sink, QAudioFormat &format)
{
    auto sampleRate = format.sampleRate();
    m_configController->setHostSampleRate(sampleRate);

    sink->start([this](QSpan<float> buffer) {

        const int sampleCount = buffer.size() / 2;
        core().audioPort.copyInterleaved(buffer.data(), sampleCount);
    });
}

void
C64Controller::run()
{
    try {
        core().runAsync();
    } catch (const std::exception &e) {
        showError("The emulator refuses to run.", e.what());
    }
}

void
C64Controller::pause()
{
    core().pauseAsync();
}

void
C64Controller::reset()
{
    core().hardResetAsync();
    core().runAsync();
}

void
C64Controller::powerOn()
{
    try {
        core().runAsync();
    } catch (const std::exception &e) {
        showError("The emulator refuses to power on.", e.what());
    }
}

void
C64Controller::powerOff()
{
    core().powerOffAsync();
}

void
C64Controller::stopAndGo()
{
    if (core().isRunning()) {
        core().pauseAsync();
    } else {
        core().runAsync();
    }
}

void
C64Controller::softReset()
{
    core().softResetAsync();
}

void
C64Controller::brk()
{
    core().putAsync(Cmd::CPU_BRK);
}

void
C64Controller::step(const std::function<void()> &action)
{
    try {

        action();

    } catch (const vc64::CoreError &e) {

        // Stepping while the emulator is running is a harmless misclick
        if (e.payload != vc64::CoreError::RUNNING) {
            showError(tr("The emulator refuses to step."), e.what());
        }

    } catch (const std::exception &e) {

        showError(tr("The emulator refuses to step."), e.what());
    }
}

void
C64Controller::stepOver()
{
    step([] { core().stepOver(); });
}

void
C64Controller::stepInto()
{
    step([] { core().stepInto(); });
}

void
C64Controller::stepCycle()
{
    step([] { core().stepCycle(); });
}

void
C64Controller::finishLine()
{
    step([] { core().finishLine(); });
}

void
C64Controller::finishFrame()
{
    step([] { core().finishFrame(); });
}

void
C64Controller::toggleWarp()
{
    // Ported from the Mac app's warpAction(_:) -- cycles the warp mode
    // AUTO -> NEVER -> ALWAYS -> AUTO.
    switch (Warp(m_configController->warpMode())) {

        case Warp::AUTO:   m_configController->setWarpMode(int(Warp::NEVER));  break;
        case Warp::NEVER:  m_configController->setWarpMode(int(Warp::ALWAYS)); break;
        case Warp::ALWAYS: m_configController->setWarpMode(int(Warp::AUTO));   break;
    }
}

void
C64Controller::hibernate(bool hibernateSnapshot, bool hibernateWorkspace)
{
    /* The emulator thread reports each part as it is done (see
     * workspaceDidSave, snapshotDidSave) and the whole at the end (see
     * hibernateDidFinish). hibernated() is emitted when that has been dealt
     * with, however it went, and at once if there is nothing to do.
     */
    if (hibernateSnapshot && !makeRoomForSnapshot(true)) hibernateSnapshot = false;

    if (busy() || (!hibernateSnapshot && !hibernateWorkspace)) {

        emit hibernated();
        return;
    }

    try {

        m_hibernating = true;
        setStatus(tr("Hibernating..."));
        m_savingWorkspace = hibernateWorkspace;
        m_savingSnapshot = hibernateSnapshot;
        emit busyChanged();

        core().c64.hibernateAsync(*capsule, hibernateSnapshot, hibernateWorkspace);

    } catch (const std::exception &e) {

        m_hibernating = m_savingWorkspace = m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();

        showError(tr("Failed to hibernate."), e.what());
        emit hibernated();
    }
}

void
C64Controller::hibernateDidFinish(std::exception_ptr exception)
{
    if (!m_hibernating) return;

    // Parts that were not reached because of an error are still marked
    m_hibernating = m_savingWorkspace = m_savingSnapshot = false;
    setStatus({});
    emit busyChanged();

    if (exception) showError(tr("Failed to hibernate."), errorText(exception));

    emit hibernated();
}

bool
C64Controller::isSnapshotStorageFull() const
{
    return capsule && capsule->getManifest().numSnapshots() >= preferences().getMaxSnapshots();
}

bool
C64Controller::makeRoomForSnapshot()
{
    return makeRoomForSnapshot(preferences().getAutoDeleteSnapshots());
}

bool
C64Controller::makeRoomForSnapshot(bool autoDelete)
{
    /* The snapshot storage is full: make room, or ask the user if snapshots
     * may not be deleted without being asked. Hibernation passes true, as it
     * runs on quit, where a dialog would have nowhere to go.
     */
    const int limit = preferences().getMaxSnapshots();

    if (capsule->getManifest().numSnapshots() < limit) return true;

    if (!autoDelete) {

        emit snapshotLimitReached();
        return false;
    }
    shrinkSnapshotStorage(limit - 1);
    return true;
}

bool
C64Controller::saveWorkspaceAsync()
{
    if (busy()) return false;

    try {

        m_savingWorkspace = true;
        setStatus(tr("Saving workspace..."));
        emit busyChanged();

        // The core replaces the workspace and updates the manifest itself
        core().c64.saveWorkspaceAsync(*capsule);
        return true;

    } catch (const std::exception &e) {

        m_savingWorkspace = false;
        setStatus({});
        emit busyChanged();
        showError(tr("Failed to save the workspace."), e.what());
        return false;
    }
}

void
C64Controller::workspaceDidSave(std::exception_ptr exception)
{
    // The core reports this for the synchronous save, too; only ours counts
    if (!m_savingWorkspace) return;

    m_savingWorkspace = false;
    if (!m_hibernating) setStatus({});
    emit busyChanged();

    if (exception) {

        showError(tr("Failed to save the workspace."), errorText(exception));
        return;
    }

    emit workspaceSaved();
    notifyPersist();
    notifyCapsuleChanged("workspace");
}

bool
C64Controller::saveSnapshotAsync()
{
    if (!makeRoomForSnapshot()) return false;

    if (busy()) return false;

    try {

        m_savingSnapshot = true;
        setStatus(tr("Saving snapshot..."));
        emit busyChanged();

        // The core adds the snapshot to the manifest itself
        core().c64.saveSnapshotAsync(*capsule, Compressor::LZ4);
        return true;

    } catch (const std::exception &e) {

        m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();
        showError(tr("Failed to save the snapshot."), e.what());
        return false;
    }
}

void
C64Controller::snapshotDidSave(std::exception_ptr exception)
{
    // The core reports this for the synchronous save, too; only ours counts
    if (!m_savingSnapshot) return;

    m_savingSnapshot = false;
    if (!m_hibernating) setStatus({});
    emit busyChanged();

    if (exception) {

        showError(tr("Failed to save the snapshot."), errorText(exception));
        return;
    }

    if (auto *info = capsule->getManifest().lookupLatestSnapshot()) {

        const auto uuid = QString::fromStdString(info->uuid.toString());

        notifyPersist();
        emit snapshotSaved(uuid);
        notifyCapsuleChanged("snapshot", uuid);
    }
}

void
C64Controller::browseSnapshots()
{
    try {

        const auto folder = capsule->root() / CapsuleFile::snapshotDir;
        fs::create_directories(folder);

        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdWString(folder.wstring())))) {
            showError("Failed to open the snapshot folder.", QString::fromStdString(folder.string()));
        }

    } catch (const std::exception &e) {

        showError("Failed to open the snapshot folder.", e.what());
    }
}

void
C64Controller::revertSnapshot()
{
    qCDebug(siLog) << "Reverting to latest snapshot...";

    /* "Latest" deliberately spans both pools: lookupLatestSnapshot() weighs
     * the newest auto snapshot against the newest user one and hands back
     * whichever is more recent. Reverting means going back to the last state
     * that was captured, not the last one the user captured by hand.
     */
    auto *info = capsule->getManifest().lookupLatestSnapshot();

    if (!info) {

        showError("Failed to load snapshot.", "This virtual machine has no snapshots yet.");
        return;
    }

    /* Hand off to the path the Hub drives when it asks for one snapshot by
     * name: it resolves the UUID to a file, reports a missing one, and wraps
     * the load itself. Nothing to add here but the choice of snapshot.
     */
    loadSnapshot(info->uuid);
}

void
C64Controller::shrinkSnapshotStorage(int count)
{
    // Drops the oldest entries first (see SnapshotPool::shrink)
    capsule->getManifest().snapshots.shrink(count);
}

void
C64Controller::reportState(VMState state)
{
    setState(state);

    // Report the new state to the Hub as a JSON-RPC notification (a request
    // without an "id", so the Hub must not reply). The packet travels
    // through the RPC server's stdio transport, i.e., it is written to
    // stdout where the Hub picks it up. If the RPC server is not up (yet),
    // the packet is dropped silently; the state is re-announced once the
    // server connects (see Msg::SRV_STATE).
    const QJsonObject rpc {
        { "jsonrpc", "2.0" },
        { "method", "vmState" },
        { "params", VMStateEnum::key(state) }
    };
    const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

    // Never let a reporting hiccup escape: reportState() is called from the
    // middle of the power-on sequence, and an exception thrown here would
    // skip the rest of it (see didPowerOn).
    try {

        core().remoteManager.send(ServerType::RPC, packet.toStdString());

    } catch (std::exception &exc) {

        qCWarning(siLog).noquote() << "Failed to report state:" << exc.what();
    }
}

void
C64Controller::notifyCapsuleChanged(const QString &kind, const QString &uuid)
{
    // An object payload (like notifyFatalError's) rather than a bare string:
    // for a snapshot save the Hub wants to know *which* snapshot appeared, so
    // it can bring it on screen instead of only reloading the manifest.
    QJsonObject params { { "kind", kind } };
    if (!uuid.isEmpty()) params["uuid"] = uuid;

    // Same fire-and-forget JSON-RPC notification pattern as reportState's
    // "vmState" packet (no "id", so the Hub must not reply).
    const QJsonObject rpc {
        { "jsonrpc", "2.0" },
        { "method", "capsuleChanged" },
        { "params", params }
    };
    const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

    core().remoteManager.send(ServerType::RPC, packet.toStdString());
}

void
C64Controller::notifyPersist()
{
    /* Tell the Hub the machine changed under it.
     *
     * Our own persist() has already written the manifest and the assets, so
     * the tree on disk is complete. But when the Hub launched us it opened
     * the same machine, and the manifest it holds is now older than the one
     * we just wrote (see Manifest::generation) -- it has to reload before it
     * describes the machine to anyone.
     *
     * Sent unconditionally: started standalone there is no Hub listening and
     * the packet goes nowhere, which is exactly right -- nobody else is
     * holding a stale view of this machine.
     */
    const QJsonObject rpc {
        { "jsonrpc", "2.0" },
        { "method", "persist" }
    };
    const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

    core().remoteManager.send(ServerType::RPC, packet.toStdString());
}

void
C64Controller::notifyFatalError(const QString &title, const QString &text)
{
    // Same fire-and-forget notification pattern as the packets above, but
    // with an object payload -- the Hub needs both halves of the message.
    const QJsonObject rpc {
        { "jsonrpc", "2.0" },
        { "method", "fatalError" },
        { "params", QJsonObject { { "title", title }, { "text", text } } }
    };
    const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

    // Never throw from here: this is the last thing that happens on a path
    // that has already gone wrong, and losing the report is better than
    // replacing it with a second failure.
    try {

        core().remoteManager.send(ServerType::RPC, packet.toStdString());

    } catch (std::exception &exc) {

        qCWarning(siLog).noquote() << "Failed to report fatal error:" << exc.what();
    }
}

void
C64Controller::didPowerOn()
{
    // Announcing the state to the Hub and refreshing the ROM info is
    // bookkeeping. It used to share a try block with the run() call below, so
    // a throw from either of them skipped "release brakes" and left the
    // machine powered on but never started -- which looks exactly like "the
    // emulator doesn't power up", and silently so, because showFatalError has
    // no receiver anywhere in the app.
    try {

        reportState(VMState::PAUSED);
        m_configController->queryRoms();

    } catch (const std::exception &e) {

        qCWarning(siLog).noquote() << "Power-on bookkeeping failed:" << e.what();
    }

    // Release brakes
    try {

        core().runAsync();

    } catch (const std::exception &e) {

        qCCritical(siLog).noquote() << "Failed to power on the virtual machine:" << e.what();
        emit showFatalError("Failed to power on the virtual machine.", e.what());
    }
}

void
C64Controller::didPowerOff()
{
    SleepGuard::allowSleep();
    reportState(VMState::OFF);
}

void
C64Controller::didRun()
{
    if (preferences().getPreventSleepWhileRunning()) SleepGuard::preventSleep();
    reportState(VMState::RUNNING);
}

void
C64Controller::didPause()
{
    SleepGuard::allowSleep();
    reportState(VMState::PAUSED);
}

void
C64Controller::didShutdown()
{
    SleepGuard::allowSleep();
    reportState(VMState::HALTED);
}

void
C64Controller::process(const Message &msg, const string &attachment, std::exception_ptr exception)
{
    auto value = [&msg]() -> int { return static_cast<int>(msg.value); };

    switch (msg.type) {

        case Msg::WORKSPACE_SAVED: {

            workspaceDidSave(exception);
            break;
        }

        case Msg::SNAPSHOT_SAVED: {

            snapshotDidSave(exception);
            break;
        }

        case Msg::HIBERNATED: {

            hibernateDidFinish(exception);
            break;
        }

        case Msg::QUEUE_FULL: {

            qCWarning(siLog) << "The command queue is full. Commands are dropped.";
            break;
        }

        case Msg::CONFIG: {

            m_configIsDirty = true;
            m_infoIsDirty = true;

            // The panels show what the core holds, so the refresh also drops a
            // rejected value. Tell the user why it was not applied.
            if (exception) {
                reportConfigError(msg.config, exception);
            }
            break;
        }

        case Msg::POWER: {

            msg.value ? didPowerOn() : didPowerOff();
            m_infoIsDirty = true;
            break;
        }

        case Msg::RUN: {

            didRun();
            m_infoIsDirty = true;
            break;
        }

        case Msg::PAUSE: {

            didPause();
            m_infoIsDirty = true;
            break;
        }

        case Msg::STEP: {

            emit cpuStateChanged();
        }

        case Msg::EOL_REACHED:
        case Msg::EOF_REACHED: {

            break;
        }

        case Msg::RESET: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::SHUTDOWN: {

            didShutdown();
            break;
        }

        case Msg::ABORT: {

            qInfo() << "Aborting with exit code" << value();
            qApp->exit(value());
            break;
        }

        case Msg::WARP: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::TRACK:
        case Msg::MUTE: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::EASTER_EGG: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::RSH_CLOSE:
        case Msg::RSH_UPDATE:
        case Msg::RSH_SWITCH:
        case Msg::RSH_DEBUGGER:
        case Msg::RSH_WAIT:
        case Msg::RSH_DONE:
        case Msg::RSH_ERROR: {

            m_retroShellIsDirty = true;
            break;
        }

        case Msg::GUARD_UPDATED:
        case Msg::BREAKPOINT_REACHED:
        case Msg::WATCHPOINT_REACHED:
        case Msg::CPU_JUMPED: {

            break;
        }

        case Msg::CPU_JAMMED: {

            // The jammed state is now polled from CPUInfo::jammed; just
            // trigger a refresh so the statusbar picks it up promptly.
            m_infoIsDirty = true;
            break;
        }

        case Msg::VIDEO_FORMAT: {

            break;
        }

        case Msg::SER_BUSY:
        case Msg::SER_IDLE: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::MON_SETTING: {

            // Monitor options bypass Msg::CONFIG, so flag them here to keep
            // the config controller's properties (and the renderer's texture
            // cutout) in sync.
            m_configIsDirty = true;
            break;
        }

        case Msg::DRIVE_CONNECT:
        case Msg::DRIVE_POWER:
        case Msg::DRIVE_POWER_SAVE:
        case Msg::DRIVE_READ:
        case Msg::DRIVE_WRITE:
        case Msg::DRIVE_LED:
        case Msg::DRIVE_MOTOR:
        case Msg::DRIVE_STEP:
        case Msg::DISK_INSERT:
        case Msg::DISK_EJECT:
        case Msg::DISK_PROTECTED:
        case Msg::DISK_MODIFIED:
        case Msg::FILE_FLASHED: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::VC1530_CONNECT:
        case Msg::VC1530_TAPE:
        case Msg::VC1530_PLAY:
        case Msg::VC1530_MOTOR:
        case Msg::VC1530_COUNTER: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::CRT_ATTACHED: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::KB_PRESS: {

            m_keyboardController->kbChanged(value(), true);
            break;
        }

        case Msg::KB_RELEASE: {

            m_keyboardController->kbChanged(value(), false);
            break;
        }

        case Msg::KB_LOCK:
        case Msg::KB_UNLOCK: {

            m_infoIsDirty = true;
            break;
        }

        case Msg::SHAKING: {

            break;
        }

        case Msg::SNAPSHOT_TAKEN:
        case Msg::SNAPSHOT_RESTORED: {

            break;
        }

        case Msg::WORKSPACE_LOADED: {

            break;
        }

        case Msg::XRAY: {

            break;
        }

        case Msg::ALARM:
        case Msg::RS232:
        case Msg::RS232_IN:
        case Msg::RS232_OUT: {

            break;
        }

        case Msg::SRV_STATE: {

            // Refresh the statusbar's server indicator on any state change.
            m_infoIsDirty = true;

            // Re-announce the current state once a client connects. State
            // changes that occurred before the RPC server came up (e.g.,
            // the initial power-on sequence) were dropped, so the Hub
            // would be out of sync otherwise.
            if (SrvState(msg.value) == SrvState::CONNECTED) reportState(getState());
            break;
        }

        case Msg::SRV_RECEIVE: {

            /* 'attachment', not msg.str: the message crossed a thread
             * boundary (see ::process above), and msg.str still points into
             * the emulator thread's copy of the packet, which is long gone
             * by the time this runs. The marshalling lambda copied it into
             * 'attachment' for exactly this reason.
             */
            rpcReceive(attachment);
            break;
        }

        case Msg::SRV_SEND: {

            rpcSend(attachment);
            break;
        }

        default: {

            break;
        }
    }
}

void
C64Controller::reportConfigError(const vc64::ConfigMsg &cfg, std::exception_ptr exception)
{
    const QString detail = cfg.option < 0 ?
        tr("configuration scheme") :
        QString::fromUtf8(vc64::OptEnum::key(vc64::Opt(cfg.option))) + " = " + QString::number(cfg.value) +
        (cfg.id >= 0 ? " (" + tr("component") + " " + QString::number(cfg.id) + ")" : QString());

    showError(tr("Failed to change the configuration."), detail + ": " + errorText(exception));
}

void
C64Controller::rpcReceive(const string &payload)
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

    } else if (method == "loadSnapshot") {

        try {

            loadSnapshot(utl::UUID::fromString(rpc["params"].toString().toStdString()));

        } catch (const std::exception &e) {

            // A malformed UUID in a packet must not take the app down
            qCWarning(siLog).noquote() << "Invalid loadSnapshot request:" << e.what();
        }

    } else if (method == "capsuleChanged") {

        /* The Hub rewrote our capsule (see HubController::notifyCapsuleChanged).
         * Only the manifest is re-read: what the Hub changes is bookkeeping,
         * and a full reload() would clear and refill the working folder this
         * machine is running from. Files the manifest no longer mentions are
         * swept by the next persist().
         */
        try {

            capsule->readManifest();
            qCDebug(siLog) << "Reloaded manifest:" << capsule->getManifest().numSnapshots() << "snapshot(s)";

        } catch (const std::exception &e) {

            qCWarning(siLog).noquote() << "Failed to re-read the capsule manifest:" << e.what();
        }
    }
}

void
C64Controller::rpcSend(const string &payload)
{
    if (payload.empty()) return;

    // Surface all sent RPC traffic in the logger window as debug output.
    qCDebug(siLog).noquote() << "RPC: Sent" << payload;
}

void
C64Controller::loadSnapshot(const utl::UUID &uuid)
{
    auto *info = capsule->getManifest().lookupSnapshot(uuid);

    if (!info) {

        showError("Failed to load snapshot.", "The requested snapshot could not be found.");
        return;
    }

    try {

        auto path = capsule->root() / CapsuleFile::snapshotDir / info->binary;
        core().c64.loadSnapshot(path);

    } catch (const std::exception &e) {

        showError("Failed to load snapshot.", e.what());
    }
}

void
C64Controller::update()
{
    if (m_retroShellIsDirty) {

        emit retroShellTextChanged();
        m_retroShellIsDirty = false;
    }

    if (m_configIsDirty) {

        emit m_configController->configChanged();
        m_configIsDirty = false;
    }

    if (m_infoIsDirty) {

        m_infoController->refresh();
        m_infoIsDirty = false;
        emit m_mediaController->driveStateChanged();
    }
}