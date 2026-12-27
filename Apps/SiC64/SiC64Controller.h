// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "VirtualC64.h"
#include "MachineController.h"
#include <QTimer>
#include "AudioController.h"
#include "RVMFile.h"
#include "ShaderModel.h"
#include "SiC64ConfigController.h"
#include "SiC64InfoController.h"
#include "SiC64ActivityController.h"
#include "SiC64MediaController.h"
#include "SiC64Renderer.h"
#include "Keyboard/SiC64KeyboardController.h"
#include "Inspector/Events/SiC64EventController.h"
#include "Inspector/CIA/SiC64CIAController.h"
#include "Inspector/XRay/SiC64XRayController.h"
#include "Inspector/LogicAnalyzer/SiC64LogicAnalyzerController.h"
#include "Inspector/CPU/SiC64CPUController.h"
#include "Inspector/Memory/SiC64MemoryController.h"
#include "Inspector/VIC/SiC64VICController.h"
#include "Inspector/SID/SiC64SIDController.h"

class QCoreApplication;
using vc64::VirtualC64;
using retro::vault::RVMFile;

class SiC64Controller : public MachineController {

    Q_OBJECT

    // Command line arguments
    std::vector<std::string> execCommands;

    // Describes why the RVM could not be opened, set by parseArguments()
    QString errorMessage;

    // The cause of the failure, if known (shown below errorMessage)
    QString errorDetails;

    //
    // Components
    //

    // Video renderer
    class SiC64Renderer *m_renderer = nullptr;

    // Audio backend
    AudioController m_audio;

    // Subcontrollers
    std::unique_ptr<SiC64ActivityController> m_activityController;
    std::unique_ptr<SiC64XRayController> m_xrayController;
    std::unique_ptr<SiC64LogicAnalyzerController> m_logicAnalyzerController;
    std::unique_ptr<SiC64CIAController> m_ciaController;
    std::unique_ptr<SiC64CPUController> m_cpuController;
    std::unique_ptr<SiC64MemoryController> m_memoryController;
    std::unique_ptr<SiC64VICController> m_vicController;
    std::unique_ptr<SiC64SIDController> m_sidController;
    std::unique_ptr<SiC64ConfigController> m_configController;
    std::unique_ptr<SiC64EventController> m_eventController;
    std::unique_ptr<SiC64InfoController> m_infoController;
    std::unique_ptr<SiC64KeyboardController> m_keyboardController;
    std::unique_ptr<SiC64MediaController> m_mediaController;

    // The shader settings
    std::unique_ptr<ShaderModel> m_shaderModel;


    //
    // Virtual machine state
    //

    // Translates a message of the core into such a description
    static QString pauseReason(const vc64::Message &msg);


    //
    // Message and signal processing
    //

    // Coalescing update signals
    bool m_configIsDirty = false;
    bool m_shaderIsDirty = false;
    bool m_infoIsDirty = false;

    /* Triggers tick() while the window is open. The frames of the emulator
     * window can't be used for this, because the system draws them rarely or
     * not at all while other windows cover it.
     */
    QTimer m_tickTimer;


    //
    // Constructing and initializing
    //

public:

    SiC64Controller();

    static SiC64Controller &instance();
    static VirtualC64 &core();

    void initialize();

    // Parses the command line, opens the RVM it names into 'RVM', and
    // collects any --exec (-e) commands into execCommands. Returns false if
    // no RVM was given or it could not be opened, in which case
    // errorMessage describes the failure.
    bool parseArguments(const QCoreApplication &app);

    /* The Rom library: a fixed, app-private folder that only this class and
     * SiC64ConfigController::copyToLibrary() ever write to. Since nothing
     * else can change its contents, RomManager needs pointing here and
     * scanning exactly once, at startup -- no watching, no rescanning.
     */
    static QString romLibraryDir();

private:

    /* Writes the three built-in MEGA65 OpenROMs (see OpenRoms.h, baked into
     * the app and installable at any time via installOpenRoms()) into the
     * Rom library, named by their FNV-1a checksum like any other library
     * Rom. Run on every startup, unconditionally, so a copy the user deleted
     * comes back -- the point is to let the OpenROMs be reinstalled later
     * from the same library UI as everything else, not just from the
     * "Install OpenROMs" menu item.
     */
    static void installOpenRomFiles(const QString &dir);

public:

    Q_PROPERTY(QString errorMessage READ getErrorMessage CONSTANT)
    const QString &getErrorMessage() const { return errorMessage; }
    const QString &getErrorDetails() const { return errorDetails; }


    //
    // Managing lifetime
    //

public:

    void start() override;
    Q_INVOKABLE void stop() override;

    // Starts the emulator core once the window's scene graph is ready, and
    // halts it when the window is destroyed (see attachWindow() below).
    void windowDidOpen();
    void windowDidClose();

    void startRenderer();
    void stopRenderer();

    // Associates this controller with its emulator window and wires up the
    // sceneGraphInitialized/destroyed signals to windowDidOpen()/windowDidClose().
    void attachWindow(QQuickWindow *window);


    //
    // Managing the emulator state
    //

public:

    Q_INVOKABLE void powerOn();
    Q_INVOKABLE void powerOff();
    Q_INVOKABLE void powerOnOrOff() { isPoweredOn() ? powerOff() : powerOn(); }
    Q_INVOKABLE void run();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void runOrPause() { isPaused() ? run() : pause(); }

    Q_INVOKABLE void reset();
    Q_INVOKABLE void softReset();
    Q_INVOKABLE void brk();
    Q_INVOKABLE void stepOver();
    Q_INVOKABLE void stepInto();
    Q_INVOKABLE void stepCycle();
    Q_INVOKABLE void finishLine();
    Q_INVOKABLE void finishFrame();
    Q_INVOKABLE void toggleWarp();


