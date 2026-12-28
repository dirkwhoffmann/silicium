// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#pragma once

#include "Controller.h"
#include "AudioController.h"
#include "RVMFile.h"
#include "Renderer.h"
#include <QJsonValue>
#include <QTimer>
#include <QUrl>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class QCoreApplication;

/* Base class of the controllers that run a virtual machine (SiC64Controller,
 * SiAmController, Si2600Controller).
 *
 * It takes care of
 *
 *   - the command line and the emulator window (starting the core when the
 *     window opens, and halting it when the window closes),
 *   - the state of the machine and its window (power state, RetroShell, debug
 *     panel, number format, and who gets the keyboard and the mouse),
 *   - the RVM the machine is stored in (saving the workspace, saving and
 *     restoring snapshots, "Save As", and hibernating), and
 *   - the connection with the Hub.
 *
 * The class doesn't know the emulator core. It reaches it by the functions
 * starting with "core", which the derived classes provide.
 */
class MachineController : public Controller {

    Q_OBJECT

protected:

    // Location of an RVM and a copy of its manifest
    struct RVM {

        std::filesystem::path path;
        retro::vault::Manifest manifest;
    };

    /* The RVM this machine is stored in. The core owns the RVM. The copy is
     * taken when the RVM is opened (see parseArguments in the derived classes)
     * and renewed whenever the core reports a change (see refreshRVM).
     */
    std::optional<RVM> rvm;

    // State of the metrics server (Prometheus)
    struct MetricsServer {

        bool enabled;
        bool running;
        bool failed;
        int port;
    };

    // Describes the app (see parseArguments)
    struct AppInfo {

        retro::vault::Platform platform;
        QString description;
        QString files;
        QString system; // With article, e.g., "a C64"
        QStringList models;
    };


    //
    // Components
    //

    // Video renderer (nullptr while there is no window)
    Renderer *m_renderer = nullptr;

    // Audio backend
    AudioController m_audio;

    /* Triggers tick() while the window is open. The frames of the emulator
     * window can't be used for this, because the system draws them rarely or
     * not at all while other windows cover it.
     */
    QTimer m_tickTimer;


    //
    // State
    //

    // State of the virtual machine
    VMState m_state = VMState::HIBERNATED;

    // Number format of the inspectors
    // 0 = hex, 1 = hex zero-padded, 2 = decimal, 3 = decimal zero-padded
    int m_format = 0;

    // Indicates that retroShellTextChanged() has to be emitted (see tick() in
    // the derived classes)
    bool m_retroShellIsDirty = false;

private:

    // Commands given on the command line
    std::vector<std::string> execCommands;

    // Describes why the app could not be launched (see parseArguments)
    QString errorMessage;

    // The cause of the failure, if known (shown below errorMessage)
    QString errorDetails;

    // Describes why the emulator has paused (empty if there is nothing to tell)
    QString m_infoMessage;

    // Indicates whether RetroShell is open
    bool m_retroShell = false;

    // Indicates whether the debug panel is visible
    bool m_debugPanel = false;

    // Indicates if the emulator window shows the entire texture
    bool m_zoomedOut = false;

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
    // Methods
    //

public:

    explicit MachineController(QObject *parent = nullptr);

    /* Parses the command line, opens the RVM it names, and collects the
     * commands to execute. Returns false and sets the error message if the
     * arguments are invalid or the RVM could not be opened.
     */
    bool parseArguments(const QCoreApplication &app);

    const QString &getErrorMessage() const { return errorMessage; }
    const QString &getErrorDetails() const { return errorDetails; }

    // Launches the emulator thread and prepares the app
    virtual void initialize() = 0;

    /* Detaches the core and halts the emulator thread. The order matters: The
     * thread posts a message when it terminates, so halting it first would
     * trigger the very message that must not arrive anymore.
     */
    void shutDown() { coreRemoveListener(); coreHalt(); }


    //
    // Managing the window
    //

public:

