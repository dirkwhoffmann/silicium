// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Tiara.h"
#include "Controller.h"
#include <QTimer>
#include "AudioController.h"
#include "Si2600MediaController.h"
#include "Si2600ActivityController.h"
#include "Si2600ConfigController.h"
#include "Si2600InfoController.h"
#include "Si2600Renderer.h"
#include "ShaderModel.h"
#include "Inspector/CPU/Si2600CPUController.h"
#include "Inspector/Memory/Si2600MemoryController.h"
#include "Inspector/Audio/Si2600AudioController.h"
#include "Inspector/Events/Si2600EventController.h"
#include "Inspector/LogicAnalyzer/Si2600LogicAnalyzerController.h"
#include "Inspector/PIA/Si2600PIAController.h"
#include "Inspector/TIA/Si2600TIAController.h"
#include "Inspector/XRay/Si2600XRayController.h"

#include <optional>
#include <set>
#include <utility>

class QCoreApplication;

/* Controller of the emulator window.
 *
 * The machine is usually stored in an RVM. It is also possible to launch the app
 * with a cartridge or without anything. Such a machine is lost when the window
 * is closed, unless it has been saved as an RVM.
 */
class Si2600Controller : public Controller {

    Q_OBJECT

    // Commands given on the command line
    std::vector<std::string> execCommands;

    /* The RVM this machine is stored in (if any): its path and a copy of its
     * manifest. The core owns the RVM. The copy is renewed whenever the core
     * reports a change (see refreshRVM).
     */
    std::optional<tiara::RVMInfo> rvm;

    // Describes why the app could not be launched, set by parseArguments()
    QString errorMessage;

    // The cause of the failure, if known (shown below errorMessage)
    QString errorDetails;


    //
    // Components
    //

    // Video renderer
    Si2600Renderer *m_renderer = nullptr;

    // Audio backend
    AudioController m_audio;

    // Subcontrollers
    std::unique_ptr<Si2600ConfigController> m_configController;
    std::unique_ptr<Si2600InfoController> m_infoController;
    std::unique_ptr<Si2600ActivityController> m_activityController;
    std::unique_ptr<Si2600CPUController> m_cpuController;
    std::unique_ptr<Si2600MemoryController> m_memoryController;
    std::unique_ptr<Si2600PIAController> m_piaController;
    std::unique_ptr<Si2600TIAController> m_tiaController;
    std::unique_ptr<Si2600AudioController> m_audioController;
    std::unique_ptr<Si2600XRayController> m_xrayController;
    std::unique_ptr<Si2600LogicAnalyzerController> m_logicAnalyzerController;
    std::unique_ptr<Si2600EventController> m_eventController;
    std::unique_ptr<Si2600MediaController> m_mediaController;

    // The shader settings
    std::unique_ptr<ShaderModel> m_shaderModel;


    //
    // State
    //

    // State of the virtual machine
    VMState m_state = VMState::OFF;

    // Describes why the emulator has paused (empty if there is nothing to tell)
    QString m_infoMessage;
    void setInfoMessage(const QString &message);

    // Translates a message of the core into such a description
    static QString pauseReason(const tiara::Message &msg);

    // Indicates whether RetroShell is open
    bool m_retroShell = false;

    // Indicates whether the debug panel is visible
    bool m_debugPanel = false;

    /* Saves that the emulator thread carries out. A flag is set while one is
     * under way. All of them end with the HIBERNATED message (see
     * hibernateDidFinish), except a snapshot save, which ends with
     * SNAPSHOT_SAVED (see snapshotDidSave). A hibernation that adds a snapshot
     * sets m_savingSnapshot, too.
     */
    bool m_savingWorkspace = false;
    bool m_savingAs = false;
    bool m_savingSnapshot = false;
    bool m_hibernating = false;

    // Number format of the inspectors
    // 0 = hex, 1 = hex zero-padded, 2 = decimal, 3 = decimal zero-padded
    int m_format = 1;

    // Indicates if the emulator window shows the entire texture
    bool m_zoomedOut = false;

    // Coalescing update signals
    bool m_configIsDirty = false;
    bool m_shaderIsDirty = false;
    bool m_infoIsDirty = false;
    bool m_retroShellIsDirty = false;

    /* Triggers tick() while the window is open. The frames of the emulator
     * window can't be used for this, because the system draws them rarely or
     * not at all while other windows cover it.
     */
    QTimer m_tickTimer;


    //
    // Constructing and initializing
    //

public:

