// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "VAmiga.h"
#include "MachineController.h"
#include "MediaArchive.h"
#include <QTimer>
#include "AudioController.h"
#include "RVMFile.h"
#include "ShaderModel.h"
#include "SiAmRenderer.h"
#include "SiAmActivityController.h"
#include "SiAmMediaController.h"
#include "Config/SiAmConfigController.h"
#include "Keyboard/SiAmKeyboardController.h"
#include "Remote/SiAmRemoteController.h"
#include "Inspector/SiAmInspectorController.h"
#include "Inspector/CIA/SiAmCIAController.h"
#include "Inspector/Events/SiAmEventController.h"
#include "Inspector/Memory/SiAmMemoryController.h"
#include "Inspector/Copper/SiAmCopperController.h"
#include "Inspector/Blitter/SiAmBlitterController.h"
#include "Inspector/Agnus/SiAmAgnusController.h"
#include "Inspector/Paula/SiAmPaulaController.h"
#include "Inspector/LogicAnalyzer/SiAmLogicAnalyzerController.h"
#include "Inspector/XRay/SiAmXRayController.h"
#include "Inspector/CPU/SiAmCPUController.h"
#include "Inspector/Denise/SiAmDeniseController.h"
#include "Inspector/Port/SiAmPortController.h"
#include "SiAmInfoController.h"

class QCoreApplication;
using vamiga::VAmiga;
using retro::vault::RVMFile;

class SiAmController : public MachineController {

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
    class SiAmRenderer *m_renderer = nullptr;

    // Audio backend
    AudioController m_audio;

    // Subcontrollers
    std::unique_ptr<SiAmActivityController> m_activityController;
    std::unique_ptr<SiAmConfigController> m_configController;
    std::unique_ptr<SiAmKeyboardController> m_keyboardController;
    std::unique_ptr<SiAmRemoteController> m_remoteController;
    std::unique_ptr<SiAmInfoController> m_infoController;
    std::unique_ptr<SiAmCIAController> m_ciaController;
    std::unique_ptr<SiAmEventController> m_eventController;
    std::unique_ptr<SiAmMemoryController> m_memoryController;
    std::unique_ptr<SiAmCopperController> m_copperController;
    std::unique_ptr<SiAmBlitterController> m_blitterController;
    std::unique_ptr<SiAmAgnusController> m_agnusController;
    std::unique_ptr<SiAmPaulaController> m_paulaController;
    std::unique_ptr<SiAmLogicAnalyzerController> m_logicAnalyzerController;
    std::unique_ptr<SiAmXRayController> m_xrayController;
    std::unique_ptr<SiAmCPUController> m_cpuController;
    std::unique_ptr<SiAmDeniseController> m_deniseController;
    std::unique_ptr<SiAmPortController> m_portController;
    std::unique_ptr<SiAmMediaController> m_mediaController;

    // The shader settings
    std::unique_ptr<ShaderModel> m_shaderModel;


    //
    // Virtual machine state
    //

    // The hard drive that is being attached (-1 if none)
    int m_attachingHd = -1;

    // The image it is copied from
    MediaFile m_hdFile;

    // The hard drive that files are imported into (-1 if none)
    int m_importingHd = -1;

    // Set while a disc is being unpacked
    bool m_unpacking = false;

    // Sampled once per rendered frame (see update()) rather than read
    // straight off the core, so the status bar's warp icon gets a change
    // notification instead of having to poll.
    bool m_warping = false;

    // State of the power LED: 0 = off, 1 = dim, 2 = on (see Msg::POWER_LED_*)
    int m_powerLed = 0;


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

    SiAmController();

    static SiAmController &instance();
    static VAmiga &core();

    void initialize();

    /* Folder inside the RVM that holds this machine's media. Everything the
     * machine owns lives here (see Amiga::writeWorkspace), so a file copied in
     * travels with the RVM.
     */
    std::filesystem::path workspaceFolder() const;

    // Parses the command line, opens the RVM it names into 'RVM', and
    // collects any --exec (-e) commands into execCommands. Returns false if
    // no RVM was given or it could not be opened, in which case
    // errorMessage describes the failure.
    bool parseArguments(const QCoreApplication &app);

    /* The Rom library: a fixed, app-private folder that only this class and
     * SiAmConfigController::copyToLibrary() ever write to (mirrors
     * SiC64Controller::romLibraryDir()). Since nothing else can change its
     * contents, RomManager needs pointing here and scanning exactly once, at
     * startup -- no watching, no rescanning.
     */
    static QString romLibraryDir();

private:

