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
#include "Controller.h"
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

class SiC64Controller : public Controller {

    Q_OBJECT

    // Command line arguments
    std::vector<std::string> execCommands;

    /* The RVM this machine is stored in: its path and a copy of its manifest.
     * The core owns the RVM (see windowDidOpen). The copy is taken when the
     * RVM is opened (see parseArguments) and renewed whenever the core
     * reports a change (see refreshRVM).
     */
    std::optional<vc64::RVMInfo> rvm;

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

    // Current state
    VMState m_state = VMState::HIBERNATED;

    // Describes why the emulator has paused (empty if there is nothing to tell)
    QString m_infoMessage;
    void setInfoMessage(const QString &message);

    // Translates a message of the core into such a description
    static QString pauseReason(const vc64::Message &msg);

    // Indicates whether RetroShell is open
    bool m_retroShell = false;

    // Indicates whether the debug panel is visible
    bool m_debugPanel = false;

    /* Saves that the emulator thread carries out. A flag is set while one is
     * under way. A workspace save (see saveWorkspaceAsync), a "Save As" (see
     * saveAsAsync), and a hibernation (see hibernate) end with the HIBERNATED
     * message (see hibernateDidFinish), a snapshot save with SNAPSHOT_SAVED
     * (see snapshotDidSave). A hibernation that adds a snapshot sets
     * m_savingSnapshot, too.
     */
    bool m_savingWorkspace = false;
    bool m_savingAs = false;
    bool m_savingSnapshot = false;
    bool m_hibernating = false;


    //
    // Shared inspector state
    //

    // Display format (shared by every open inspector window
    // 0 = hex, 1 = hex zero-padded, 2 = decimal, 3 = decimal zero-padded.
    int m_format = 0;


    //
    // Message and signal processing
    //

    // Coalescing update signals
    bool m_configIsDirty = false;
    bool m_shaderIsDirty = false;
    bool m_infoIsDirty = false;
    bool m_retroShellIsDirty = false;

    // Indicates if the emulator window shows the entire texture
    bool m_zoomedOut = false;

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

    Q_PROPERTY(VMState state READ getState WRITE setState NOTIFY stateChanged)
    VMState getState() const { return m_state; }
    void setState(VMState state);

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

    Q_PROPERTY(bool isPoweredOn READ isPoweredOn NOTIFY stateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(QString infoMessage READ infoMessage NOTIFY infoMessageChanged)
    Q_PROPERTY(bool readOnly READ getReadOnly NOTIFY rvmChanged)

    Q_PROPERTY(QString uuid READ getUUID NOTIFY rvmChanged)
    Q_PROPERTY(QString name READ getName NOTIFY rvmChanged)

    bool isPoweredOn() const { return m_state == VMState::PAUSED || m_state == VMState::RUNNING; }
    bool isRunning() { return m_state == VMState::RUNNING; }
    bool isPaused() { return m_state == VMState::PAUSED; }

    // Describes the latest event reported by the core (e.g., why it paused)
    QString infoMessage() const { return m_infoMessage; }
    bool getReadOnly() const;
    QString getUUID() const;

    // Returns the location of the machine (empty if there is none)
    std::filesystem::path getRVMPath() const { return rvm ? rvm->path : std::filesystem::path(); }
    QString getName() const;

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

    // Shows the entire texture, including the blank areas. Not saved
    Q_PROPERTY(bool zoomedOut READ isZoomedOut WRITE setZoomedOut NOTIFY zoomedOutChanged)

    bool isZoomedOut() const { return m_zoomedOut; }
    void setZoomedOut(bool value) {

        if (m_zoomedOut != value) { m_zoomedOut = value; emit zoomedOutChanged(); }
    }

    Q_PROPERTY(bool retroShell READ getRetroShell WRITE setRetroShell NOTIFY retroShellChanged)
    Q_PROPERTY(bool debugPanel READ getDebugPanel WRITE setDebugPanel NOTIFY debugPanelChanged)

    bool getRetroShell() const { return m_retroShell; }
    void setRetroShell(bool value);

    bool getDebugPanel() const { return m_debugPanel; }
    void setDebugPanel(bool value);

    Q_INVOKABLE void toggleDebugPanel() { setDebugPanel(!m_debugPanel); }

    Q_INVOKABLE void openConfigurator() {}
    Q_INVOKABLE void openInspector() {}
    Q_INVOKABLE void openKeyboard() {}

    Q_PROPERTY(SiC64ActivityController *activityController READ getActivityController CONSTANT)
    Q_PROPERTY(SiC64XRayController *xrayController READ getXrayController CONSTANT)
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
    SiC64XRayController *getXrayController() const { return m_xrayController.get(); }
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
    // Managing the shared display state
    //

public:

    // Hands the keyboard to the virtual machine or back to the app, from the
    // window's focus and whether RetroShell is up. Call after either changes.
    void updateKeyboardCapture();

    // Shared inspector display format (see m_format above)
    Q_PROPERTY(int format READ format WRITE setFormat NOTIFY formatChanged)

    int format() const { return m_format; }
    void setFormat(int value);

    bool isHex() const { return m_format == 0 || m_format == 1; }
    bool isPadded() const { return m_format == 1 || m_format == 3; }


    //
    // Working with RetroShell
    //

public:

    Q_PROPERTY(QString retroShellText READ getRetroShellText NOTIFY retroShellTextChanged)
    Q_PROPERTY(int cursorPos READ getCursorPos NOTIFY retroShellTextChanged)

    QString getRetroShellText();
    int getCursorPos();

    Q_INVOKABLE void pressRetroShellKey(int key, int modifiers, const QString &text);


    //
    // Controlling input devices
    //

public:

    Q_PROPERTY(bool keyboardCaptured READ keyboardCaptured NOTIFY captureChanged)
    Q_PROPERTY(bool mouseCaptured READ mouseCaptured NOTIFY captureChanged)

    Q_INVOKABLE void captureMouse();
    Q_INVOKABLE void releaseMouse();
    Q_INVOKABLE void captureOrReleaseMouse() { mouseCaptured() ? releaseMouse() : captureMouse(); }

    bool mouseCaptured();
    bool keyboardCaptured();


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

    void shakeDetected() override;

    void warpToCenter() override;
    void joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5]) override;


    //
    // Methods from AudioControllerDelegate
    //