    Si2600Controller();

    static Si2600Controller &instance();
    static tiara::Tiara &core();

    /* Suspends the emulator thread for the lifetime of the object. The component
     * API of the core reads the state of the machine without a lock.
     */
    struct Suspended {

        Suspended() { core().suspend(); }
        ~Suspended() { core().resume(); }
    };

    // Launches the emulator thread
    void initialize();

    // Parses the command line. Returns false and sets 'errorMessage' if the
    // arguments are invalid.
    bool parseArguments(const QCoreApplication &app);

    const QString &getErrorMessage() const { return errorMessage; }
    const QString &getErrorDetails() const { return errorDetails; }


    //
    // Managing lifetime
    //

public:

    Q_PROPERTY(VMState state READ getState NOTIFY stateChanged)
    VMState getState() const { return m_state; }

    /* Connects the controller with the window. The machine is powered on once
     * the scene graph is ready. It is halted when the window is destroyed.
     */
    void attachWindow(QQuickWindow *window);

private:

    void setState(VMState state);
    void windowDidOpen();
    void windowDidClose();


    //
    // Interface required by VMWindow
    //

public:

    // Indicates that nothing can be saved into the RVM. Also true without an RVM
    Q_PROPERTY(bool readOnly READ getReadOnly NOTIFY rvmChanged)
    bool getReadOnly() const { return !rvm || rvm->manifest.isReadOnly(); }

    // Reports a fatal error to the Hub, which shows it to the user
    Q_INVOKABLE void notifyFatalError(const QString &title, const QString &text);


    //
    // Saving the machine
    //

public:

    // Indicates whether the machine is stored in an RVM
    Q_PROPERTY(bool hasRVM READ hasRVM NOTIFY rvmChanged)
    Q_PROPERTY(QString uuid READ getUUID NOTIFY rvmChanged)
    Q_PROPERTY(QString name READ getName NOTIFY rvmChanged)

    bool hasRVM() const { return rvm.has_value(); }
    QString getUUID() const;

    // Returns the location of the machine (empty if there is none)
    std::filesystem::path getRVMPath() const { return rvm ? rvm->path : std::filesystem::path(); }
    QString getName() const;

    /* Ask the emulator thread to save the workspace, the whole machine, or a
     * snapshot. The functions return at once; busy() is true until the core
     * reports the result. They return false if nothing was started.
     *
     * saveAsAsync() stores the machine in a new RVM and continues with it.
     *
     * saveSnapshotAsync() emits snapshotLimitReached() and starts nothing if
     * the storage is full and the preferences say that the user has to be asked.
     */
    Q_INVOKABLE bool saveWorkspaceAsync();
    Q_INVOKABLE bool saveAsAsync(const QUrl &url);
    Q_INVOKABLE bool saveSnapshotAsync();

    // Proposes a location for saveAsAsync()
    Q_INVOKABLE QUrl saveAsUrl() const;

    bool busy() const override { return m_savingWorkspace || m_savingAs || m_savingSnapshot || m_hibernating; }

    // Saves the machine before the window closes. Emits hibernated() at the end
    Q_INVOKABLE void hibernate(bool hibernateSnapshot, bool hibernateWorkspace);

    // Restores the latest snapshot of the RVM
    Q_INVOKABLE void revertSnapshot();

    // Shows the snapshot folder of the RVM in the file browser
    Q_INVOKABLE void browseSnapshots();

    // Manages the number of snapshots
    Q_INVOKABLE bool isSnapshotStorageFull() const;
    Q_INVOKABLE void shrinkSnapshotStorage(int count);

private:

    // Called when the emulator thread reports the result of a save
    void snapshotDidSave(std::exception_ptr exception);
    void hibernateDidFinish(std::exception_ptr exception);

    // Renews the copy of the RVM's details
    void refreshRVM();

    // Hands the snapshot capacity from the preferences to the core
    void applySnapshotLimit();

    // Processes a JSON-RPC packet of the Hub
    void rpcReceive(const std::string &payload);

    /* Makes the metrics server (Prometheus) available to the Hub. If the server
     * is off, or its port is used by another program, it is started on the
     * proposed port. Once the server is running, the Hub is informed about the
     * port with a "metricsPort" notification. Until then, the Hub repeats the
     * request.
     */
    void provideMetrics(int port);


    //
    // Controlling the machine
    //

public:

    Q_PROPERTY(bool isPoweredOn READ isPoweredOn NOTIFY stateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(QString infoMessage READ infoMessage NOTIFY infoMessageChanged)

    bool isPoweredOn() const { return m_state == VMState::PAUSED || m_state == VMState::RUNNING; }
    bool isRunning() const { return m_state == VMState::RUNNING; }
    bool isPaused() const { return m_state == VMState::PAUSED; }

    // Describes the latest event reported by the core (e.g., why it paused)
    QString infoMessage() const { return m_infoMessage; }

    Q_INVOKABLE void powerOnOrOff();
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

    // Presses a button of the console for a moment
    Q_INVOKABLE void pressSelect() { pressButton(tiara::PanelSwitch::SELECT); }
    Q_INVOKABLE void pressReset() { pressButton(tiara::PanelSwitch::RESET); }

    // Moves a switch of the console
    Q_INVOKABLE void toggleColor() { toggleSwitch(tiara::PanelSwitch::COLOR); }
    Q_INVOKABLE void toggleDifficultyA() { toggleSwitch(tiara::PanelSwitch::DIFF_A); }
    Q_INVOKABLE void toggleDifficultyB() { toggleSwitch(tiara::PanelSwitch::DIFF_B); }

private:

    void setSwitch(tiara::PanelSwitch s, bool value);
    void pressButton(tiara::PanelSwitch s);
    void toggleSwitch(tiara::PanelSwitch s);


    //
    // Handling subcomponents
    //

public:

    Q_PROPERTY(Si2600ConfigController *configController READ getConfigController CONSTANT)
    Q_PROPERTY(Si2600InfoController *info READ getInfoController CONSTANT)
    Q_PROPERTY(Si2600ActivityController *activityController READ getActivityController CONSTANT)
    Q_PROPERTY(Si2600CPUController *cpuController READ getCPUController CONSTANT)
    Q_PROPERTY(Si2600MemoryController *memoryController READ getMemoryController CONSTANT)
    Q_PROPERTY(Si2600PIAController *piaController READ getPIAController CONSTANT)
    Q_PROPERTY(Si2600TIAController *tiaController READ getTIAController CONSTANT)
    Q_PROPERTY(Si2600AudioController *audioController READ getAudioController CONSTANT)
    Q_PROPERTY(Si2600XRayController *xrayController READ getXRayController CONSTANT)
    Q_PROPERTY(Si2600LogicAnalyzerController *logicAnalyzerController READ getLogicAnalyzerController CONSTANT)
    Q_PROPERTY(Si2600EventController *eventController READ getEventController CONSTANT)
    Q_PROPERTY(Si2600MediaController *media READ media CONSTANT)
    Q_PROPERTY(ShaderModel *shaderModel READ getShaderModel CONSTANT)
    Q_PROPERTY(Si2600Renderer *renderer READ getRenderer WRITE setRenderer NOTIFY rendererChanged)

    Si2600ConfigController *getConfigController() const { return m_configController.get(); }
    Si2600InfoController *getInfoController() const { return m_infoController.get(); }
    Si2600ActivityController *getActivityController() const { return m_activityController.get(); }
    Si2600CPUController *getCPUController() const { return m_cpuController.get(); }
    Si2600MemoryController *getMemoryController() const { return m_memoryController.get(); }
    Si2600PIAController *getPIAController() const { return m_piaController.get(); }
    Si2600TIAController *getTIAController() const { return m_tiaController.get(); }
    Si2600AudioController *getAudioController() const { return m_audioController.get(); }
    Si2600XRayController *getXRayController() const { return m_xrayController.get(); }
    Si2600LogicAnalyzerController *getLogicAnalyzerController() const { return m_logicAnalyzerController.get(); }
    Si2600EventController *getEventController() const { return m_eventController.get(); }
    Si2600MediaController *media() const { return m_mediaController.get(); }
    ShaderModel *getShaderModel() const { return m_shaderModel.get(); }

    Si2600Renderer *getRenderer() const { return m_renderer; }
    void setRenderer(Si2600Renderer *ptr);


    //
    // Managing the display state
    //

public:

    Q_PROPERTY(bool retroShell READ getRetroShell WRITE setRetroShell NOTIFY retroShellChanged)
    Q_PROPERTY(bool debugPanel READ getDebugPanel WRITE setDebugPanel NOTIFY debugPanelChanged)
    Q_PROPERTY(int format READ format WRITE setFormat NOTIFY formatChanged)

    // Shows the entire texture, including the blank areas. Not saved
    Q_PROPERTY(bool zoomedOut READ isZoomedOut WRITE setZoomedOut NOTIFY zoomedOutChanged)

    bool isZoomedOut() const { return m_zoomedOut; }
    void setZoomedOut(bool value) {

        if (m_zoomedOut != value) { m_zoomedOut = value; emit zoomedOutChanged(); }
    }

    bool getRetroShell() const { return m_retroShell; }
    void setRetroShell(bool value);

    bool getDebugPanel() const { return m_debugPanel; }
    void setDebugPanel(bool value);
    Q_INVOKABLE void toggleDebugPanel() { setDebugPanel(!m_debugPanel); }

    int format() const { return m_format; }
    void setFormat(int value);

    bool isHex() const { return m_format == 0 || m_format == 1; }
    bool isPadded() const { return m_format == 1 || m_format == 3; }

private:

    // Hands the keyboard to the machine or back to the app, depending on the
    // focus of the window and the visibility of RetroShell
    void updateKeyboardCapture();


    //
    // Working with RetroShell
    //

public:

    Q_PROPERTY(QString retroShellText READ getRetroShellText NOTIFY retroShellTextChanged)
    Q_PROPERTY(int cursorPos READ getCursorPos NOTIFY retroShellTextChanged)

    QString getRetroShellText() const;
    int getCursorPos() const;

    Q_INVOKABLE void pressRetroShellKey(int key, int modifiers, const QString &text);


    //
    // Controlling input devices
    //

public:

    Q_PROPERTY(bool mouseCaptured READ mouseCaptured NOTIFY captureChanged)

    Q_INVOKABLE void captureMouse() { inputManager.setCaptureMouse(true); }
    Q_INVOKABLE void releaseMouse() { inputManager.setCaptureMouse(false); }
    Q_INVOKABLE void captureOrReleaseMouse() { mouseCaptured() ? releaseMouse() : captureMouse(); }
    bool mouseCaptured() const { return inputManager.getCaptureMouse(); }

    // Methods from InputManagerDelegate
    void keyDown(QKeyEvent *event, KeyModifier modifiers) override { keyEvent(event, true); }
    void keyUp(QKeyEvent *event, KeyModifier modifiers) override { keyEvent(event, false); }
    void capsLock(bool state) override;
    void mouseDxDy(int port, u64 timestamp, float dx, float dy) override;
    void mouseButton(int port, u64 timestamp, int button, bool down) override;
    void shakeDetected() override;
    void joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5]) override;
    void warpToCenter() override;

    /* Turns the paddles that are controlled by a joystick or by keys. They keep
     * turning as long as the stick is held, so this function is called once per
     * frame.
     */
    void movePaddles();

