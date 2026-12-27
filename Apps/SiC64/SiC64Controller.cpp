// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiC64Controller.h"
#include "SiC64Renderer.h"
#include "Logger.h"
#include "OpenRoms.h"
#include "AppController.h"
#include "MachineFactory.h"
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

    auto *con = static_cast<SiC64Controller *>(const_cast<void *>(listener));

    // Process message on the GUI thread
    QMetaObject::invokeMethod(con, [con, msg, exception, att = std::string(msg.str ? msg.str : "")] {
        con->process(msg, att, exception);
    }, Qt::QueuedConnection);
}

SiC64Controller::SiC64Controller()
{
    LogTask task("Creating SiC64Controller...");

    // Keep the mouseCaptured/keyboardCaptured properties in sync with the
    // input manager, which owns the actual capture state.
    connect(&inputManager, &InputManager::captureMouseChanged,    this, &SiC64Controller::captureChanged);
    connect(&inputManager, &InputManager::captureKeyboardChanged, this, &SiC64Controller::captureChanged);
    connect(&m_tickTimer, &QTimer::timeout, this, &SiC64Controller::tick);

    m_configController    = make_unique<SiC64ConfigController>(this);
    m_infoController      = make_unique<SiC64InfoController>(this);
    m_activityController  = make_unique<SiC64ActivityController>(this);
    m_keyboardController  = make_unique<SiC64KeyboardController>(this);
    m_eventController     = make_unique<SiC64EventController>(this);
    m_ciaController       = make_unique<SiC64CIAController>(this);
    m_xrayController      = make_unique<SiC64XRayController>(this);
    m_logicAnalyzerController = make_unique<SiC64LogicAnalyzerController>(this);
    m_cpuController       = make_unique<SiC64CPUController>(this);
    m_memoryController    = make_unique<SiC64MemoryController>(this);
    m_vicController       = make_unique<SiC64VICController>(this);
    m_sidController       = make_unique<SiC64SIDController>(this);
    m_mediaController     = make_unique<SiC64MediaController>(this);

    // Store the shader settings in the core when the user changes them
    m_shaderModel = make_unique<ShaderModel>(this);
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
SiC64Controller::setFormat(int value)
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

SiC64Controller &
SiC64Controller::instance()
{
    static SiC64Controller controller;
    return controller;
}

VirtualC64 &
SiC64Controller::core()
{
    static VirtualC64 core;
    return core;
}

void
SiC64Controller::initialize()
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
SiC64Controller::romLibraryDir()
{
    return AppController::romLibraryDir(Platform::C64);
}

void
SiC64Controller::installOpenRomFiles(const QString &dir)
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
SiC64Controller::getReadOnly() const
{
    return rvm ? rvm->manifest.isReadOnly() : false;
}

QString
SiC64Controller::getUUID() const
{
    return rvm ? QString::fromStdString(rvm->manifest.uuid.toString()) : "";
}

QString
SiC64Controller::getName() const
{
    return rvm ? QString::fromStdString(rvm->manifest.name) : "";
}

bool
SiC64Controller::parseArguments(const QCoreApplication &app)
{
    /* SiC64 [options] [files...]
     *
     * Positional arguments:
     *   files          RVM to load, or media (disks, tapes, cartridges,
     *                  programs) to run in a new machine, which is set up by
     *                  the quick start setting. Without files, the new machine
     *                  has no media (see MachineFactory::machineForArguments).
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
    parser.addPositionalArgument("files", "The virtual machine (.rvm) to load, or media (.d64, .tap, .crt, .prg, ...) to run in a new one.", "[files...]");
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
    for (const QString &command : parser.values(execOption)) {
        printf("Argument: %s\n", command.toStdString().c_str());
        execCommands.push_back(command.toStdString());
    }

    try {

        // Without a machine, run a new one set up by the quick start setting
        auto path = MachineFactory::machineForArguments(Platform::C64, parser.positionalArguments());

        // Opened here to check it. The core opens it again (see windowDidOpen).
        RVMFile file(path);
        rvm = vc64::RVMInfo { file.root(), file.getManifest() };
        return true;

    } catch (std::exception &e) {

        errorMessage = MachineFactory::argumentsFailure(parser.positionalArguments());
        errorDetails = QString::fromUtf8(e.what());
        qCWarning(siLog).noquote() << errorMessage << errorDetails;
        return false;
    }
}

void
SiC64Controller::start()
{
    qCDebug(siLog) << "Starting SiC64Controller...";
}

void
SiC64Controller::stop()
{
    qCDebug(siLog) << "Stopping SiC64Controller...";
}

void
SiC64Controller::setState(VMState state)
{
    if (m_state != state) {

        m_state = state;
        emit stateChanged();
    }
}

bool
SiC64Controller::mouseCaptured()
{
    return inputManager.getCaptureMouse();
}

bool
SiC64Controller::keyboardCaptured()
{
    return inputManager.getCaptureKeyboard();
}

void
SiC64Controller::captureMouse()
{
    inputManager.setCaptureMouse(true);
}

void
SiC64Controller::releaseMouse()
{
    inputManager.setCaptureMouse(false);
}

void
SiC64Controller::attachWindow(QQuickWindow *window)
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
SiC64Controller::updateKeyboardCapture()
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
    if (keyboardCaptured() && !capture) core().keyboard.releaseAll();

    inputManager.setCaptureKeyboard(capture);
}

void
SiC64Controller::setRetroShell(bool value)
{
    if (m_retroShell != value) {

        m_retroShell = value;
        updateKeyboardCapture();
        emit retroShellChanged();
    }
}

void
SiC64Controller::setDebugPanel(bool value)
{
    if (m_debugPanel != value) {

        m_debugPanel = value;
        emit debugPanelChanged();
    }
}

void
SiC64Controller::warpToCenter()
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
SiC64Controller::getRetroShellText()
{
    return QString::fromStdString(core().retroShell.text());
}

int
SiC64Controller::getCursorPos()
{
    const auto &info = core().retroShell.getInfo();
    return (int)info.cursorRel;
}

void
SiC64Controller::pressRetroShellKey(int key, int modifiers, const QString &text)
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
SiC64Controller::windowDidOpen()
{
    // Pass on the initial number format
    core().setAsync(Opt::DASM_NUMBERS, m_format);

    // Power on the emulator
    core().c64.installOpenRoms();

    // A corrupted RVM can throw here. This runs inside a Qt signal handler
    // (see attachWindow()), and Qt does not tolerate an exception escaping
    // one, so the failure must be caught here rather than left to propagate.
    try {

        /* The core takes the RVM over. It loads the workspace, saves
         * snapshots into the RVM, tells the Hub whenever it is written, and
         * serves the Hub's requests to restore one of its snapshots.
         */
        applySnapshotLimit();
        core().c64.loadVm(rvm->path);
        refreshRVM();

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

    // About once per frame
    m_tickTimer.start(16);
}

void
SiC64Controller::windowDidClose()
{
    SleepGuard::allowSleep(this);

    m_tickTimer.stop();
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
SiC64Controller::setRenderer(SiC64Renderer *ptr)
{
    if (m_renderer != ptr) {

        m_renderer = ptr;
        emit rendererChanged();
    }
}

void
SiC64Controller::startRenderer()
{
    if (m_renderer) m_renderer->start();
}

void
SiC64Controller::stopRenderer()
{
    if (m_renderer) m_renderer->stop();
}

void
SiC64Controller::shakeDetected()
{
    if (preferences().getReleaseMouseByShaking()) {
        inputManager.setCaptureMouse(false);
    }
}

void
SiC64Controller::keyDown(QKeyEvent *event, KeyModifier modifiers)
{
    if (keyboardCaptured()) {
        m_keyboardController->keyDown(event, modifiers);
    }
}

void
SiC64Controller::keyUp(QKeyEvent *event, KeyModifier modifiers)
{
    if (keyboardCaptured()) {
        m_keyboardController->keyUp(event, modifiers);
    }
}

void
SiC64Controller::keyCombo(KeyCombo combo, int count)
{
    if (keyboardCaptured()) {
        m_keyboardController->keyCombo(combo, count);
    }
}

void
SiC64Controller::capsLock(bool state)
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
SiC64Controller::mouseDxDy(int port, u64 timestamp, float dx, float dy)
{
    auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;

    cp.mouse.setDxDy(dx, dy);
}

void
SiC64Controller::mouseButton(int port, u64 timestamp, int button, bool down)
{
    auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;

    if (button == 0) {
        cp.mouse.trigger(down ? GamePadAction::PRESS_LEFT : GamePadAction::RELEASE_LEFT);
    } else {
        cp.mouse.trigger(down ? GamePadAction::PRESS_RIGHT : GamePadAction::RELEASE_RIGHT);
    }
}

void
SiC64Controller::joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5])
{
    auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;

    cp.joystick.trigger({ state[0], state[1], state[2], state[3], state[4] },
                        { prev[0], prev[1], prev[2], prev[3], prev[4] });
}