public:

    void linkAudioSink(QAudioSink *sink, QAudioFormat &format) override;


    //
    // Managing snapshots and workspaces
    //

public:

    Q_INVOKABLE void shrinkSnapshotStorage(int count);

    /* Ask the emulator thread to save the workspace or a snapshot. The
     * functions return at once; busy() is true until the core reports the
     * result (see hibernateDidFinish, snapshotDidSave). They return false if
     * nothing was started.
     *
     * saveAsAsync() stores the machine in a new RVM and continues with it.
     * The snapshots and screenshots are taken along.
     *
     * saveSnapshotAsync() deletes the oldest snapshots if the storage is full
     * and the preferences say so. Otherwise it emits snapshotLimitReached(),
     * so the user can decide, and starts nothing.
     */
    Q_INVOKABLE bool saveWorkspaceAsync();
    Q_INVOKABLE bool saveAsAsync(const QUrl &url);
    Q_INVOKABLE bool saveSnapshotAsync();

    // Proposes a location for saveAsAsync()
    Q_INVOKABLE QUrl saveAsUrl() const;

    // A job is running, or the emulator thread is saving
    bool busy() const override { return m_savingWorkspace || m_savingAs || m_savingSnapshot || m_hibernating; }

    Q_INVOKABLE void hibernate(bool hibernateSnapshot, bool hibernateWorkspace);

    Q_INVOKABLE void revertSnapshot();

    // Shows the snapshot folder of this virtual machine in the file browser
    Q_INVOKABLE void browseSnapshots();


    //
    // Processing messages
    //

public:

    // Receives messages from the emulator thread (see windowDidOpen()) and
    // marshals them onto the GUI thread.
    void process(const vc64::Message &msg, const std::string &attachment = "", std::exception_ptr exception = nullptr);

    // Called when the emulator thread reports the result of a snapshot save
    void snapshotDidSave(std::exception_ptr exception);

    /* Called when the emulator thread reports that it has hibernated. This
     * ends every save into the RVM (see hibernate, saveWorkspaceAsync,
     * saveAsAsync). A failing save is reported by this message only.
     */
    void hibernateDidFinish(std::exception_ptr exception);

    // Renews the copy of the RVM's details (see rvm)
    void refreshRVM();

    // Hands the snapshot capacity from the preferences to the core
    void applySnapshotLimit();

    /* Checks if there is room for another snapshot. The core deletes the
     * oldest snapshot of a full storage when it adds one. That is fine if
     * 'autoDelete' says so (the version without an argument asks the
     * preferences); otherwise the user is asked and false is returned.
     */
    bool makeRoomForSnapshot();

    // Indicates whether the snapshot storage has reached its limit
    Q_INVOKABLE bool isSnapshotStorageFull() const;
    bool makeRoomForSnapshot(bool autoDelete);


    void update();

    // Updates the user interface. Called periodically by a timer
    void tick();

private:

    // Processes incoming RPC messages
    void rpcReceive(const std::string &payload);

    /* Makes the metrics server (Prometheus) available to the Hub. If the server
     * is off, or its port is used by another program, it is started on the
     * proposed port. Once the server is running, the Hub is informed about the
     * port with a "metricsPort" notification. Until then, the Hub repeats the
     * request.
     */
    void provideMetrics(int port);

    // Carries out a single-stepping request and reports a failure to the user
    void step(const std::function<void()> &action);

    // Tells the user that a configuration request has failed
    void reportConfigError(const vc64::ConfigMsg &cfg, std::exception_ptr exception);
    void rpcSend(const std::string &payload);

    // Loads a snapshot of this VM's own RVM (see SNAPSHOT_RESTORED)
    void loadSnapshot(const utl::UUID &uuid);

    // Called within the message receiver
    void didPowerOn();
    void didPowerOff();
    void didRun();
    void didPause();
    void didShutdown();

public:

    /* Hands a fatal error to the Hub by sending a "fatalError" JSON-RPC
     * notification through the RPC server. Fatal errors are the ones this
     * window cannot recover from, so the Hub -- which outlives us -- shows
     * the dialog instead (see HubController::processRpcPacket()). Unlike the
     * other notifications, the payload is an object: the Hub's error dialog
     * takes a title and a body.
     */
    Q_INVOKABLE void notifyFatalError(const QString &title, const QString &text);

signals:

    // Breakpoints, watchpoints, or beam traps have changed
    void guardsChanged();

    void stateChanged();
    void infoMessageChanged();
    void retroShellChanged();
    void debugPanelChanged();
    void captureChanged();
    void shutdown();
    void hibernated();
    void rvmChanged();

    void cpuStateChanged();
    void retroShellTextChanged();
    void rendererChanged();
    void zoomedOutChanged();
    void snapshotSaved(const QString &sUUID);
    void snapshotLimitReached();
    void formatChanged();
};
