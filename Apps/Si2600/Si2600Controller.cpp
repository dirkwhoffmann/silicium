// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "Si2600Controller.h"
#include "Si2600Renderer.h"
#include "AppController.h"
#include "Logger.h"
#include "Preferences.h"
#include "RVMFile.h"
#include "Carts/CartManager.h"
#include <QCoreApplication>
#include <QDir>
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

    // Start values that differ from the other apps
    m_state = VMState::OFF;
    m_format = 1;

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
Si2600Controller::refreshInspectors()
{
    for (auto *child : findChildren<Si2600InspectorController *>(Qt::FindDirectChildrenOnly)) {
        if (child->isActive()) child->refresh();
    }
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
Si2600Controller::mouseButton(int port, u64 timestamp, int button, bool down)
{
    switch (connectedDevice(port)) {

        case ControlPortDevice::PADDLES:

            core().paddleButtonAsync(port, button == 0 ? 0 : 1, down);
            break;

        case ControlPortDevice::JOYSTICK:

            (port == 0 ? core().controlPort1 : core().controlPort2)
                .joystick.trigger(down ? GamePadAction::PRESS_FIRE : GamePadAction::RELEASE_FIRE);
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
Si2600Controller::linkAudioSink(QAudioSink *sink, QAudioFormat &format)
{
    core().setAsync(Opt::HOST_SAMPLE_RATE, format.sampleRate());

    sink->start([](QSpan<float> buffer) {
        core().audioPort.copyInterleaved(buffer.data(), buffer.size() / 2);
    });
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

Si2600Renderer *
Si2600Controller::getRenderer() const
{
    return static_cast<Si2600Renderer *>(m_renderer);
}

Si2600Controller::AppInfo
Si2600Controller::appInfo() const
{
    return {
        .platform    = Platform::ATARI2600,
        .description = "Si2600 - Atari 2600 emulator",
        .files       = "The virtual machine (.rvm) or cartridges (.a26, .bin) to load.",
        .system      = "an Atari 2600",
        .models      = { "Atari 2600 (Automatic)", "Atari 2600 (NTSC)",
                         "Atari 2600 (PAL)", "Atari 2600 (SECAM)" }
    };
}

void
Si2600Controller::windowDidOpen()
{
    MachineController::windowDidOpen();

    // Let the first player use the keyboard
    if (inputManager.getPort0() == 0 && inputManager.getPort1() == 0) inputManager.setPort0(2);

    m_configIsDirty = m_infoIsDirty = m_retroShellIsDirty = true;
}

std::optional<MachineController::RVM>
Si2600Controller::coreRVM() const
{
    if (auto info = core().getRVMInfo()) return RVM { info->path, info->manifest };
    return { };
}

QString
Si2600Controller::coreShellText() const
{
    return QString::fromStdString(core().retroShell.text());
}

int
Si2600Controller::coreShellCursor() const
{
    return int(core().retroShell.cursorRel());
}

bool
Si2600Controller::corePressShellKey(int key, int modifiers)
{
    const auto rshKey = shellKey<RSKey>(key, modifiers);
    if (!rshKey) return false;

    core().retroShell.press(*rshKey, (modifiers & Qt::ShiftModifier) || key == Qt::Key_Backtab);
    return true;
}

void
Si2600Controller::coreSendRpc(const std::string &packet)
{
    core().sendRpc(packet);
}

MachineController::MetricsServer
Si2600Controller::coreMetricsServer() const
{
    const auto state = core().remoteManager.getInfo().promInfo.state;

    return MetricsServer {

        .enabled = m_configController->promServerEnable(),
        .running = state == SrvState::LISTENING || state == SrvState::CONNECTED,
        .failed  = state == SrvState::INVALID,
        .port    = m_configController->promServerPort()
    };
}

void
Si2600Controller::coreStartMetricsServer(int port)
{
    m_configController->setPromServerPort(port);
    m_configController->setPromServerEnable(true);
}

QString
Si2600Controller::defaultName() const
{
    // A machine without an RVM is named after the game
    const auto title = m_mediaController->title();
    return title.isEmpty() ? "Atari 2600" : title;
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

            if (m_renderer) getRenderer()->updateVideoFormat();
            m_configIsDirty = true;
            m_infoIsDirty = true;
            break;

        case Msg::POWER:

            msg.value ? setState(VMState::PAUSED) : didPowerOff();
            m_infoIsDirty = true;
            break;

        case Msg::RUN:

            didRun();
            m_infoIsDirty = true;
            break;

        case Msg::PAUSE:

            didPause();
            m_infoIsDirty = true;
            break;

        case Msg::SHUTDOWN:

            didShutdown();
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
            if (msg.value == i64(ServerType::RPC)) rpcDidReceive(attachment);
            break;

        case Msg::SRV_SEND:

            if (msg.value == i64(ServerType::RPC)) rpcDidSend(attachment);
            break;

        case Msg::SNAPSHOT_RESTORED:
        case Msg::WORKSPACE_LOADED:

            // Snapshots of the RVM are restored asynchronously
            if (exception) emit showError(tr("Failed to load the snapshot."), errorText(exception));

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
