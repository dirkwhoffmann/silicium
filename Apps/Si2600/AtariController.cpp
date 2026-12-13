// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "AtariController.h"
#include "AppController.h"
#include "Logger.h"
#include "Preferences.h"
#include "SleepGuard.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QCursor>
#include <QMetaObject>
#include <QTimer>

using namespace tiara;

// Receives messages from the emulator thread and passes them to the GUI thread
static void
process(const void *listener, const Message msg, std::exception_ptr exception)
{
    // Don't crash if the application has gone
    if (!QCoreApplication::instance()) return;

    auto *con = static_cast<AtariController *>(const_cast<void *>(listener));

    QMetaObject::invokeMethod(con, [con, msg, exception] {
        con->process(msg, exception);
    }, Qt::QueuedConnection);
}

AtariController::AtariController()
{
    LogTask task("Creating AtariController...");

    connect(&inputManager, &InputManager::captureMouseChanged, this, &AtariController::captureChanged);

    m_configController    = std::make_unique<Si2600ConfigController>(this);
    m_infoController      = std::make_unique<Si2600InfoController>(this);
    m_activityController  = std::make_unique<Si2600ActivityController>(this);
    m_cpuController       = std::make_unique<Si2600CPUController>(this);
    m_memoryController    = std::make_unique<Si2600MemoryController>(this);
    m_piaController       = std::make_unique<Si2600PIAController>(this);
    m_tiaController       = std::make_unique<Si2600TIAController>(this);
    m_mediaController     = std::make_unique<AtariMediaController>(this);

    // Let the window know what the subcontrollers report
    for (auto *child : findChildren<Controller *>(Qt::FindDirectChildrenOnly)) adopt(child);
}

AtariController &
AtariController::instance()
{
    static AtariController controller;
    return controller;
}

Tiara &
AtariController::core()
{
    static Tiara core;
    return core;
}

void
AtariController::initialize()
{
    // Registers the listener, too
    core().launch(this, ::process);
}

bool
AtariController::parseArguments(const QCoreApplication &app)
{
    /* Si2600 [options] [cartridge]
     *
     * Positional arguments:
     *   cartridge      Cartridge image or snapshot to load.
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
    parser.addPositionalArgument("cartridge", "The cartridge (.a26, .bin) or snapshot (.tiasnap) to load.", "[cartridge]");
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

    cartridgePath = parser.positionalArguments().value(0);
    for (const QString &command : parser.values(execOption)) execCommands.push_back(command.toStdString());

    return true;
}

void
AtariController::attachWindow(QQuickWindow *window)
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
AtariController::setState(VMState state)
{
    if (m_state != state) {

        m_state = state;

        if (state == VMState::RUNNING && preferences().getPreventSleepWhileRunning()) {
            SleepGuard::preventSleep();
        } else {
            SleepGuard::allowSleep();
        }

        emit stateChanged();
    }
}

void
AtariController::windowDidOpen()
{
    qCDebug(siLog) << "Opening the emulator window...";

    // Pass on the initial format
    core().setAsync(Opt::DASM_NUMBERS, m_format);

    // Without a cartridge, the console stays off until one is attached
    if (!cartridgePath.isEmpty()) m_mediaController->open(QUrl::fromLocalFile(cartridgePath));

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
}

void
AtariController::windowDidClose()
{
    qCDebug(siLog) << "Closing the emulator window...";

    // The window is gone, together with the renderer
    m_window = nullptr;
    m_renderer = nullptr;

    inputManager.removeDelegate(this);

    m_audio.removeDelegate(this);
    m_audio.stop();

    core().halt();
}

void
AtariController::notifyFatalError(const QString &title, const QString &text)
{
    qCCritical(siLog).noquote() << title << text;
}

void
AtariController::powerOnOrOff()
{
    isPoweredOn() ? core().powerOffAsync() : run();
}

void
AtariController::run()
{
    try {

        core().runAsync();

    } catch (const std::exception &e) {

        emit showError(tr("The emulator refuses to run."), e.what());
    }
}

void
AtariController::pause()
{
    core().pauseAsync();
}

void
AtariController::reset()
{
    core().hardResetAsync();
    run();
}

void
AtariController::softReset()
{
    core().softResetAsync();
}

void
AtariController::brk()
{
    core().breakAsync();
}

void
AtariController::stepOver()
{
    if (isPaused()) core().stepOverAsync();
}

void
AtariController::stepInto()
{
    if (isPaused()) core().stepIntoAsync();
}

void
AtariController::stepCycle()
{
    if (isPaused()) core().stepCycleAsync();
}

void
AtariController::finishLine()
{
    if (isPaused()) core().finishLineAsync();
}

void
AtariController::finishFrame()
{
    if (isPaused()) core().finishFrameAsync();
}

void
AtariController::toggleWarp()
{
    auto always = Warp(m_configController->warpMode()) == Warp::ALWAYS;
    m_configController->setWarpMode(int(always ? Warp::NEVER : Warp::ALWAYS));
}

void
AtariController::setSwitch(PanelSwitch s, bool value)
{
    core().setSwitchAsync(s, value);
    m_infoIsDirty = true;
}

void
AtariController::pressButton(PanelSwitch s)
{
    setSwitch(s, true);
    QTimer::singleShot(100, this, [this, s] { setSwitch(s, false); });
}

void
AtariController::toggleSwitch(PanelSwitch s)
{
    setSwitch(s, !core().getSwitch(s));
}

void
AtariController::setRenderer(Si2600Renderer *ptr)
{
    if (m_renderer != ptr) {

        m_renderer = ptr;
        emit rendererChanged();
    }
}

void
AtariController::setRetroShell(bool value)
{
    if (m_retroShell != value) {

        m_retroShell = value;
        updateKeyboardCapture();
        emit retroShellChanged();
    }
}

void
AtariController::setDebugPanel(bool value)
{
    if (m_debugPanel != value) {

        m_debugPanel = value;
        emit debugPanelChanged();
    }
}

void
AtariController::setFormat(int value)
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
AtariController::refreshInspectors()
{
    for (auto *child : findChildren<Si2600InspectorController *>(Qt::FindDirectChildrenOnly)) {
        if (child->isActive()) child->refresh();
    }
}

void
AtariController::updateKeyboardCapture()
{
    /* The machine gets the keyboard if the window is active and RetroShell is
     * closed. Otherwise, a typed command would control the console, too.
     */
    inputManager.setCaptureKeyboard(m_window && m_window->isActive() && !m_retroShell);
}