    /* Copies every Rom bundled under Assets/Roms (embedded as Qt
     * resources under ":/Roms", see the ASSET_RESOURCES glob in
     * Apps/CMakeLists.txt) into the Rom library, keeping their original
     * filenames -- unlike copyToLibrary(), there's no need to name these by
     * checksum, since the bundled set is fixed and already uniquely named.
     * Run on every startup, unconditionally, so a copy the user deleted
     * comes back.
     */
    static void installBundledRomFiles(const QString &dir);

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

    // Sampled once per rendered frame (see update()) rather than read
    // straight off the core, so the status bar's warp icon gets a change
    // notification instead of having to poll.
    Q_PROPERTY(bool warping READ warping NOTIFY warpingChanged)

    bool warping() const { return m_warping; }

    // The power LED is lit by the CIA and dimmed by the Amiga's audio filter
    Q_PROPERTY(int powerLed READ powerLed NOTIFY powerLedChanged)

    int powerLed() const { return m_powerLed; }

    Q_INVOKABLE void powerOn();
    Q_INVOKABLE void powerOff();
    Q_INVOKABLE void powerOnOrOff() { isPoweredOn() ? powerOff() : powerOn(); }
    Q_INVOKABLE void run();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void runOrPause() { isPaused() ? run() : pause(); }

    Q_INVOKABLE void reset();
    Q_INVOKABLE void softReset();
    Q_INVOKABLE void stepOver();
    Q_INVOKABLE void stepInto();
    Q_INVOKABLE void finishLine();
    Q_INVOKABLE void finishFrame();
    Q_INVOKABLE void toggleWarp();


    //
    // Handling subcomponents
    //

    /* Asks the emulator thread to attach a hard drive and make it part of the
     * workspace. busy() is true until the core reports the result (see
     * hdAttachDidFinish), and the machine is then set up to see the drive.
     * The image may be part of an archive (see MediaArchive::url()).
     * Returns false if nothing was started.
     */
    bool attachHdAsync(int nr, const QUrl &url);

    /* The same for a new drive, which the core creates in the workspace. The
     * creation is quick and happens right away. Files are imported by the
     * emulator thread afterwards, if a folder is given (see
     * hdImportDidFinish). Returns false if nothing was started.
     */
    bool createHd(int nr, int megabytes, int fsFormat, const std::string &name,
                  const std::filesystem::path &importPath = {});

    // A job is running, or the emulator thread is saving
    bool busy() const override { return MachineController::busy() || m_attachingHd >= 0 || m_importingHd >= 0 || m_unpacking; }

    // Indicates that a disc is being unpacked (see SiAmMediaController::unpackDiscs)
    void setUnpacking(bool value);

    Q_PROPERTY(SiAmActivityController *activityController READ getActivityController CONSTANT)
    Q_PROPERTY(SiAmConfigController *configController READ getConfigController CONSTANT)
    Q_PROPERTY(SiAmKeyboardController *keyboardController READ getKeyboardController CONSTANT)
    Q_PROPERTY(SiAmRemoteController *remoteController READ getRemoteController CONSTANT)
    Q_PROPERTY(SiAmInfoController *info READ getInfoController CONSTANT)
    Q_PROPERTY(SiAmCIAController *ciaController READ getCIAController CONSTANT)
    Q_PROPERTY(SiAmEventController *eventController READ getEventController CONSTANT)
    Q_PROPERTY(SiAmMemoryController *memoryController READ getMemoryController CONSTANT)
    Q_PROPERTY(SiAmCopperController *copperController READ getCopperController CONSTANT)
    Q_PROPERTY(SiAmBlitterController *blitterController READ getBlitterController CONSTANT)
    Q_PROPERTY(SiAmAgnusController *agnusController READ getAgnusController CONSTANT)
    Q_PROPERTY(SiAmPaulaController *paulaController READ getPaulaController CONSTANT)
    Q_PROPERTY(SiAmLogicAnalyzerController *logicAnalyzerController READ getLogicAnalyzerController CONSTANT)
    Q_PROPERTY(SiAmXRayController *xrayController READ getXRayController CONSTANT)
    Q_PROPERTY(SiAmCPUController *cpuController READ getCPUController CONSTANT)
    Q_PROPERTY(SiAmDeniseController *deniseController READ getDeniseController CONSTANT)
    Q_PROPERTY(SiAmPortController *portController READ getPortController CONSTANT)
    Q_PROPERTY(SiAmRenderer *renderer READ getRenderer WRITE setRenderer NOTIFY rendererChanged)
    Q_PROPERTY(SiAmMediaController *media READ media CONSTANT)
    Q_PROPERTY(ShaderModel *shaderModel READ getShaderModel CONSTANT)

