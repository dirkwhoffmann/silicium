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
#include "Controller.h"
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

class SiAmController : public Controller {

    Q_OBJECT

    // Command line arguments
    std::vector<std::string> execCommands;

    /* The RVM this machine is stored in: its path and a copy of its manifest.
     * The core owns the RVM (see windowDidOpen). The copy is taken when the
     * RVM is opened (see parseArguments) and renewed whenever the core
     * reports a change (see refreshRVM).
     */
    std::optional<vamiga::RVMInfo> rvm;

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

    // Current state
    VMState m_state = VMState::HIBERNATED;

    // Indicates whether RetroShell is open
    bool m_retroShell = false;

    // Indicates whether the debug panel is visible
    bool m_debugPanel = false;

    // Number format of the inspectors
    // 0 = hex, 1 = hex zero-padded, 2 = decimal, 3 = decimal zero-padded.
    int m_format = 0;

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
    /* Puts the machine away: saves a snapshot and/or the workspace, one
     * after the other, in the background, with the progress shown in the
     * status bar. Returns at once; hibernated() says when it is over.
     */
    Q_INVOKABLE void hibernate(bool hibernateSnapshot, bool hibernateWorkspace);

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

    // Toggled by the Debug menu's "Debug Panel" item (see SiAmMenu.qml);
    // shown when both this and Preferences.developerMode are true (see
    // SiAmWindow.qml's SiAmDevPanel instantiation).
    // Shows the entire texture, including the blank areas. Not saved
    Q_PROPERTY(bool zoomedOut READ isZoomedOut WRITE setZoomedOut NOTIFY zoomedOutChanged)

    bool isZoomedOut() const { return m_zoomedOut; }
    void setZoomedOut(bool value) {

        if (m_zoomedOut != value) { m_zoomedOut = value; emit zoomedOutChanged(); }
    }

    Q_PROPERTY(bool retroShell READ getRetroShell WRITE setRetroShell NOTIFY retroShellChanged)
    Q_PROPERTY(bool debugPanel READ getDebugPanel WRITE setDebugPanel NOTIFY debugPanelChanged)
    Q_PROPERTY(int format READ format WRITE setFormat NOTIFY formatChanged)

    bool getRetroShell() const { return m_retroShell; }
    void setRetroShell(bool value);

    bool getDebugPanel() const { return m_debugPanel; }
    void setDebugPanel(bool value);

    int format() const { return m_format; }
    void setFormat(int value);

    bool isHex() const { return m_format == 0 || m_format == 1; }
    bool isPadded() const { return m_format == 1 || m_format == 3; }

    // Updates all inspectors on screen
    void refreshInspectors();

    Q_INVOKABLE void toggleDebugPanel() { setDebugPanel(!m_debugPanel); }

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
    bool busy() const override { return m_savingWorkspace || m_savingAs || m_savingSnapshot || m_hibernating || m_attachingHd >= 0 || m_importingHd >= 0 || m_unpacking; }

    // Indicates that a disc is being unpacked (see SiAmMediaController::unpackDiscs)
    void setUnpacking(bool value);

    Q_INVOKABLE void revertSnapshot();

    // Shows the snapshot folder of this virtual machine in the file browser
    Q_INVOKABLE void browseSnapshots();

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

    // Hands the keyboard to the virtual machine or back to the app, from the
    // window's focus and whether RetroShell is up. Call after either changes.
    void updateKeyboardCapture();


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
    bool isCD32Pad(int port) override;
    void padButton(int port, u64 timestamp, PadButton button, bool down) override;


    //
    // Keyboard
    //

public:

    Q_INVOKABLE void resetKeyboardMatrix();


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
    // Methods from AudioControllerDelegate
    //

public:

    void linkAudioSink(QAudioSink *sink, QAudioFormat &format) override;


    //
    // Snapshots and workspaces
    //

public:

    Q_INVOKABLE void shrinkSnapshotStorage(int count);

public:

    //
    // Processing messages
    //

    // Receives messages from the emulator thread (see initialize()) and
    // marshals them onto the GUI thread.
    void process(const vamiga::Message &msg, const std::string &attachment = "", std::exception_ptr exception = nullptr);

    // Called when the emulator thread reports the result of a snapshot save
    void snapshotDidSave(std::exception_ptr exception);

    // Called when the emulator thread reports that it has attached a hard drive
    void hdAttachDidFinish(int nr, std::exception_ptr exception);

    // Called when the emulator thread reports that it has imported files into a hard drive
    void hdImportDidFinish(int nr, std::exception_ptr exception);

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

    // Lets the machine see a hard drive that is there now, and saves the workspace
    void hdDidArrive(int nr);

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

    // Logs a failed configuration request
    void logConfigError(const vamiga::ConfigMsg &cfg, std::exception_ptr exception);
    void rpcSend(const std::string &payload);

    // Loads a snapshot of this VM's own RVM (see SNAPSHOT_RESTORED)
    void loadSnapshot(const utl::UUID &uuid);

    // Called within the message receiver
    void didPowerOn();
    void didPowerOff();
    void didRun();
    void didPause();
    void setInfoMessage(const QString &message);
    QString m_infoMessage;
    void didShutdown();
    void didHdrAttach(i64 nr);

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
    void rendererChanged();
    void zoomedOutChanged();
    void shutdown();
    void hibernated();
    void rvmChanged();
    void captureChanged();
    void warpingChanged();
    void powerLedChanged();
    void debugPanelChanged();
    void formatChanged();
    void retroShellChanged();
    void retroShellTextChanged();
    void snapshotSaved(const QString &sUUID);
    void snapshotLimitReached();
};