QString
AtariController::getRetroShellText() const
{
    return QString::fromStdString(core().shellText());
}

int
AtariController::getCursorPos() const
{
    return int(core().shellCursor());
}

void
AtariController::pressRetroShellKey(int key, int modifiers, const QString &text)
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
AtariController::connectedDevice(int port) const
{
    return ControlPortDevice(core().get(Opt::PORT_DEVICE, port));
}

void
AtariController::keyEvent(QKeyEvent *event, bool down)
{
    switch (event->key()) {

        case Qt::Key_F1: setSwitch(PanelSwitch::SELECT, down); return;
        case Qt::Key_F2: setSwitch(PanelSwitch::RESET, down); return;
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
        if (connectedDevice(port) == ControlPortDevice::KEYPAD) core().keypadAsync(port, *it, down);
    }
}

void
AtariController::capsLock(bool state)
{
    if (preferences().getCapsLockAction() == 1) {
        m_configController->setWarpMode(int(state ? Warp::ALWAYS : Warp::NEVER));
    }
}

void
AtariController::mouseDxDy(int port, u64 timestamp, float dx, float dy)
{
    // 500 points turn the knob from one end to the other
    if (connectedDevice(port) == ControlPortDevice::PADDLES) core().movePaddleAsync(port, 0, dx / 250.0);
}

void
AtariController::mouseButton(int port, u64 timestamp, int button, bool down)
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
AtariController::joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5])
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
AtariController::movePaddles()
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
AtariController::warpToCenter()
{
    if (m_window) QCursor::setPos(m_window->mapToGlobal(QPoint(m_window->width() / 2, m_window->height() / 2)));
}

void
AtariController::linkAudioSink(QAudioSink *sink, QAudioFormat &format)
{
    core().setAsync(Opt::HOST_SAMPLE_RATE, format.sampleRate());

    sink->start([](QSpan<float> buffer) {
        core().copyInterleaved(buffer.data(), buffer.size() / 2);
    });
}

void
AtariController::process(const Message &msg, std::exception_ptr exception)
{
    switch (msg.type) {

        case Msg::CONFIG:

            /* The panels show what the core holds, so the refresh also drops a
             * rejected value. Tell the user why it was not applied.
             */
            m_configIsDirty = true;
            m_infoIsDirty = true;
            if (exception) reportConfigError(msg.config, exception);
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

            setState(msg.value ? VMState::PAUSED : VMState::OFF);
            m_infoIsDirty = true;
            break;

        case Msg::RUN:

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

        case Msg::RESET:
        case Msg::WARP:
        case Msg::TRACK:
        case Msg::CPU_JAMMED:

            m_infoIsDirty = true;
            break;

        case Msg::CRT_ATTACHED:
        case Msg::SNAPSHOT_RESTORED:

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
AtariController::reportConfigError(const ConfigMsg &cfg, std::exception_ptr exception)
{
    const QString detail = cfg.option < 0 ?
        tr("configuration scheme") :
        QString::fromUtf8(OptEnum::key(Opt(cfg.option))) + " = " + QString::number(cfg.value) +
        (cfg.id >= 0 ? " (" + tr("component") + " " + QString::number(cfg.id) + ")" : QString());

    emit showError(tr("Failed to change the configuration."), detail + ": " + errorText(exception));
}

void
AtariController::tick()
{
    if (m_retroShellIsDirty) {

        m_retroShellIsDirty = false;
        emit retroShellTextChanged();
    }

    if (m_configIsDirty) {

        m_configIsDirty = false;
        emit m_configController->configChanged();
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
}