    SiAmActivityController *getActivityController() const { return m_activityController.get(); }
    SiAmConfigController *getConfigController() const { return m_configController.get(); }
    ShaderModel *getShaderModel() const { return m_shaderModel.get(); }
    SiAmKeyboardController *getKeyboardController() const { return m_keyboardController.get(); }
    SiAmRemoteController *getRemoteController() const { return m_remoteController.get(); }
    SiAmInfoController *getInfoController() const { return m_infoController.get(); }
    SiAmCIAController *getCIAController() const { return m_ciaController.get(); }
    SiAmEventController *getEventController() const { return m_eventController.get(); }
    SiAmMemoryController *getMemoryController() const { return m_memoryController.get(); }
    SiAmCopperController *getCopperController() const { return m_copperController.get(); }
    SiAmBlitterController *getBlitterController() const { return m_blitterController.get(); }
    SiAmAgnusController *getAgnusController() const { return m_agnusController.get(); }
    SiAmPaulaController *getPaulaController() const { return m_paulaController.get(); }
    SiAmLogicAnalyzerController *getLogicAnalyzerController() const { return m_logicAnalyzerController.get(); }
    SiAmXRayController *getXRayController() const { return m_xrayController.get(); }
    SiAmCPUController *getCPUController() const { return m_cpuController.get(); }
    SiAmDeniseController *getDeniseController() const { return m_deniseController.get(); }
    SiAmPortController *getPortController() const { return m_portController.get(); }

    class SiAmRenderer *getRenderer() const { return m_renderer; }
    void setRenderer(class SiAmRenderer *ptr);

    SiAmMediaController *media() const { return m_mediaController.get(); }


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
    bool isCD32Pad(int port) override;
    void padButton(int port, u64 timestamp, PadButton button, bool down) override;


    //
    // Keyboard
    //

public:

    Q_INVOKABLE void resetKeyboardMatrix();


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
    void coreSaveWorkspace() override { core().amiga.saveVmAsync(); }
    void coreSaveAs(const std::filesystem::path &path) override { core().amiga.saveVmAsAsync(path); }
    void coreHibernate(bool workspace, bool snapshot) override { core().amiga.hibernateAsync(workspace, snapshot); }
    void coreSaveSnapshot() override { core().amiga.saveSnapshotAsync(utl::Compressor::LZ4); }
    void coreLoadSnapshot(const utl::UUID &uuid) override { core().amiga.loadSnapshotAsync(uuid); }
    void coreRemoveSnapshot(const utl::UUID &uuid) override { core().amiga.removeSnapshot(uuid); }
    void coreSetSnapshotLimit(int count) override { core().amiga.setSnapshotLimit(count); }
    void coreSendRpc(const std::string &packet) override;
    MetricsServer coreMetricsServer() const override;
    void coreStartMetricsServer(int port) override;
    QString coreShellText() const override;
    int coreShellCursor() const override;
    bool corePressShellKey(int key, int modifiers) override;
    void corePressShellKey(char c) override { core().retroShell.press(c); }
    void releaseHeldKeys() override { m_keyboardController->releaseHeldKeys(); }
    void refreshInspectors() override;


    //
    // Processing messages
    //

public:

    // Receives messages from the emulator thread (see initialize()) and
    // marshals them onto the GUI thread.
    void process(const vamiga::Message &msg, const std::string &attachment = "", std::exception_ptr exception = nullptr);

    // Called when the emulator thread reports that it has attached a hard drive
    void hdAttachDidFinish(int nr, std::exception_ptr exception);

    // Called when the emulator thread reports that it has imported files into a hard drive
    void hdImportDidFinish(int nr, std::exception_ptr exception);

    // Lets the machine see a hard drive that is there now, and saves the workspace
    void hdDidArrive(int nr);

    void update();

    // Updates the user interface. Called periodically by a timer
    void tick();

private:

    // Carries out a single-stepping request and reports a failure to the user
    void step(const std::function<void()> &action);

    // Logs a failed configuration request
    void logConfigError(const vamiga::ConfigMsg &cfg, std::exception_ptr exception);

    // Called within the message receiver
    void didPowerOn();
    void didPowerOff();
    void didRun();
    void didPause();
    void didShutdown();
    void didHdrAttach(i64 nr);

signals:

    // Breakpoints, watchpoints, or beam traps have changed
    void guardsChanged();

    void rendererChanged();
    void shutdown();
    void warpingChanged();
    void powerLedChanged();
};