void
SiC64Controller::linkAudioSink(QAudioSink *sink, QAudioFormat &format)
{
    auto sampleRate = format.sampleRate();
    m_configController->setHostSampleRate(sampleRate);

    sink->start([this](QSpan<float> buffer) {

        const int sampleCount = buffer.size() / 2;
        core().audioPort.copyInterleaved(buffer.data(), sampleCount);
    });
}

void
SiC64Controller::run()
{
    try {
        core().runAsync();
    } catch (const std::exception &e) {
        showError("The emulator refuses to run.", e.what());
    }
}

void
SiC64Controller::pause()
{
    core().pauseAsync();
}

void
SiC64Controller::reset()
{
    core().hardResetAsync();
    run();
}

void
SiC64Controller::powerOn()
{
    try {
        core().runAsync();
    } catch (const std::exception &e) {
        showError("The emulator refuses to power on.", e.what());
    }
}

void
SiC64Controller::powerOff()
{
    core().powerOffAsync();
}

void
SiC64Controller::softReset()
{
    core().softResetAsync();
}

void
SiC64Controller::brk()
{
    core().putAsync(Cmd::CPU_BRK);
}

void
SiC64Controller::step(const std::function<void()> &action)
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
SiC64Controller::stepOver()
{
    step([] { core().stepOver(); });
}