    Q_PROPERTY(Renderer *renderer READ renderer WRITE setRenderer NOTIFY rendererChanged)

    Renderer *renderer() const { return m_renderer; }
    void setRenderer(Renderer *ptr);

    /* Connects the controller with the window. The machine is started once the
     * scene graph is ready. It is halted when the window is destroyed.
     */
    void attachWindow(QQuickWindow *window);

protected:

    virtual void windowDidOpen();
    void windowDidClose();

    // Updates the user interface. Called periodically while the window is open
    virtual void tick() = 0;


    //
    // Querying the state of the machine
    //

public:

    Q_PROPERTY(VMState state READ getState NOTIFY stateChanged)
    Q_PROPERTY(bool isPoweredOn READ isPoweredOn NOTIFY stateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY stateChanged)
    Q_PROPERTY(bool isPaused READ isPaused NOTIFY stateChanged)
    Q_PROPERTY(QString infoMessage READ infoMessage NOTIFY infoMessageChanged)

    VMState getState() const { return m_state; }
    bool isPoweredOn() const { return m_state == VMState::PAUSED || m_state == VMState::RUNNING; }
    bool isRunning() const { return m_state == VMState::RUNNING; }
    bool isPaused() const { return m_state == VMState::PAUSED; }

    // Describes the latest event reported by the core (e.g., why it paused)
    QString infoMessage() const { return m_infoMessage; }

protected:

    // Changes the state and keeps the computer awake if necessary
    void setState(VMState state);

    void setInfoMessage(const QString &message);

    // Called when the core reports a new state
    void didPowerOff();
    void didRun();
    void didPause();
    void didShutdown();


    //
    // Controlling the machine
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

    // The models the machine can be set up as (see setupModel)
    Q_PROPERTY(QStringList models READ models CONSTANT)
    QStringList models() const { return appInfo().models; }

    // Sets the machine up as a certain model and switches it on. A machine that
    // is switched on already is restarted.
    Q_INVOKABLE void powerOnModel(int model);


    //
    // Managing the display state
    //

public:

    Q_PROPERTY(bool debugPanel READ getDebugPanel WRITE setDebugPanel NOTIFY debugPanelChanged)
    Q_PROPERTY(bool zoomedOut READ isZoomedOut WRITE setZoomedOut NOTIFY zoomedOutChanged)
    Q_PROPERTY(int format READ format WRITE setFormat NOTIFY formatChanged)

    bool getDebugPanel() const { return m_debugPanel; }
    void setDebugPanel(bool value);
    Q_INVOKABLE void toggleDebugPanel() { setDebugPanel(!m_debugPanel); }

    // Shows the entire texture, including the blank areas. Not saved
    bool isZoomedOut() const { return m_zoomedOut; }
    void setZoomedOut(bool value) {

        if (m_zoomedOut != value) { m_zoomedOut = value; emit zoomedOutChanged(); }
    }

    // Number format of the inspectors (see m_format)
    int format() const { return m_format; }
    void setFormat(int value);

    bool isHex() const { return m_format == 0 || m_format == 1; }
    bool isPadded() const { return m_format == 1 || m_format == 3; }


    //
    // Working with RetroShell
    //

public:

    Q_PROPERTY(bool retroShell READ getRetroShell WRITE setRetroShell NOTIFY retroShellChanged)
    Q_PROPERTY(QString retroShellText READ getRetroShellText NOTIFY retroShellTextChanged)
    Q_PROPERTY(int cursorPos READ getCursorPos NOTIFY retroShellTextChanged)

    bool getRetroShell() const { return m_retroShell; }
    void setRetroShell(bool value);

    QString getRetroShellText() const { return coreShellText(); }
    int getCursorPos() const { return coreShellCursor(); }

    Q_INVOKABLE void pressRetroShellKey(int key, int modifiers, const QString &text);


    //
    // Capturing the keyboard and the mouse
    //

public:

