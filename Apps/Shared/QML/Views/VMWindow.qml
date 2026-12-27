import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Silicium.Preferences
import Sulfur

/* The common base of the emulator windows (SiC64Window and SiAmWindow).
 */
ApplicationWindow {

    id: root

    /* The default size, the same in all apps. It leaves room for a canvas of
     * the default height below the command bar and above the status bar. The
     * exact value is computed when the window opens (see setCanvasHeight).
     */
    width: 800
    height: 652
    minimumWidth: 400
    minimumHeight: 300

    // The window's chrome (set by the concrete window)
    property SiChrome chromeRef: null

    // The machine of the window (set by the concrete window). Needs isRunning,
    // run() and pause().
    property var controllerRef: null

    // The window's actions (set by the concrete window). Needs toolbarShortcut.
    property var actionsRef: null

    //
    // Fullscreen
    //

    property bool wasFullScreen: false

    onVisibilityChanged: function(visibility) {

        const isFullScreen = visibility === Window.FullScreen

        if (chromeRef) {

            if (isFullScreen && !wasFullScreen) {

                // Entering fullscreen: hide the chrome to maximize canvas space
                chromeRef.showCommandBar = false
                chromeRef.showStatusBar = false

            } else if (!isFullScreen && wasFullScreen) {

                // Leaving fullscreen: bring everything back
                chromeRef.showCommandBar = true
                chromeRef.showStatusBar = true
            }
        }

        wasFullScreen = isFullScreen
    }

    //
    // Focus
    //

    // Set while the window is in the background, if the machine was running
    property bool lostFocusWhileRunning: false

    // If the preferences say so, the machine pauses while the window is in the
    // background, and carries on if it was running when the window comes back
    onActiveChanged: {

        if (!controllerRef) return

        if (active) {

            if (Preferences.pauseWhileInBackground) {
                if (lostFocusWhileRunning) controllerRef.run()
            }

        } else {

            lostFocusWhileRunning = controllerRef.isRunning
            if (Preferences.pauseWhileInBackground) {
                controllerRef.pause()
            }
        }
    }

    //
    // Window size
    //

    // The item the emulator texture is drawn on (a CanvasWrapper)
    property var canvasRef: null

    // The height of the canvas in a new window. As the canvas is 4:3 in all
    // apps, all windows open with the same size (800 x 600 plus the chrome).
    readonly property int defaultCanvasHeight: 600

    // Resizes the window such that the canvas gets a certain height
    function setCanvasHeight(canvasHeight) {

        if (!canvasRef) return
        if (visibility !== Window.Windowed && visibility !== Window.Hidden) return

        const canvasWidth = canvasHeight * canvasRef.aspectRatio

        const extraWidth = width - canvasRef.width
        const extraHeight = height - canvasRef.height

        // Stay on the screen
        const maxWidth = screen ? screen.desktopAvailableWidth : width
        const maxHeight = screen ? screen.desktopAvailableHeight : height

        width = Math.min(Math.round(canvasWidth + extraWidth), maxWidth)
        height = Math.min(Math.round(canvasHeight + extraHeight), maxHeight)
    }

    /* Resizes the window such that a line of the emulator texture is a fixed
     * number of lines on the screen, i.e. a fixed number of physical pixels.
     */
    function adjustWindowSize() {

        if (!controllerRef || !controllerRef.renderer) return

        // Use 4 physical pixels per line on a hires display, 2 on a regular one
        const pixelRatio = screen ? screen.devicePixelRatio : 1
        const pixelsPerLine = pixelRatio > 1 ? 4 : 2
        const lines = pixelsPerLine * controllerRef.renderer.visibleLines()

        setCanvasHeight(lines / pixelRatio)
    }

    // Set once the window has been sized for the first time (see below)
    property bool sizing: false
    property bool sized: false

    Connections {

        target: root
        enabled: !root.sized

        function onAfterSynchronizing() {

            if (root.sizing) return
            root.sizing = true

            // Not inside the signal, as the render loop is waiting for us
            Qt.callLater(function () {
                root.setCanvasHeight(root.defaultCanvasHeight)
                root.opacity = 1
                root.sized = true
            })
        }
    }

    //
    // Hints
    //

    SiHintBanner {

        id: hintBanner
    }

    function showToolbarHint() {

        Qt.callLater(function () {

            if (!chromeRef.showCommandBar) {
                hintBanner.showHint(qsTr("Recover toolbar by pressing %1")
                    .arg(Shortcuts.nativeText(actionsRef.toolbarShortcut)))
            }
        })
    }

    //
    // Closing
    //

    /* The window refuses the first close and goes away only once the machine
     * has been put away, because everything from here on is asynchronous: a
     * dialog is waiting for an answer, and a window that closed underneath it
     * would take the answer -- and the machine -- with it.
     *
     *    1. Pause the machine
     *    2. Optional: ask what to save (hibernation dialog)
     *    3. hibernate(), which saves in the background and reports its
     *       progress to the status bar, and says when it is done
     *       (onHibernated)
     *    4. byebye()
     *
     * The machine (controllerRef) needs a readOnly property, the methods
     * pause(), hibernate(snapshot, workspace) and shutdown(), and the
     * hibernated and shutdown signals.
     */

    // True once the controller reported that it has wound down
    property bool shutdownInProgress: false

    onClosing: function(closeEvent) {

        if (shutdownInProgress) return

        // Prevent the window from closing immediately
        closeEvent.accepted = false

        controllerRef.pause()

        if (controllerRef.readOnly) {
            byebye()
        } else if (Preferences.showHibernationDialog) {
            hibernationDialog.open()
        } else {
            hibernate(Preferences.hibernateSnapshot, Preferences.hibernateWorkspace)
        }
    }

    function hibernate(snapshot, workspace) {

        // Asynchronous: the machine goes away from onHibernated
        if (snapshot || workspace) {

            controllerRef.hibernate(snapshot, workspace)
            return
        }

        byebye()
    }

    // Goes away right now, without pausing, asking or hibernating
    function byebye() {

        controllerRef.shutdown()
    }

    SiHibernationDialog {

        id: hibernationDialog
        parent: Overlay.overlay

        onAboutToShow: snapshotStorageFull = root.controllerRef.isSnapshotStorageFull()

        onConfirmed: (snapshot, workspace) => root.hibernate(snapshot, workspace)
    }

    //
    // Saving under a new name
    //

    /* The machine (controllerRef) needs the methods saveAsUrl() and
     * saveAsAsync(url).
     */
    function saveAs() {

        saveAsDialog.selectedFile = controllerRef.saveAsUrl()
        saveAsDialog.open()
    }

    FileDialog {

        id: saveAsDialog
        title: qsTr("Save As")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Virtual Machines (*.rvm)")]
        defaultSuffix: "rvm"

        onAccepted: root.controllerRef.saveAsAsync(selectedFile)
    }

    //
    // Notifications
    //

    SuNotificationCenter {

        id: notifications

        // Starts above the status bar (if it is shown) instead of overlapping it
        readonly property real statusBarHeight: root.chromeRef ? root.chromeRef.height - root.chromeRef.overlayEnd : 0

        anchors.bottomMargin: Style.largeSpacing + statusBarHeight
        maxWidth: root.width - 2 * Style.largeSpacing
        maxHeight: root.height - 2 * Style.largeSpacing - statusBarHeight
        watchdog: 4000
        z: 999
    }

    // Shows a notification. The machine's own notifications arrive here too.
    function showNotification(title, message) {

        notifications.show(title, message)
    }

    //
    // Errors
    //

    SuUserDialog {

        id: errorDialog
        sound: true
    }

    // The dialog, for the windows that use it for other questions as well.
    // (Named apart from the id: an alias whose name is the id it targets
    // resolves to undefined.)
    property alias userDialog: errorDialog

    // Shows a modal error dialog with a single OK button. Used for errors
    // reported by the machine and for actions that can't be carried out.
    function showError(title, text) {

        errorDialog.titleText = title
        errorDialog.bodyText = text
        errorDialog.buttons = Dialog.Ok
        errorDialog.okLabel = qsTr("OK")

        // Clear any callback left over from a previous use of the dialog --
        // a plain error has no accept action
        errorDialog.acceptedCallback = null
        errorDialog.open()
    }

    //
    // Archives
    //

    SiArchiveDialog {

        id: archiveDialog
    }

    /* Calls 'proceed' with the URL of a medium the user has dropped or selected.
     * If it is an archive, the URL refers to a file inside. The user is asked
     * if there are several files with one of the given suffixes.
     */
    function chooseMedium(url, suffixes, proceed) {

        archiveDialog.choose(url, suffixes, proceed)
    }

    //
    // Lifetime
    //

    /* The window is created hidden. To get the proper aspect ratio from the
     * first visible frame on, it is shown with zero opacity and sized as soon
     * as the scene graph has synchronized for the first time. Only then has
     * the chrome (title bar, toolbar, status bar) its final height, which the
     * size computation needs.
     *
     * Without the Hub, nobody tells us about changed preferences: say so,
     * once, when the window is up. (The machine is set by the concrete window,
     * whose bindings are in place by now.)
     */
    Component.onCompleted: {

        // Show the window invisibly, size it once the chrome is laid out
        opacity = 0
        visible = true

        if (controllerRef && !controllerRef.launchedByHub) {

            showNotification(
                qsTr("Started as a stand-alone app"),
                qsTr("This application is designed to be launched from within Silicium. " +
                    "Running it as a stand-alone app limits some functionality. For example, " +
                    "preference changes made in Silicium won't take effect until the application " +
                    "is restarted."))
        }
    }

    //
    // Connections
    //

    Connections {

        target: root.controllerRef

        // Worth saying, not worth interrupting for -- e.g. that a hard drive
        // just created is too large to travel in a snapshot.
        function onShowNotification(title, message) {

            root.showNotification(title, message)
        }

        // What the machine reports when an action of ours fails, e.g. loading
        // a snapshot from a machine that has none
        function onShowError(title, text) {

            root.showError(title, text)
        }

        // Fatal error (delegated to the Hub)
        function onShowFatalError(title, text) {

            // Hand the message to the Hub over the RPC link rather than
            // showing it here: a fatal error means this window is in no state
            // to be used, and the Hub outlives it. If we were started
            // standalone there is no Hub listening, so the packet is dropped
            // and the log line below is all that remains.
            console.warn("Fatal error:", title, "-", text)
            root.controllerRef.notifyFatalError(title, text)

            // Then go away. byebye() rather than close(): close() would run
            // the normal shutdown sequence, which pauses and then asks
            // whether to hibernate -- neither a dialog on a dead window nor
            // persisting the state that just failed makes sense here. The
            // notification above is already on the wire (the stdio transport
            // flushes every packet), so quitting cannot lose it.
            root.byebye()
        }

        // Everything is saved: the machine can go
        function onHibernated() {

            root.byebye()
        }

        // The machine has wound down
        function onShutdown() {

            root.shutdownInProgress = true
            Qt.quit()
        }

        // The snapshot storage is full: ask before the oldest snapshot goes
        function onSnapshotLimitReached() {

            userDialog.titleText = qsTr("Snapshot Limit Reached")
            userDialog.bodyText = qsTr("The snapshot storage has reached maximum capacity. If you continue, the oldest snapshot will be deleted.")
            userDialog.buttons = Dialog.Cancel | Dialog.Ok
            userDialog.okLabel = qsTr("OK")
            userDialog.acceptedCallback = function () {

                root.controllerRef.shrinkSnapshotStorage(Preferences.maxSnapshots - 1)
                root.controllerRef.saveSnapshotAsync()
            }
            userDialog.open()
        }
    }
}