private:

    // Returns the device that is connected to a control port of the console
    tiara::ControlPortDevice connectedDevice(int port) const;

    // Operates the buttons of the console and the keypads
    void keyEvent(QKeyEvent *event, bool down);

    // Presses or releases a button of the console with a key
    void holdSwitch(tiara::PanelSwitch s, bool down);

    // Releases everything that is held down by a key
    void releaseHeldKeys();

    // The buttons and keypad keys that are held down by a key
    std::set<tiara::PanelSwitch> m_heldSwitches;
    std::set<std::pair<int, tiara::KeypadKey>> m_heldKeypadKeys;


    //
    // Methods from AudioControllerDelegate
    //

public:

    void linkAudioSink(QAudioSink *sink, QAudioFormat &format) override;


    //
    // Processing messages
    //

public:

    // Receives the messages of the emulator thread (on the GUI thread)
    void process(const tiara::Message &msg, const std::string &attachment, std::exception_ptr exception);

    // Updates the user interface. Called periodically by a timer
    void tick();

private:

    // Updates all open inspectors
    void refreshInspectors();

    // Logs a failed configuration request
    void logConfigError(const tiara::ConfigMsg &cfg, std::exception_ptr exception);

signals:

    // Breakpoints, watchpoints, or beam traps have changed
    void guardsChanged();

    void stateChanged();
    void infoMessageChanged();
    void retroShellChanged();
    void debugPanelChanged();
    void captureChanged();
    void retroShellTextChanged();
    void rendererChanged();
    void formatChanged();
    void zoomedOutChanged();

    // Lets the window go away. VMWindow calls this signal like a method.
    void shutdown();

    void rvmChanged();

    // Emitted when the machine has been saved and the window may close
    void hibernated();

    // Emitted when the user has to be asked before the oldest snapshot goes
    void snapshotLimitReached();
};