void
SiC64Controller::stepInto()
{
    step([] { core().stepInto(); });
}

void
SiC64Controller::stepCycle()
{
    step([] { core().stepCycle(); });
}

void
SiC64Controller::finishLine()
{
    step([] { core().finishLine(); });
}

void
SiC64Controller::finishFrame()
{
    step([] { core().finishFrame(); });
}

void
SiC64Controller::toggleWarp()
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
SiC64Controller::hibernate(bool hibernateSnapshot, bool hibernateWorkspace)
{
    /* The emulator thread reports the snapshot as soon as it is saved (see
     * snapshotDidSave) and the whole at the end (see hibernateDidFinish). hibernated() is emitted when that has been dealt
     * with, however it went, and at once if there is nothing to do. A full
     * snapshot storage loses its oldest snapshot without asking, as this
     * runs on quit, where a dialog would have nowhere to go.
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
        core().c64.hibernateAsync(hibernateWorkspace, hibernateSnapshot);

    } catch (const std::exception &e) {

        m_hibernating = m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();

        showError(tr("Failed to hibernate."), e.what());
        emit hibernated();
    }
}

void
SiC64Controller::hibernateDidFinish(std::exception_ptr exception)
{
    if (!m_hibernating) {

        // A workspace save has ended (see saveWorkspaceAsync). The core has told the Hub already.
        if (m_savingWorkspace) {

            m_savingWorkspace = false;
            setStatus({});
            emit busyChanged();
            if (exception) showError(tr("Failed to save the workspace."), errorText(exception));
        }

        // The same for "Save As" (see saveAsAsync)
        if (m_savingAs) {

            m_savingAs = false;
            setStatus({});
            emit busyChanged();

            if (exception) {
                showError(tr("Failed to save the virtual machine."), errorText(exception));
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

    if (exception) showError(tr("Failed to hibernate."), errorText(exception));

    emit hibernated();
}

bool
SiC64Controller::isSnapshotStorageFull() const
{
    return rvm && rvm->manifest.numSnapshots() >= preferences().getMaxSnapshots();
}

void
SiC64Controller::refreshRVM()
{
    if (auto info = core().c64.getRVMInfo()) rvm = std::move(info);
    emit rvmChanged();
}

void
SiC64Controller::applySnapshotLimit()
{
    core().c64.setSnapshotLimit(std::max(1, preferences().getMaxSnapshots()));
}

bool
SiC64Controller::makeRoomForSnapshot()
{
    return makeRoomForSnapshot(preferences().getAutoDeleteSnapshots());
}

bool
SiC64Controller::makeRoomForSnapshot(bool autoDelete)
{
    // The core makes room itself. Ask the user first if the preferences say so.
    if (!isSnapshotStorageFull() || autoDelete) return true;

    emit snapshotLimitReached();
    return false;
}

bool
SiC64Controller::saveWorkspaceAsync()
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
        core().c64.saveVmAsync();
        return true;

    } catch (const std::exception &e) {

        m_savingWorkspace = false;
        setStatus({});
        emit busyChanged();
        showError(tr("Failed to save the workspace."), e.what());
        return false;
    }
}

QUrl
SiC64Controller::saveAsUrl() const
{
    return proposeSaveAsUrl(rvm ? rvm->path : fs::path(), getName(), getReadOnly());
}

bool
SiC64Controller::saveAsAsync(const QUrl &url)
{
    if (busy()) return false;

    try {

        const auto path = prepareSaveAs(url, rvm ? rvm->path : fs::path());

        m_savingAs = true;
        setStatus(tr("Saving virtual machine..."));
        emit busyChanged();

        /* The core creates the new RVM and switches to it, which it reports by
         * RVM_CHANGED. Success and failure are reported by HIBERNATED (see
         * hibernateDidFinish).
         */
        core().c64.saveVmAsAsync(path);
        return true;

    } catch (const std::exception &e) {

        m_savingAs = false;
        setStatus({});
        emit busyChanged();
        showError(tr("Failed to save the virtual machine."), e.what());
        return false;
    }
}