    //
    // Handling subcomponents
    //

    Q_PROPERTY(SiC64ActivityController *activityController READ getActivityController CONSTANT)
    Q_PROPERTY(SiC64XRayController *xrayController READ getXRayController CONSTANT)
    Q_PROPERTY(SiC64LogicAnalyzerController *logicAnalyzerController READ getLogicAnalyzerController CONSTANT)
    Q_PROPERTY(SiC64CIAController *ciaController READ getCIAController CONSTANT)
    Q_PROPERTY(SiC64CPUController *cpuController READ getCPUController CONSTANT)
    Q_PROPERTY(SiC64MemoryController *memoryController READ getMemoryController CONSTANT)
    Q_PROPERTY(SiC64VICController *vicController READ getVICController CONSTANT)
    Q_PROPERTY(SiC64SIDController *sidController READ getSIDController CONSTANT)
    Q_PROPERTY(SiC64ConfigController *configController READ getConfigController CONSTANT)
    Q_PROPERTY(SiC64EventController *eventController READ getEventController CONSTANT)
    Q_PROPERTY(SiC64InfoController *info READ getInfoController CONSTANT)
    Q_PROPERTY(SiC64KeyboardController *keyboardController READ getKeyboardController CONSTANT)
    Q_PROPERTY(SiC64Renderer *renderer READ getRenderer WRITE setRenderer NOTIFY rendererChanged)
    Q_PROPERTY(SiC64MediaController *media READ media CONSTANT)
    Q_PROPERTY(ShaderModel *shaderModel READ getShaderModel CONSTANT)

    SiC64ActivityController *getActivityController() const { return m_activityController.get(); }
    SiC64XRayController *getXRayController() const { return m_xrayController.get(); }
    SiC64LogicAnalyzerController *getLogicAnalyzerController() const { return m_logicAnalyzerController.get(); }
    SiC64CIAController *getCIAController() const { return m_ciaController.get(); }
    SiC64CPUController *getCPUController() const { return m_cpuController.get(); }
    SiC64MemoryController *getMemoryController() const { return m_memoryController.get(); }
    SiC64VICController *getVICController() const { return m_vicController.get(); }
    SiC64SIDController *getSIDController() const { return m_sidController.get(); }
    SiC64ConfigController *getConfigController() const { return m_configController.get(); }
    SiC64EventController *getEventController() const { return m_eventController.get(); }
    SiC64InfoController *getInfoController() const { return m_infoController.get(); }
    SiC64KeyboardController *getKeyboardController() const { return m_keyboardController.get(); }

    class SiC64Renderer *getRenderer() const { return m_renderer; }
    void setRenderer(class SiC64Renderer *ptr);

    SiC64MediaController *media() const { return m_mediaController.get(); }
    ShaderModel *getShaderModel() const { return m_shaderModel.get(); }


    //
    // Methods from InputManagerDelegate
    //

public:

    void keyDown(QKeyEvent *event, KeyModifier modifiers) override;
    void keyUp(QKeyEvent *event, KeyModifier modifiers) override;
    void keyCombo(KeyCombo combo, int count) override;
    void capsLock(bool state) override;

    void mouseXY(int port, u64 timestamp, float x, float y) override {}
    void mouseDxDy(int port, u64 timestamp, float dx, float dy) override;
    void mouseButton(int port, u64 timestamp, int button, bool down) override;

    void joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5]) override;


    //
    // Methods from AudioControllerDelegate
    //

public:

    void linkAudioSink(QAudioSink *sink, QAudioFormat &format) override;


    //
    // Methods from MachineController
    //

protected:

    std::optional<RVM> coreRVM() const override;
    void coreSaveWorkspace() override { core().c64.saveVmAsync(); }
    void coreSaveAs(const std::filesystem::path &path) override { core().c64.saveVmAsAsync(path); }
    void coreHibernate(bool workspace, bool snapshot) override { core().c64.hibernateAsync(workspace, snapshot); }
    void coreSaveSnapshot() override { core().c64.saveSnapshotAsync(utl::Compressor::LZ4); }
    void coreLoadSnapshot(const utl::UUID &uuid) override { core().c64.loadSnapshotAsync(uuid); }
    void coreRemoveSnapshot(const utl::UUID &uuid) override { core().c64.removeSnapshot(uuid); }
    void coreSetSnapshotLimit(int count) override { core().c64.setSnapshotLimit(count); }
    void coreSendRpc(const std::string &packet) override;
    MetricsServer coreMetricsServer() const override;
    void coreStartMetricsServer(int port) override;
    QString coreShellText() const override;
    int coreShellCursor() const override;
    bool corePressShellKey(int key, int modifiers) override;
    void corePressShellKey(char c) override { core().retroShell.press(c); }
    void releaseHeldKeys() override { core().keyboard.releaseAll(); }
    void refreshInspectors() override;


    //
    // Processing messages
    //

public:

    // Receives messages from the emulator thread (see windowDidOpen()) and
    // marshals them onto the GUI thread.
    void process(const vc64::Message &msg, const std::string &attachment = "", std::exception_ptr exception = nullptr);

    void update();

    // Updates the user interface. Called periodically by a timer
    void tick();

private:

    // Carries out a single-stepping request and reports a failure to the user
    void step(const std::function<void()> &action);

    // Logs a failed configuration request
    void logConfigError(const vc64::ConfigMsg &cfg, std::exception_ptr exception);

    // Called within the message receiver
    void didPowerOn();
    void didPowerOff();
    void didRun();
    void didPause();
    void didShutdown();

signals:

    // Breakpoints, watchpoints, or beam traps have changed
    void guardsChanged();

    void shutdown();
    void cpuStateChanged();
    void rendererChanged();
};