    Q_PROPERTY(bool keyboardCaptured READ keyboardCaptured NOTIFY captureChanged)
    Q_PROPERTY(bool mouseCaptured READ mouseCaptured NOTIFY captureChanged)

    bool keyboardCaptured() const { return inputManager.getCaptureKeyboard(); }
    bool mouseCaptured() const { return inputManager.getCaptureMouse(); }

    Q_INVOKABLE void captureMouse() { inputManager.setCaptureMouse(true); }
    Q_INVOKABLE void releaseMouse() { inputManager.setCaptureMouse(false); }
    Q_INVOKABLE void captureOrReleaseMouse() { mouseCaptured() ? releaseMouse() : captureMouse(); }

    // Methods from InputManagerDelegate
    void shakeDetected() override;
    void warpToCenter() override;

protected:

    // Hands the keyboard to the virtual machine or back to the app, from the
    // window's focus and whether RetroShell is up. Call after either changes.
    void updateKeyboardCapture();


    //
    // Querying the RVM
    //

public:

    // Indicates whether the machine is stored in an RVM
    Q_PROPERTY(bool hasRVM READ hasRVM NOTIFY rvmChanged)

    // Indicates that nothing can be saved into the RVM. Also true without an RVM
    Q_PROPERTY(bool readOnly READ getReadOnly NOTIFY rvmChanged)

    Q_PROPERTY(QString uuid READ getUUID NOTIFY rvmChanged)
    Q_PROPERTY(QString name READ getName NOTIFY rvmChanged)

    bool hasRVM() const { return rvm.has_value(); }
    bool getReadOnly() const { return !rvm || rvm->manifest.isReadOnly(); }
    QString getUUID() const;
    QString getName() const;

    // Returns the location of the machine (empty if there is none)
    std::filesystem::path getRVMPath() const { return rvm ? rvm->path : std::filesystem::path(); }


    //
    // Saving the machine
    //

public:

    // Indicates whether the emulator thread is saving
    bool busy() const override { return m_savingWorkspace || m_savingAs || m_savingSnapshot || m_hibernating; }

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

    /* Saves a snapshot and/or the workspace before the window closes. Returns at
     * once; hibernated() says when it is over.
     */
    Q_INVOKABLE void hibernate(bool hibernateSnapshot, bool hibernateWorkspace);


    //
    // Managing snapshots
    //

public:

    // Restores the latest snapshot
    Q_INVOKABLE void revertSnapshot();

    // Shows the snapshot folder in the file browser
    Q_INVOKABLE void browseSnapshots();

    // Indicates whether the snapshot storage has reached its limit
    Q_INVOKABLE bool isSnapshotStorageFull() const;

    // Deletes the oldest snapshots until 'count' are left
    Q_INVOKABLE void shrinkSnapshotStorage(int count);


    //
    // Talking to the Hub
    //

public:

    /* Hands a fatal error to the Hub. Fatal errors are the ones this window
     * cannot recover from, so the Hub -- which outlives us -- shows the dialog
     * instead (see HubController::processRpcPacket()).
     */
    Q_INVOKABLE void notifyFatalError(const QString &title, const QString &text);

private:

    // Sends a JSON-RPC notification to the Hub. Failures are only logged
    void notifyHub(const QString &method, const QJsonValue &params);

    /* Makes the metrics server (Prometheus) available to the Hub. If the server
     * is off, or its port is used by another program, it is started on the
     * proposed port. Once the server is running, the Hub is informed about the
     * port with a "metricsPort" notification. Until then, the Hub repeats the
     * request.
     */
    void provideMetrics(int port);


    //
    // Processing messages (called by the derived classes)
    //

protected:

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

    // Called when the RPC server has received a packet from the Hub or sent one
    void rpcDidReceive(const std::string &payload);
    void rpcDidSend(const std::string &payload);


    //
    // Accessing the core (provided by the derived classes)
    //

protected:

    // Describes the app
    virtual AppInfo appInfo() const = 0;