bool
SiC64Controller::saveSnapshotAsync()
{
    if (!makeRoomForSnapshot()) return false;

    if (busy()) return false;

    try {

        m_savingSnapshot = true;
        setStatus(tr("Saving snapshot..."));
        emit busyChanged();

        // The core adds the snapshot to the manifest itself
        applySnapshotLimit();
        core().c64.saveSnapshotAsync(Compressor::LZ4);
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
SiC64Controller::snapshotDidSave(std::exception_ptr exception)
{
    // The core reports every snapshot saved into the RVM (e.g., from RetroShell); only ours counts
    if (!m_savingSnapshot) return;

    m_savingSnapshot = false;
    if (!m_hibernating) setStatus({});
    emit busyChanged();

    if (exception) {

        showError(tr("Failed to save the snapshot."), errorText(exception));
        return;
    }

    // The core has told the Hub already
    refreshRVM();
    if (auto *info = rvm->manifest.lookupLatestSnapshot()) {

        emit snapshotSaved(QString::fromStdString(info->uuid.toString()));
    }
}

void
SiC64Controller::browseSnapshots()
{
    try {

        if (!rvm) throw utl::IOError(utl::IOError::DIR_NOT_FOUND, "snapshots");
        const auto folder = rvm->path / RVMFile::snapshotDir;
        fs::create_directories(folder);

        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdWString(folder.wstring())))) {
            showError("Failed to open the snapshot folder.", QString::fromStdString(folder.string()));
        }

    } catch (const std::exception &e) {

        showError("Failed to open the snapshot folder.", e.what());
    }
}

