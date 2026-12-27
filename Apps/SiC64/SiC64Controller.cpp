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
#include "Preferences.h"
#include "Images/ImageError.h"
#include "Roms/RomManager.h"
#include "utl/abilities/Hashable.h"
#include <QCoreApplication>
#include <QDir>
#include <QMetaObject>
#include <QStandardPaths>
#include <fstream>
#include <exception>

using namespace vc64;
using retro::vault::ImageError;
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
SiC64Controller::refreshInspectors()
{
    for (auto *child : findChildren<SiC64InspectorController *>(Qt::FindDirectChildrenOnly)) {
        if (child->isActive()) child->refresh();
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
            emit showError(tr("The emulator refuses to step."), e.what());
        }

    } catch (const std::exception &e) {

        emit showError(tr("The emulator refuses to step."), e.what());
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
        emit showFatalError(tr("Failed to power on the virtual machine."), e.what());
    }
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

SiC64Renderer *
SiC64Controller::getRenderer() const
{
    return static_cast<SiC64Renderer *>(m_renderer);
}

SiC64Controller::AppInfo
SiC64Controller::appInfo() const
{
    return {
        .platform    = Platform::C64,
        .description = "SiC64 - Commodore 64 emulator",
        .files       = "The virtual machine (.rvm) to load, or media (.d64, .tap, .crt, .prg, ...) to run in a new one.",
        .system      = "a C64",
        .models      = { "Early C64", "C64", "C64 II" }
    };
}

void
SiC64Controller::coreLoadVm(const fs::path &path)
{
    core().c64.installOpenRoms();
    core().c64.loadVm(path);
}

std::optional<MachineController::RVM>
SiC64Controller::coreRVM() const
{
    if (auto info = core().c64.getRVMInfo()) return RVM { info->path, info->manifest };
    return { };
}

QString
SiC64Controller::coreShellText() const
{
    return QString::fromStdString(core().retroShell.text());
}

int
SiC64Controller::coreShellCursor() const
{
    return int(core().retroShell.getInfo().cursorRel);
}

bool
SiC64Controller::corePressShellKey(int key, int modifiers)
{
    const auto rshKey = shellKey<RSKey>(key, modifiers);
    if (!rshKey) return false;

    core().retroShell.press(*rshKey, (modifiers & Qt::ShiftModifier) || key == Qt::Key_Backtab);
    return true;
}

void
SiC64Controller::coreSendRpc(const std::string &packet)
{
    core().remoteManager.send(ServerType::RPC, packet);
}

MachineController::MetricsServer
SiC64Controller::coreMetricsServer() const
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
SiC64Controller::coreStartMetricsServer(int port)
{
    m_configController->setPromServerPort(port);
    m_configController->setPromServerEnable(true);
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
            if (exception) emit showError(tr("Failed to load the snapshot."), errorText(exception));

            // The snapshot may contain other settings and Roms
            m_configController->queryRoms();
            m_configIsDirty = true;
            m_infoIsDirty = true;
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
            if (msg.value == i64(ServerType::RPC)) rpcDidReceive(attachment);
            break;
        }

        case Msg::SRV_SEND: {

            if (msg.value == i64(ServerType::RPC)) rpcDidSend(attachment);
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
SiC64Controller::tick()
{
    auto &cpuInfo = core().cpu.getInfo();
    auto &c64Info = core().c64.getInfo();

    update();
    getActivityController()->update(cpuInfo.cycle, c64Info.frame,
                                    m_renderer ? getRenderer()->frameCount() : 0);
    getEventController()->tick();
    getCIAController()->tick();
    getXRayController()->tick();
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