    // Sets the machine up as one of the models listed in appInfo()
    virtual void setupModel(int model) = 0;

    // Starts the machine when the window opens, and halts the emulator thread
    // when it closes
    virtual void coreLoadVm(const std::filesystem::path &path) = 0;
    virtual void corePowerOn() = 0;
    virtual void coreExecScript(const std::string &command) = 0;
    virtual void coreHalt() = 0;

    // Stops the core from sending messages to this class
    virtual void coreRemoveListener() = 0;

    // Controls the machine. coreRun() switches it on if necessary
    virtual void corePowerOff() = 0;
    virtual void coreRun() = 0;
    virtual void corePause() = 0;
    virtual void coreHardReset() = 0;
    virtual void coreSoftReset() = 0;

    // Returns the RVM the core works with
    virtual std::optional<RVM> coreRVM() const = 0;

    // Start a save on the emulator thread
    virtual void coreSaveWorkspace() = 0;
    virtual void coreSaveAs(const std::filesystem::path &path) = 0;
    virtual void coreHibernate(bool workspace, bool snapshot) = 0;
    virtual void coreSaveSnapshot() = 0;

    // Manage the snapshots of the RVM. SNAPSHOT_RESTORED reports the end of a load
    virtual void coreLoadSnapshot(const utl::UUID &uuid) = 0;
    virtual void coreRemoveSnapshot(const utl::UUID &uuid) = 0;
    virtual void coreSetSnapshotLimit(int count) = 0;

    // Sends a packet through the RPC server. Throws an exception on failure
    virtual void coreSendRpc(const std::string &packet) = 0;

    // Manage the metrics server
    virtual MetricsServer coreMetricsServer() const = 0;
    virtual void coreStartMetricsServer(int port) = 0;

    // Access RetroShell
    virtual QString coreShellText() const = 0;
    virtual int coreShellCursor() const = 0;

    // Types a special key (returns false if 'key' is none) or a character
    virtual bool corePressShellKey(int key, int modifiers) = 0;
    virtual void corePressShellKey(char c) = 0;

    // Translates a Qt key into a special key of RetroShell. Each core has its
    // own enumeration, which is passed as template parameter.
    template <class RSKey> static std::optional<RSKey> shellKey(int key, int modifiers);

    // Releases all keys the machine sees as held down
    virtual void releaseHeldKeys() = 0;

    // Updates all inspectors on screen
    virtual void refreshInspectors() = 0;

    // The name "Save As" proposes for a machine that has none
    virtual QString defaultName() const { return { }; }

private:

    // Proposes a location for "Save As". A read-only machine may reside in a
    // temporary folder, so the user's documents folder is proposed instead.
    static QUrl proposeSaveAsUrl(const std::filesystem::path &rvm, const QString &name, bool readOnly);

    /* Converts the location the user has chosen for "Save As" to a path. The
     * core refuses to replace an existing item. The file dialog has asked the
     * user already, so the item is moved to the trash, unless it is the
     * machine itself ('rvm'). Throws an exception if that fails.
     */
    static std::filesystem::path prepareSaveAs(const QUrl &url, const std::filesystem::path &rvm);


    //
    // Signals
    //

signals:

    // Lets the window go away. VMWindow calls this signal like a method.
    void shutdown();

    // Breakpoints, watchpoints, or beam traps have changed
    void guardsChanged();

    void rendererChanged();
    void stateChanged();
    void infoMessageChanged();
    void debugPanelChanged();
    void zoomedOutChanged();
    void formatChanged();
    void retroShellChanged();
    void retroShellTextChanged();
    void captureChanged();

    // The RVM or its manifest has changed
    void rvmChanged();

    // Emitted when hibernate() is done, however it went
    void hibernated();

    // Emitted when the user has to be asked before the oldest snapshot goes
    void snapshotLimitReached();
};

template <class RSKey> std::optional<RSKey>
MachineController::shellKey(int key, int modifiers)
{
    if (modifiers & Qt::ControlModifier) {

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
}