void
SiC64Controller::revertSnapshot()
{
    qCDebug(siLog) << "Reverting to latest snapshot...";

    /* "Latest" deliberately spans both pools: lookupLatestSnapshot() weighs
     * the newest auto snapshot against the newest user one and hands back
     * whichever is more recent. Reverting means going back to the last state
     * that was captured, not the last one the user captured by hand.
     */
    auto *info = rvm ? rvm->manifest.lookupLatestSnapshot() : nullptr;

    if (!info) {

        showError("Failed to load snapshot.", "This virtual machine has no snapshots yet.");
        return;
    }

    /* Hand off to the core, which also serves the Hub when it asks for one
     * snapshot by name: it resolves the UUID to a file and reports a missing
     * one. Nothing to add here but the choice of snapshot.
     */
    loadSnapshot(info->uuid);
}

void
SiC64Controller::shrinkSnapshotStorage(int count)
{
    // Delete the oldest snapshots (the list is ordered newest first)
    try {

        while (rvm && rvm->manifest.numSnapshots() > count) {

            auto *oldest = rvm->manifest.lookupSnapshot(rvm->manifest.numSnapshots() - 1);
            if (!oldest) break;

            core().c64.removeSnapshot(oldest->uuid);
            refreshRVM();
        }

    } catch (const std::exception &e) {

        showError(tr("Failed to delete a snapshot."), e.what());
    }
}

void
SiC64Controller::notifyFatalError(const QString &title, const QString &text)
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
SiC64Controller::didPowerOn()
{
    // Updating the state and refreshing the ROM info is bookkeeping. It used to share a try block with the run() call below, so
    // a throw from either of them skipped "release brakes" and left the
    // machine powered on but never started -- which looks exactly like "the
    // emulator doesn't power up", and silently so, because showFatalError has
    // no receiver anywhere in the app.
    try {

        setState(VMState::PAUSED);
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
SiC64Controller::didPowerOff()
{
    setInfoMessage("");
    SleepGuard::allowSleep(this);
    setState(VMState::OFF);
}

void
SiC64Controller::didRun()
{
    setInfoMessage("");
    if (preferences().getPreventSleepWhileRunning()) SleepGuard::preventSleep(this);
    setState(VMState::RUNNING);
}

void
SiC64Controller::didPause()
{
    SleepGuard::allowSleep(this);
    setState(VMState::PAUSED);
}

void
SiC64Controller::didShutdown()
{
    SleepGuard::allowSleep(this);
    setState(VMState::HALTED);
}

void
SiC64Controller::setInfoMessage(const QString &message)
{
    if (m_infoMessage == message) return;

    m_infoMessage = message;
    emit infoMessageChanged();
}

QString
SiC64Controller::pauseReason(const Message &msg)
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
SiC64Controller::process(const Message &msg, const string &attachment, std::exception_ptr exception)
{
    auto value = [&msg]() -> int { return static_cast<int>(msg.value); };

    switch (msg.type) {

        case Msg::SNAPSHOT_SAVED: {

            snapshotDidSave(exception);
            break;
        }

        case Msg::HIBERNATED: {

            hibernateDidFinish(exception);
            break;
        }

        case Msg::RVM_CHANGED:
        case Msg::RVM_UPDATED: {

            // The RVM was written, or the Hub has changed its manifest
            refreshRVM();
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
            // rejected value. This is an internal error, which only goes to the log.
            if (exception) {
                logConfigError(msg.config, exception);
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
            setInfoMessage(pauseReason(msg));
            break;
        }

        case Msg::EOL_REACHED:
        case Msg::EOF_REACHED: {

            setInfoMessage(pauseReason(msg));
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

        case Msg::RSH_CLOSE: {

            setRetroShell(false);
            break;
        }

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

            emit guardsChanged();
            break;

        case Msg::BREAKPOINT_REACHED:
        case Msg::WATCHPOINT_REACHED:
        case Msg::BEAMTRAP_REACHED: {

            setInfoMessage(pauseReason(msg));
            break;
        }

        case Msg::CPU_JUMPED: {

            break;
        }

        case Msg::CPU_JAMMED: {

            setInfoMessage(pauseReason(msg));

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

        case Msg::SHADER_SETTING:

            m_shaderIsDirty = true;
            break;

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

        case Msg::SNAPSHOT_RESTORED: {

            // Snapshots are restored asynchronously (see loadSnapshot)
            if (exception) showError("Failed to load snapshot.", errorText(exception));

            // The snapshot may contain other settings and Roms
            m_configController->queryRoms();
            m_configIsDirty = true;
            m_infoIsDirty = true;

            // The number format belongs to the app
            core().setAsync(Opt::DASM_NUMBERS, m_format);
            break;
        }

        case Msg::WORKSPACE_LOADED: {

            // The number format belongs to the app
            core().setAsync(Opt::DASM_NUMBERS, m_format);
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
            // (The core re-announces the VM state to a connecting client.)
            m_infoIsDirty = true;
            break;
        }

        case Msg::SRV_RECEIVE: {

            /* 'attachment', not msg.str: the message crossed a thread
             * boundary (see ::process above), and msg.str still points into
             * the emulator thread's copy of the packet, which is long gone
             * by the time this runs. The marshalling lambda copied it into
             * 'attachment' for exactly this reason.
             */
            // Only the RPC server talks to the Hub. The others serve their own clients.
            if (msg.value == i64(ServerType::RPC)) rpcReceive(attachment);
            break;
        }

        case Msg::SRV_SEND: {

            if (msg.value == i64(ServerType::RPC)) rpcSend(attachment);
            break;
        }

        default: {

            break;
        }
    }
}

void
SiC64Controller::logConfigError(const vc64::ConfigMsg &cfg, std::exception_ptr exception)
{
    const QString detail = cfg.option < 0 ?
        QStringLiteral("configuration scheme") :
        QString::fromUtf8(vc64::OptEnum::key(vc64::Opt(cfg.option))) + " = " + QString::number(cfg.value) +
        (cfg.id >= 0 ? " (component " + QString::number(cfg.id) + ")" : QString());

    qCWarning(siLog).noquote() << "Failed to change the configuration." << detail + ": " + errorText(exception);
}

void
SiC64Controller::rpcReceive(const string &payload)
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
SiC64Controller::provideMetrics(int port)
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
            core().remoteManager.send(ServerType::RPC, packet.toStdString());
        } catch (const std::exception &exc) {
            qCWarning(siLog).noquote() << "Failed to report the metrics port:" << exc.what();
        }

    } else if (!m_configController->promServerEnable() || state == SrvState::INVALID) {

        m_configController->setPromServerPort(port);
        m_configController->setPromServerEnable(true);
    }
}

void
SiC64Controller::rpcSend(const string &payload)
{
    if (payload.empty()) return;

    // Surface all sent RPC traffic in the logger window as debug output.
    qCDebug(siLog).noquote() << "RPC: Sent" << payload;
}

void
SiC64Controller::loadSnapshot(const utl::UUID &uuid)
{
    // The core looks the snapshot up in the machine's RVM. The outcome is
    // reported with a SNAPSHOT_RESTORED message.
    try {

        core().c64.loadSnapshotAsync(uuid);

    } catch (const std::exception &e) {

        showError("Failed to load snapshot.", e.what());
    }
}

void
SiC64Controller::tick()
{
    auto &cpuInfo = core().cpu.getInfo();
    auto &c64Info = core().c64.getInfo();

    update();
    getActivityController()->update(cpuInfo.cycle, c64Info.frame,
                                    m_renderer ? m_renderer->frameCount() : 0);
    getEventController()->tick();
    getCIAController()->tick();
    getXrayController()->tick();
    getLogicAnalyzerController()->tick();
    getCPUController()->tick();
    getMemoryController()->tick();
    getVICController()->tick();
    getSIDController()->tick();
}

void
SiC64Controller::update()
{
    if (m_retroShellIsDirty) {

        emit retroShellTextChanged();
        m_retroShellIsDirty = false;
    }

    if (m_configIsDirty) {

        emit m_configController->configChanged();
        m_configIsDirty = false;
    }

    if (m_shaderIsDirty) {

        m_shaderModel->setPairs(core().shaderSettings.get());
        m_shaderIsDirty = false;
    }

    if (m_infoIsDirty) {

        m_infoController->refresh();
        m_infoIsDirty = false;
        emit m_mediaController->driveStateChanged();
    }
}