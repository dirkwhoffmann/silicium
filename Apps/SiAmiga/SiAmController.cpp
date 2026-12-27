// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "SiAmController.h"
#include "SiAmRenderer.h"
#include "Logger.h"
#include "AppController.h"
#include "MachineFactory.h"
#include "Preferences.h"
#include "SleepGuard.h"
#include "Images/ImageError.h"
#include "Roms/RomManager.h"
#include "utl/abilities/Hashable.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QCursor>
#include <QDesktopServices>
#include <QDir>
#include <QThreadPool>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QStandardPaths>

using namespace vamiga;
using retro::vault::ImageError;
using retro::vault::SnapshotInfo;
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

    auto *con = static_cast<SiAmController *>(const_cast<void *>(listener));

    QMetaObject::invokeMethod(con, [con, msg, exception, att = std::string(msg.str ? msg.str : "")] {
        con->process(msg, att, exception);
    }, Qt::QueuedConnection);
}

SiAmController::SiAmController()
{
    LogTask task("Creating SiAmController...");

    // Keep the mouseCaptured/keyboardCaptured properties in sync with the
    // input manager, which owns the actual capture state.
    connect(&inputManager, &InputManager::captureMouseChanged,    this, &SiAmController::captureChanged);
    connect(&inputManager, &InputManager::captureKeyboardChanged, this, &SiAmController::captureChanged);
    connect(&m_tickTimer, &QTimer::timeout, this, &SiAmController::tick);

    // Connect control port 0 to the mouse (device 1, see
    // InputManager::updateDevices()), the usual setup on an Amiga
    inputManager.setPort0(1);

    m_activityController = make_unique<SiAmActivityController>(this);
    m_configController = make_unique<SiAmConfigController>(this);
    m_keyboardController = make_unique<SiAmKeyboardController>(this);
    m_remoteController = make_unique<SiAmRemoteController>(this);
    m_infoController = make_unique<SiAmInfoController>(this);
    m_ciaController = make_unique<SiAmCIAController>(this);
    m_eventController = make_unique<SiAmEventController>(this);
    m_memoryController = make_unique<SiAmMemoryController>(this);
    m_copperController = make_unique<SiAmCopperController>(this);
    m_blitterController = make_unique<SiAmBlitterController>(this);
    m_agnusController = make_unique<SiAmAgnusController>(this);
    m_paulaController = make_unique<SiAmPaulaController>(this);
    m_logicAnalyzerController = make_unique<SiAmLogicAnalyzerController>(this);
    m_xrayController = make_unique<SiAmXRayController>(this);
    m_cpuController = make_unique<SiAmCPUController>(this);
    m_deniseController = make_unique<SiAmDeniseController>(this);
    m_portController = make_unique<SiAmPortController>(this);
    m_mediaController = make_unique<SiAmMediaController>(this);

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

SiAmController &
SiAmController::instance()
{
    static SiAmController controller;
    return controller;
}

VAmiga &
SiAmController::core()
{
    static VAmiga core;
    return core;
}

void
SiAmController::initialize()
{
    // Point RomManager at the Rom library and scan it once. Nothing but this
    // class and SiAmConfigController::copyToLibrary() ever write here, so
    // there's nothing to watch for and nothing that would need a rescan later.
    auto romDir = romLibraryDir();
    QDir().mkpath(romDir);
    installBundledRomFiles(romDir);

    auto &romManager = retro::vault::RomManager::shared();
    romManager.addFolder(fs::path(romDir.toStdString()));
    romManager.scanFolders();

    // Registering the listener and starting the emulator thread happen
    // together. This has to come first, because the ROMs below are plugged
    // in by the emulator thread.
    core().launch(this, ::process);

    // Keep the high scores and saved games of the CD32 in a file. All machines
    // share it. It sits in the app's data folder, next to the Rom library.
    const auto appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    core().mem.setNvramPath(QDir(appData).filePath("cd32.nvr").toStdWString());

    // Do the same with the bookmarks and preferences of the CDTV
    core().mem.setBatteryRamPath(QDir(appData).filePath("cdtv.nvr").toStdWString());

    // Start with the AROS Kickstart replacement. It is free, bundled with the
    // app, and has been copied to the Rom library above.
    if (auto path = romManager.getRomCRC32(retro::vault::CRC32_AROS_20260820)) {
        core().mem.loadRom(*path);
    } else {
        qCWarning(siLog) << "Failed to locate the bundled AROS Kickstart replacement.";
    }
    if (auto path = romManager.getRomCRC32(retro::vault::CRC32_AROS_20260820_EXT)) {
        core().mem.loadExt(*path);
    } else {
        qCWarning(siLog) << "Failed to locate the bundled AROS Kickstart extension.";
    }
}

QString
SiAmController::romLibraryDir()
{
    return AppController::romLibraryDir(Platform::AMIGA);
}

void
SiAmController::installBundledRomFiles(const QString &dir)
{
    for (const auto &info : QDir(":/Roms").entryInfoList(QDir::Files)) {

        auto dest = QDir(dir).filePath(info.fileName());

        QFile::remove(dest);
        QFile::copy(info.filePath(), dest);
    }
}

fs::path
SiAmController::workspaceFolder() const
{
    if (!rvm) throw utl::IOError(utl::IOError::DIR_NOT_FOUND, "workspace");
    return rvm->path / RVMFile::workspaceDir;
}

bool
SiAmController::parseArguments(const QCoreApplication &app)
{
    QCommandLineOption execOption(
            QStringList() << "e" << "exec",
            "Executes a command after startup. May be given multiple times.",
            "command");

    QCommandLineOption nativeOption(
            QStringList() << "n" << "native",
            "Enables native OS integration, such as the native menu bar on macOS. Defaults to true.",
            "true|false", "true");

    QCommandLineParser parser;
    parser.setApplicationDescription("SiAmiga - Amiga emulator");
    const QCommandLineOption helpOption = parser.addHelpOption();
    parser.addPositionalArgument("files", "The virtual machine (.rvm) to load, or media (.adf, .hdf, .iso, ...) to run in a new one.", "[files...]");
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

    execCommands.clear();
    for (const QString &command : parser.values(execOption)) {
        execCommands.push_back(command.toStdString());
    }

    try {
        // Without a machine, run a new one set up by the quick start setting
        auto path = MachineFactory::machineForArguments(Platform::AMIGA, parser.positionalArguments());

        // Opened here to check it. The core opens it again (see windowDidOpen).
        RVMFile file(path);
        rvm = vamiga::RVMInfo { file.root(), file.getManifest() };
        return true;
    } catch (std::exception &e) {
        errorMessage = MachineFactory::argumentsFailure(parser.positionalArguments());
        errorDetails = QString::fromUtf8(e.what());
        qCWarning(siLog).noquote() << errorMessage << errorDetails;
        return false;
    }
}

void
SiAmController::start()
{
    qCDebug(siLog) << "Starting SiAmController...";
}

void
SiAmController::stop()
{
    qCDebug(siLog) << "Stopping SiAmController...";
}

void
SiAmController::setState(VMState state)
{
    if (m_state != state) {

        m_state = state;
        emit stateChanged();
    }
}

void
SiAmController::setDebugPanel(bool value)
{
    if (m_debugPanel != value) {

        m_debugPanel = value;
        emit debugPanelChanged();
    }
}

void
SiAmController::setFormat(int value)
{
    if (m_format != value) {

        m_format = value;
        emit formatChanged();

        refreshInspectors();
    }
}

void
SiAmController::refreshInspectors()
{
    for (auto *child : findChildren<SiAmInspectorController *>(Qt::FindDirectChildrenOnly)) {
        if (child->isActive()) child->refresh();
    }
}

void
SiAmController::setRetroShell(bool value)
{
    if (m_retroShell != value) {

        m_retroShell = value;
        updateKeyboardCapture();
        emit retroShellChanged();
    }
}

QString
SiAmController::getRetroShellText()
{
    return QString::fromStdString(core().retroShell.text());
}

int
SiAmController::getCursorPos()
{
    const auto &info = core().retroShell.getInfo();
    return (int)info.cursorRel;
}

void
SiAmController::pressRetroShellKey(int key, int modifiers, const QString &text)
{
    const bool shift = modifiers & Qt::ShiftModifier;
    const bool ctrl  = modifiers & Qt::ControlModifier;

    if (ctrl) {

        switch (key) {

            case Qt::Key_A: core().retroShell.press(RSKey::HOME, shift); return;
            case Qt::Key_E: core().retroShell.press(RSKey::END, shift); return;
            case Qt::Key_K: core().retroShell.press(RSKey::CUT, shift); return;
            default:        break;
        }
    }

    switch (key) {

        case Qt::Key_Up:        core().retroShell.press(RSKey::UP, shift); break;
        case Qt::Key_Down:      core().retroShell.press(RSKey::DOWN, shift); break;
        case Qt::Key_Left:      core().retroShell.press(RSKey::LEFT, shift); break;
        case Qt::Key_Right:     core().retroShell.press(RSKey::RIGHT, shift); break;
        case Qt::Key_PageUp:    core().retroShell.press(RSKey::PAGE_UP, shift); break;
        case Qt::Key_PageDown:  core().retroShell.press(RSKey::PAGE_DOWN, shift); break;
        case Qt::Key_Home:      core().retroShell.press(RSKey::HOME, shift); break;
        case Qt::Key_End:       core().retroShell.press(RSKey::END, shift); break;
        case Qt::Key_Backspace: core().retroShell.press(RSKey::BACKSPACE, shift); break;
        case Qt::Key_Delete:    core().retroShell.press(RSKey::DEL, shift); break;
        case Qt::Key_Return:    core().retroShell.press(RSKey::RETURN, shift); break;
        case Qt::Key_Enter:     core().retroShell.press(RSKey::RETURN, shift); break;
        case Qt::Key_Tab:       core().retroShell.press(RSKey::TAB, shift); break;
        case Qt::Key_Backtab:   core().retroShell.press(RSKey::TAB, true); break;
        case Qt::Key_Escape:    setRetroShell(false); break;

        default:
            if (!text.isEmpty()) {
                char c = text.toUtf8().at(0);
                core().retroShell.press(c);
            }
            break;
    }

    m_retroShellIsDirty = true;
}

void
SiAmController::attachWindow(QQuickWindow *window)
{
    m_window = window;
    inputManager.setCaptureWindow(window);
    if (!m_window) return;

    if (m_window->isSceneGraphInitialized()) {
        qCDebug(siLog) << "windowDidOpen() (scene graph already initialized)";
        windowDidOpen();

    } else {
        connect(m_window, &QQuickWindow::sceneGraphInitialized, this, [this]() {
            qCDebug(siLog) << "windowDidOpen()";
            windowDidOpen();
        });
    }

    connect(m_window, &QObject::destroyed, this, [this]() {
        qCDebug(siLog) << "windowDidClose()";
        windowDidClose();
    });

    connect(m_window, &QQuickWindow::activeChanged, this, [this]() {
        updateKeyboardCapture();
    });

    updateKeyboardCapture();
}

void
SiAmController::updateKeyboardCapture()
{
    // Decides who owns the keyboard: the virtual machine, or the app. See
    // SiC64Controller::updateKeyboardCapture() for the full rationale --
    // derived from window-active/RetroShell state rather than tracked as
    // its own flag, so it cannot fall out of step with either.
    const bool capture = m_window && m_window->isActive() && !m_retroShell;

    // Lift all keys when the keyboard is taken away. The machine won't see
    // their releases any more, which would leave them stuck.
    if (keyboardCaptured() && !capture) m_keyboardController->releaseHeldKeys();

    inputManager.setCaptureKeyboard(capture);
}

void
SiAmController::windowDidOpen()
{
    try {
        /* The core takes the RVM over. It loads the workspace, saves
         * snapshots into the RVM, tells the Hub whenever it is written, and
         * serves the Hub's requests to restore one of its snapshots.
         */
        applySnapshotLimit();
        core().amiga.loadVm(rvm->path);
        refreshRVM();
    } catch (const std::exception &e) {
        emit showError(tr("Failed to load workspace."), e.what());
    }

    core().powerOnAsync();

    for (const auto &command : execCommands) {

        qCDebug(siLog).noquote() << "Executing command: '" << command << "'";
        core().retroShell.execScriptAsync(command);
    }

    startRenderer();

    // Setup to receive input events
    inputManager.setDelegate(this);

    m_audio.setDelegate(this);
    m_audio.start();

    // About once per frame
    m_tickTimer.start(16);
}

void
SiAmController::windowDidClose()
{
    SleepGuard::allowSleep(this);

    m_tickTimer.stop();
    stopRenderer();

    inputManager.removeDelegate(this);

    m_audio.removeDelegate(this);
    m_audio.stop();

    // The core is a static singleton (see core()), so halt it rather than
    // destroy it
    core().halt();
}

void
SiAmController::setRenderer(SiAmRenderer *ptr)
{
    if (m_renderer != ptr) {

        m_renderer = ptr;
        emit rendererChanged();
    }
}

void
SiAmController::startRenderer()
{
    if (m_renderer) m_renderer->start();
}

void
SiAmController::stopRenderer()
{
    if (m_renderer) m_renderer->stop();
}

void
SiAmController::linkAudioSink(QAudioSink *sink, QAudioFormat &format)
{
    auto sampleRate = format.sampleRate();
    core().setAsync(Opt::HOST_SAMPLE_RATE, sampleRate);

    sink->start([](QSpan<float> buffer) {

        const int sampleCount = buffer.size() / 2;
        core().audioPort.copyInterleaved(buffer.data(), sampleCount);
    });
}

bool
SiAmController::getReadOnly() const
{
    return rvm ? rvm->manifest.isReadOnly() : false;
}

QString
SiAmController::getUUID() const
{
    return rvm ? QString::fromStdString(rvm->manifest.uuid.toString()) : "";
}

QString
SiAmController::getName() const
{
    return rvm ? QString::fromStdString(rvm->manifest.name) : "";
}

void
SiAmController::hibernate(bool hibernateSnapshot, bool hibernateWorkspace)
{
    /* The emulator thread reports the snapshot as soon as it is saved (see
     * snapshotDidSave) and the whole at the end (see hibernateDidFinish). hibernated() is emitted when that has been dealt
     * with, however it went, and at once if there is nothing to do. A full
     * snapshot storage loses its oldest snapshot without asking, as this
     * runs on quit, where a dialog would have nowhere to go.
     */
    if (busy() || (!hibernateSnapshot && !hibernateWorkspace)) {

        emit hibernated();
        return;
    }

    try {

        m_hibernating = true;
        setStatus(tr("Hibernating..."));
        m_savingSnapshot = hibernateSnapshot;
        emit busyChanged();

        applySnapshotLimit();
        core().amiga.hibernateAsync(hibernateWorkspace, hibernateSnapshot);

    } catch (const std::exception &e) {

        m_hibernating = m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();

        emit showError(tr("Failed to hibernate."), e.what());
        emit hibernated();
    }
}

void
SiAmController::hibernateDidFinish(std::exception_ptr exception)
{
    if (!m_hibernating) {

        // A workspace save has ended (see saveWorkspaceAsync). The core has told the Hub already.
        if (m_savingWorkspace) {

            m_savingWorkspace = false;
            setStatus({});
            emit busyChanged();
            if (exception) emit showError(tr("Failed to save the workspace."), errorText(exception));
        }

        // The same for "Save As" (see saveAsAsync)
        if (m_savingAs) {

            m_savingAs = false;
            setStatus({});
            emit busyChanged();

            if (exception) {
                emit showError(tr("Failed to save the virtual machine."), errorText(exception));
            } else {
                emit showNotification(tr("Virtual machine saved"), tr("You are working with \"%1\" now.").arg(getName()));
            }
        }
        return;
    }

    // A snapshot that was not reached because of an error is still marked
    m_hibernating = m_savingSnapshot = false;
    setStatus({});
    emit busyChanged();

    if (exception) emit showError(tr("Failed to hibernate."), errorText(exception));

    emit hibernated();
}

bool
SiAmController::isSnapshotStorageFull() const
{
    return rvm && rvm->manifest.numSnapshots() >= preferences().getMaxSnapshots();
}

void
SiAmController::refreshRVM()
{
    if (auto info = core().amiga.getRVMInfo()) rvm = std::move(info);
    emit rvmChanged();
}

void
SiAmController::applySnapshotLimit()
{
    core().amiga.setSnapshotLimit(std::max(1, preferences().getMaxSnapshots()));
}

bool
SiAmController::makeRoomForSnapshot()
{
    return makeRoomForSnapshot(preferences().getAutoDeleteSnapshots());
}

bool
SiAmController::makeRoomForSnapshot(bool autoDelete)
{
    // The core makes room itself. Ask the user first if the preferences say so.
    if (!isSnapshotStorageFull() || autoDelete) return true;

    emit snapshotLimitReached();
    return false;
}

bool
SiAmController::attachHdAsync(int nr, const QUrl &url)
{
    if (busy()) return false;

    m_attachingHd = nr;
    setStatus(tr("Attaching the hard drive..."));
    emit busyChanged();

    // Unpacking a large image takes a while, so keep it away from the GUI thread
    QThreadPool::globalInstance()->start([this, nr, url] {

        MediaFile file;
        std::exception_ptr exception;

        try { file = MediaFile(url); } catch (...) { exception = std::current_exception(); }

        QMetaObject::invokeMethod(this, [this, nr, file, exception] {

            if (exception) { hdAttachDidFinish(nr, exception); return; }

            // Keep the file until the emulator thread has copied it
            m_hdFile = file;
            try { core().hd[nr]->attachToRVMAsync(file.path()); } catch (...) {
                hdAttachDidFinish(nr, std::current_exception());
            }

        }, Qt::QueuedConnection);
    });
    return true;
}

void
SiAmController::setUnpacking(bool value)
{
    m_unpacking = value;
    setStatus(value ? tr("Unpacking the disc...") : QString());
    emit busyChanged();
}

bool
SiAmController::createHd(int nr, int megabytes, int fsFormat, const std::string &name,
                         const fs::path &importPath)
{
    if (busy()) return false;

    auto fsType = retro::vault::amiga::FSFormat(fsFormat);

    try {

        // Quick, even for a large drive
        core().hd[nr]->create(megabytes, fsType, name);

        if (fsType == retro::vault::amiga::FSFormat::NODOS || importPath.empty()) {

            hdDidArrive(nr);
            return true;
        }

        // Copying the files takes as long as it takes
        m_importingHd = nr;
        setStatus(tr("Importing files..."));
        emit busyChanged();

        core().hd[nr]->importFolderAsync(importPath);
        return true;

    } catch (const std::exception &e) {

        m_importingHd = -1;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to create the hard drive."), e.what());
        return false;
    }
}

void
SiAmController::hdImportDidFinish(int nr, std::exception_ptr exception)
{
    // The core reports this for every import; only ours counts, errors always
    if (nr != m_importingHd) {

        if (exception) emit showError(tr("Failed to import the files."), errorText(exception));
        return;
    }

    m_importingHd = -1;

    if (exception) {

        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to import the files."), errorText(exception));
        return;
    }

    hdDidArrive(nr);
}

void
SiAmController::hdDidArrive(int nr)
{
    /* Plug the controller in afterwards, not before: the drive is ready by
     * the time anything can look at it. A hard reset rather than a power
     * cycle: the machine has to go round again to notice a drive that was not
     * there when it booted, but it does not have to be switched off for that.
     */
    if (!core().get(Opt::HDC_CONNECT, nr)) core().setAsync(Opt::HDC_CONNECT, true, nr);
    core().hardResetAsync();

    /* Write the machine out, so config.retrosh carries the attach line and the
     * drive is still there the next time the RVM is opened. These are all
     * commands for the emulator thread, which carries them out in this order,
     * so the saved configuration describes a machine with the drive. The
     * image itself is left alone -- see Amiga::writeWorkspace(), which keeps
     * the file a drive is sitting on.
     */
    if (!saveWorkspaceAsync()) { setStatus({}); emit busyChanged(); }
}

void
SiAmController::hdAttachDidFinish(int nr, std::exception_ptr exception)
{
    // The core reports this for every attach; only ours counts, errors always
    if (nr != m_attachingHd) {

        if (exception) emit showError(tr("Failed to attach the hard drive."), errorText(exception));
        return;
    }

    m_attachingHd = -1;
    m_hdFile = { };

    if (exception) {

        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to attach the hard drive."), errorText(exception));
        return;
    }

    hdDidArrive(nr);
}

bool
SiAmController::saveWorkspaceAsync()
{
    if (busy()) return false;

    try {

        m_savingWorkspace = true;
        setStatus(tr("Saving workspace..."));
        emit busyChanged();

        /* The core replaces the workspace and updates the manifest itself.
         * Success and failure are reported by HIBERNATED (see
         * hibernateDidFinish).
         */
        core().amiga.saveVmAsync();
        return true;

    } catch (const std::exception &e) {

        m_savingWorkspace = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the workspace."), e.what());
        return false;
    }
}

QUrl
SiAmController::saveAsUrl() const
{
    return proposeSaveAsUrl(rvm ? rvm->path : fs::path(), getName(), getReadOnly());
}

bool
SiAmController::saveAsAsync(const QUrl &url)
{
    if (busy()) return false;

    try {

        const auto path = prepareSaveAs(url, rvm ? rvm->path : fs::path());

        m_savingAs = true;
        setStatus(tr("Saving virtual machine..."));
        emit busyChanged();

        /* The core creates the new RVM and switches to it, which it reports by
         * RVM_CHANGED. Success and failure are reported by HIBERNATED (see
         * hibernateDidFinish).
         */
        core().amiga.saveVmAsAsync(path);
        return true;

    } catch (const std::exception &e) {

        m_savingAs = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the virtual machine."), e.what());
        return false;
    }
}

bool
SiAmController::saveSnapshotAsync()
{
    if (!makeRoomForSnapshot()) return false;

    if (busy()) return false;

    try {

        m_savingSnapshot = true;
        setStatus(tr("Saving snapshot..."));
        emit busyChanged();

        // The core adds the snapshot to the manifest itself
        applySnapshotLimit();
        core().amiga.saveSnapshotAsync(Compressor::LZ4);
        return true;

    } catch (const std::exception &e) {

        m_savingSnapshot = false;
        setStatus({});
        emit busyChanged();
        emit showError(tr("Failed to save the snapshot."), e.what());
        return false;
    }
}

void
SiAmController::snapshotDidSave(std::exception_ptr exception)
{
    // The core reports every snapshot saved into the RVM (e.g., from RetroShell); only ours counts
    if (!m_savingSnapshot) return;

    m_savingSnapshot = false;
    if (!m_hibernating) setStatus({});
    emit busyChanged();

    if (exception) {

        emit showError(tr("Failed to save the snapshot."), errorText(exception));
        return;
    }

    // The core has told the Hub already
    refreshRVM();
    if (auto *info = rvm->manifest.lookupLatestSnapshot()) {

        emit snapshotSaved(QString::fromStdString(info->uuid.toString()));
    }
}

void
SiAmController::revertSnapshot()
{
    auto *info = rvm ? rvm->manifest.lookupLatestSnapshot() : nullptr;
    if (!info) {
        emit showError(tr("Failed to load snapshot."), tr("This virtual machine has no snapshots yet."));
        return;
    }
    loadSnapshot(info->uuid);
}

void
SiAmController::browseSnapshots()
{
    try {

        if (!rvm) throw utl::IOError(utl::IOError::DIR_NOT_FOUND, "snapshots");
        const auto folder = rvm->path / RVMFile::snapshotDir;
        fs::create_directories(folder);

        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(QString::fromStdWString(folder.wstring())))) {
            emit showError(tr("Failed to open the snapshot folder."), QString::fromStdString(folder.string()));
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to open the snapshot folder."), e.what());
    }
}

void
SiAmController::shrinkSnapshotStorage(int count)
{
    // Delete the oldest snapshots (the list is ordered newest first)
    try {

        while (rvm && rvm->manifest.numSnapshots() > count) {

            auto *oldest = rvm->manifest.lookupSnapshot(rvm->manifest.numSnapshots() - 1);
            if (!oldest) break;

            core().amiga.removeSnapshot(oldest->uuid);
            refreshRVM();
        }

    } catch (const std::exception &e) {

        emit showError(tr("Failed to delete a snapshot."), e.what());
    }
}

void
SiAmController::logConfigError(const vamiga::ConfigMsg &cfg, std::exception_ptr exception)
{
    const QString detail = cfg.option < 0 ?
        QStringLiteral("configuration scheme") :
        QString::fromUtf8(vamiga::OptEnum::key(vamiga::Opt(cfg.option))) + " = " + QString::number(cfg.value) +
        (cfg.id >= 0 ? " (component " + QString::number(cfg.id) + ")" : QString());

    qCWarning(siLog).noquote() << "Failed to change the configuration." << detail + ": " + errorText(exception);
}

void
SiAmController::rpcReceive(const string &payload)
{
    if (payload.empty()) return;
    qCDebug(siLog).noquote() << "RPC recv:" << payload;
    const auto doc = QJsonDocument::fromJson(QByteArray::fromStdString(payload));
    if (!doc.isObject()) return;
    const QJsonObject rpc = doc.object();
    const QString method = rpc["method"].toString();

    if (method == "prefsChanged") {
        preferences().reloadGroup(rpc["params"].toString());
    } else if (method == "raise") {
        if (m_window) { m_window->raise(); m_window->requestActivate(); }
    } else if (method == "provideMetrics") {

        provideMetrics(rpc["params"].toInt());
    }

    // loadSnapshot and rvmChanged are handled by the core (see RpcServer)
}

void
SiAmController::provideMetrics(int port)
{
    const auto state = core().remoteManager.getInfo().promInfo.state;

    if (state == SrvState::LISTENING || state == SrvState::CONNECTED) {

        const QJsonObject rpc {
            { "jsonrpc", "2.0" },
            { "method", "metricsPort" },
            { "params", m_configController->promServerPort() }
        };
        const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';

        try {
            core().remoteManager.send(ServerType::RPC, packet.toStdString());
        } catch (const std::exception &exc) {
            qCWarning(siLog).noquote() << "Failed to report the metrics port:" << exc.what();
        }

    } else if (!m_configController->promServerEnable() || state == SrvState::INVALID) {

        m_configController->setPromServerPort(port);
        m_configController->setPromServerEnable(true);
    }
}

void
SiAmController::rpcSend(const string &payload)
{
    if (payload.empty()) return;
    qCDebug(siLog).noquote() << "RPC: Sent" << payload;
}

void
SiAmController::loadSnapshot(const utl::UUID &uuid)
{
    // The core looks the snapshot up in the machine's RVM. The outcome is
    // reported with a SNAPSHOT_RESTORED message.
    try {
        core().amiga.loadSnapshotAsync(uuid);
    } catch (const std::exception &e) {
        emit showError(tr("Failed to load snapshot."), e.what());
    }
}

void
SiAmController::notifyFatalError(const QString &title, const QString &text)
{
    const QJsonObject rpc {
        { "jsonrpc", "2.0" }, { "method", "fatalError" },
        { "params", QJsonObject { { "title", title }, { "text", text } } }
    };
    const QByteArray packet = QJsonDocument(rpc).toJson(QJsonDocument::Compact) + '\n';
    try {
        core().remoteManager.send(ServerType::RPC, packet.toStdString());
    } catch (std::exception &exc) {
        qCWarning(siLog).noquote() << "Failed to report fatal error:" << exc.what();
    }
}

void
SiAmController::run()
{
    try {
        core().runAsync();
    } catch (const std::exception &e) {
        emit showError(tr("The emulator refuses to run."), e.what());
    }
}

void
SiAmController::pause()
{
    core().pauseAsync();
}

void
SiAmController::reset()
{
    core().hardResetAsync();
    run();
}

void
SiAmController::powerOn()
{
    try {
        core().runAsync();
    } catch (const std::exception &e) {
        emit showError(tr("The emulator refuses to power on."), e.what());
    }
}

void
SiAmController::powerOff()
{
    core().powerOffAsync();
}

void
SiAmController::softReset()
{
    core().softResetAsync();
}

void
SiAmController::step(const std::function<void()> &action)
{
    try {

        action();

    } catch (const vamiga::CoreError &e) {

        // Stepping while the emulator is running is a harmless misclick
        if (e.payload != vamiga::CoreError::RUNNING) {
            emit showError(tr("The emulator refuses to step."), e.what());
        }

    } catch (const std::exception &e) {

        emit showError(tr("The emulator refuses to step."), e.what());
    }
}

void
SiAmController::stepOver()
{
    step([] { core().stepOver(); });
}

void
SiAmController::stepInto()
{
    step([] { core().stepInto(); });
}

void
SiAmController::finishLine()
{
    step([] { core().finishLine(); });
}

void
SiAmController::finishFrame()
{
    step([] { core().finishFrame(); });
}

void
SiAmController::toggleWarp()
{
    // Cycles the warp mode AUTO -> NEVER -> ALWAYS -> AUTO, mirroring
    // SiC64Controller::toggleWarp().
    switch (Warp(m_configController->warpMode())) {

        case Warp::AUTO:   m_configController->setWarpMode(int(Warp::NEVER));  break;
        case Warp::NEVER:  m_configController->setWarpMode(int(Warp::ALWAYS)); break;
        case Warp::ALWAYS: m_configController->setWarpMode(int(Warp::AUTO));   break;
    }
}

bool
SiAmController::mouseCaptured()
{
    return inputManager.getCaptureMouse();
}

void
SiAmController::captureMouse()
{
    inputManager.setCaptureMouse(true);
}

void
SiAmController::releaseMouse()
{
    inputManager.setCaptureMouse(false);
}

bool
SiAmController::keyboardCaptured()
{
    return inputManager.getCaptureKeyboard();
}

void
SiAmController::keyDown(QKeyEvent *event, KeyModifier modifiers)
{
    if (keyboardCaptured()) {
        m_keyboardController->keyDown(event, modifiers);
    }
}

void
SiAmController::keyUp(QKeyEvent *event, KeyModifier modifiers)
{
    // Always release the key, independent of the capture state. Otherwise,
    // keys can get stuck, e.g., when opening RetroShell with a key held down.

    m_keyboardController->keyUp(event, modifiers);
}

void
SiAmController::keyCombo(KeyCombo combo, int count)
{
    if (keyboardCaptured()) {
        m_keyboardController->keyCombo(combo, count);
    }
}

void
SiAmController::capsLock(bool state)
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
SiAmController::mouseDxDy(int port, u64 timestamp, float dx, float dy)
{
    if (mouseCaptured()) {

        auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;
        cp.mouse.setDxDy(dx, dy);
    }
}

void
SiAmController::mouseButton(int port, u64 timestamp, int button, bool down)
{
    if (mouseCaptured()) {

        auto &cp = port == 0 ? core().controlPort1 : core().controlPort2;

        switch (button) {

            case 0: cp.mouse.trigger(down ? GamePadAction::PRESS_LEFT : GamePadAction::RELEASE_LEFT); break;
            case 1: cp.mouse.trigger(down ? GamePadAction::PRESS_MIDDLE : GamePadAction::RELEASE_MIDDLE); break;
            case 2: cp.mouse.trigger(down ? GamePadAction::PRESS_RIGHT : GamePadAction::RELEASE_RIGHT); break;

            default:
                break;
        }
    }
}

void
SiAmController::joystickMotion(int port, u64 timestamp, bool state[5], bool prev[5])
{
    if (port != 0 && port != 1) return;

    // The state is ordered up, down, left, right, fire. The core forwards the
    // fire button only if it differs in the previous state, because pressing
    // it again would toggle autofire.
    auto &joystick = port == 0 ? core().controlPort1.joystick : core().controlPort2.joystick;

    joystick.trigger({ state[0], state[1], state[2], state[3], state[4] },
                     { prev[0], prev[1], prev[2], prev[3], prev[4] });
}

bool
SiAmController::isCD32Pad(int port)
{
    return JoystickType(core().get(Opt::JOY_TYPE, port)) == JoystickType::CD32_PAD;
}

void
SiAmController::padButton(int port, u64 timestamp, PadButton button, bool down)
{
    if (port != 0 && port != 1) return;

    auto &joystick = port == 0 ? core().controlPort1.joystick : core().controlPort2.joystick;

    switch (button) {

        case PadButton::Blue:    joystick.trigger(down ? GamePadAction::PRESS_FIRE2 : GamePadAction::RELEASE_FIRE2); break;
        case PadButton::Green:   joystick.trigger(down ? GamePadAction::PRESS_GREEN : GamePadAction::RELEASE_GREEN); break;
        case PadButton::Yellow:  joystick.trigger(down ? GamePadAction::PRESS_YELLOW : GamePadAction::RELEASE_YELLOW); break;
        case PadButton::Rewind:  joystick.trigger(down ? GamePadAction::PRESS_REWIND : GamePadAction::RELEASE_REWIND); break;
        case PadButton::Forward: joystick.trigger(down ? GamePadAction::PRESS_FORWARD : GamePadAction::RELEASE_FORWARD); break;
        case PadButton::Play:    joystick.trigger(down ? GamePadAction::PRESS_PLAY : GamePadAction::RELEASE_PLAY); break;
    }
}

void
SiAmController::shakeDetected()
{
    if (preferences().getReleaseMouseByShaking()) {
        inputManager.setCaptureMouse(false);
    }
}

void
SiAmController::warpToCenter()
{
    if (m_window) {

        // Calculate the center of the window in local coordinates
        QPoint localCenter(m_window->width() / 2, m_window->height() / 2);

        // Map local center to global screen coordinates
        QPoint globalCenter = m_window->mapToGlobal(localCenter);

        // Warp the cursor back to the center
        QCursor::setPos(globalCenter);
    }
}

void
SiAmController::resetKeyboardMatrix()
{
    core().putAsync(Cmd::KEY_RELEASE_ALL);
}

void
SiAmController::didPowerOn()
{
    try {
        setState(VMState::PAUSED);
        m_configController->queryRoms();
    } catch (const std::exception &e) {
        qCWarning(siLog).noquote() << "Power-on bookkeeping failed:" << e.what();
    }
    try {
        core().runAsync();
    } catch (const std::exception &e) {
        qCCritical(siLog).noquote() << "Failed to power on the virtual machine:" << e.what();
        emit showFatalError(tr("Failed to power on the virtual machine."), e.what());
    }
}

void
SiAmController::didPowerOff()
{
    setInfoMessage("");
    SleepGuard::allowSleep(this);
    setState(VMState::OFF);
}

void
SiAmController::setInfoMessage(const QString &message)
{
    if (m_infoMessage == message) return;

    m_infoMessage = message;
    emit infoMessageChanged();
}

void
SiAmController::didRun()
{
    setInfoMessage("");
    if (preferences().getPreventSleepWhileRunning()) SleepGuard::preventSleep(this);
    setState(VMState::RUNNING);
}

void
SiAmController::didPause()
{
    SleepGuard::allowSleep(this);
    setState(VMState::PAUSED);
}

void
SiAmController::didShutdown()
{
    SleepGuard::allowSleep(this);
    setState(VMState::HALTED);
}

void
SiAmController::didHdrAttach(i64 nr)
{
    auto &core = SiAmController::core();
    auto &info = core.hd[nr]->getInfo();

    if (info.hasDisk && !info.snapshotable) {

        emit showNotification(tr("Large hard drive"),
        tr("HD%1 is too large to be saved in snapshots because it exceeds "
            "the %2 MB limit. It is kept in the virtual machine folder only.")
            .arg(nr).arg(hdrSnapshotLimit));
    }
}

void
SiAmController::process(const Message &msg, const string &attachment, std::exception_ptr exception)
{
    switch (msg.type) {

        case Msg::SNAPSHOT_SAVED:

            snapshotDidSave(exception);
            break;

        case Msg::SNAPSHOT_RESTORED:

            // Snapshots are restored asynchronously (see loadSnapshot)
            if (exception) emit showError(tr("Failed to load snapshot."), errorText(exception));

            // The snapshot may contain other settings and Roms
            m_configController->queryRoms();
            m_configIsDirty = true;
            m_infoIsDirty = true;
            break;

        case Msg::HIBERNATED:

            hibernateDidFinish(exception);
            break;

        case Msg::RVM_CHANGED:
        case Msg::RVM_UPDATED:

            // The RVM was written, or the Hub has changed its manifest
            refreshRVM();
            break;

        case Msg::QUEUE_FULL:

            qCWarning(siLog) << "The command queue is full. Commands are dropped.";
            break;

        case Msg::CONFIG:

            m_configIsDirty = true;
            m_infoIsDirty = true;

            // The panels show what the core holds, so the refresh also drops a
            // rejected value. This is an internal error, which only goes to the log.
            if (exception) {
                logConfigError(msg.config, exception);
            }
            break;

        case Msg::SHADER_SETTING:

            m_shaderIsDirty = true;
            break;

        case Msg::POWER:

            msg.value ? didPowerOn() : didPowerOff();
            m_infoIsDirty = true;
            break;

        case Msg::RUN:

            didRun();
            m_infoIsDirty = true;
            break;

        case Msg::STEP:
        case Msg::STOP:
        case Msg::EOL_REACHED:
        case Msg::EOF_REACHED:
        case Msg::BREAKPOINT_REACHED:
        case Msg::WATCHPOINT_REACHED:
        case Msg::CATCHPOINT_REACHED:
        case Msg::SWTRAP_REACHED:
        case Msg::BEAMTRAP_REACHED:
        case Msg::COPPERBP_REACHED:
        case Msg::COPPERWP_REACHED:

            // The core says why it is about to pause
            setInfoMessage(QString::fromStdString(attachment));
            break;

        case Msg::PAUSE:

            didPause();
            m_infoIsDirty = true;
            break;

        case Msg::SHUTDOWN:

            didShutdown();
            break;

        case Msg::ABORT:

            qApp->exit((int)msg.value);
            break;

        case Msg::GUARD_UPDATED:

            emit guardsChanged();
            break;

        case Msg::RESET:
        case Msg::WARP:
        case Msg::TRACK:
        case Msg::MUTE:
        case Msg::CPU_HALT:

            m_infoIsDirty = true;
            break;

        case Msg::POWER_LED_OFF:
        case Msg::POWER_LED_DIM:
        case Msg::POWER_LED_ON:

            m_powerLed = msg.type == Msg::POWER_LED_ON ? 2 : msg.type == Msg::POWER_LED_DIM ? 1 : 0;
            emit powerLedChanged();
            break;

        case Msg::DRIVE_CONNECT:
        case Msg::DRIVE_SELECT:
        case Msg::DRIVE_READ:
        case Msg::DRIVE_WRITE:
        case Msg::DRIVE_LED:
        case Msg::DRIVE_MOTOR:
        case Msg::DRIVE_STEP:
        case Msg::DISK_INSERT:
        case Msg::DISK_EJECT:
        case Msg::DISK_PROTECTED:
        case Msg::HDC_CONNECT:
        case Msg::HDC_STATE:
        case Msg::CD_INSERT:
        case Msg::CD_EJECT:
        case Msg::CD_STATE:

            m_infoIsDirty = true;
            break;

        case Msg::HDR_IMPORTED:

            hdImportDidFinish((int)msg.value, exception);
            break;

        case Msg::HDR_ATTACH:

            hdAttachDidFinish((int)msg.value, exception);
            didHdrAttach(msg.value);
            m_infoIsDirty = true;
            break;

        case Msg::HDR_DETACH:
        case Msg::HDR_STEP:
        case Msg::HDR_READ:
        case Msg::HDR_WRITE:
        case Msg::HDR_IDLE:

            m_infoIsDirty = true;
            break;

        case Msg::VIEWPORT:

            // Denise's viewport tracker (DeniseDebugger::vsyncHandler())
            // reports the live beam/display window -- feed it to the
            // renderer's MON_CENTER == 1 (Automatic) cutout. Mirrors
            // MyController.swift's own .VIEWPORT case.
            if (m_renderer) {
                m_renderer->updateTextureRect(msg.viewport.hstrt, msg.viewport.vstrt,
                                               msg.viewport.hstop, msg.viewport.vstop);
            }
            break;

        case Msg::KB_PRESS:

            m_keyboardController->kbChanged((int)msg.value, true);
            break;

        case Msg::KB_RELEASE:

            m_keyboardController->kbChanged((int)msg.value, false);
            break;

        case Msg::KB_LOCK:
        case Msg::KB_UNLOCK:

            m_infoIsDirty = true;
            break;

        case Msg::CTRL_AMIGA_AMIGA:

            // Ctrl + both Amiga keys is the Amiga's own reset combo, and the
            // core reports it rather than acting on it. vAmiga's Mac app
            // answers with its reset action; so do we.
            reset();
            break;

        case Msg::RSH_CLOSE:

            // The value identifies the shell (0 = main shell)
            if (msg.value == 0) setRetroShell(false);
            break;

        case Msg::RSH_UPDATE:
        case Msg::RSH_SWITCH:
        case Msg::RSH_WAIT:
        case Msg::RSH_DONE:
        case Msg::RSH_ERROR:

            m_retroShellIsDirty = true;
            break;

        case Msg::SRV_STATE:

            // (The core re-announces the VM state to a connecting client.)
            m_infoIsDirty = true;
            break;

        case Msg::SRV_RECEIVE:

            /* 'attachment', not msg.str: the message crossed a thread
             * boundary (see ::process above), and msg.str still points into
             * the emulator thread's copy of the packet, which is long gone
             * by the time this runs. The marshalling lambda copied it into
             * 'attachment' for exactly this reason.
             */
            // Only the RPC server talks to the Hub. The others serve their own clients.
            if (msg.value == i64(ServerType::RPC)) rpcReceive(attachment);
            break;

        case Msg::SRV_SEND:

            if (msg.value == i64(ServerType::RPC)) rpcSend(attachment);
            break;

        default:

            break;
    }
}

void
SiAmController::tick()
{
    auto &cpuInfo = core().cpu.getInfo();
    auto &amigaInfo = core().amiga.getInfo();

    update();
    getActivityController()->update(cpuInfo.clock, amigaInfo.frame,
                                    m_renderer ? m_renderer->frameCount() : 0);
    getCIAController()->tick();
    getEventController()->tick();
    getMemoryController()->tick();
    getCopperController()->tick();
    getBlitterController()->tick();
    getPaulaController()->tick();
    getLogicAnalyzerController()->tick();
    getXRayController()->tick();
    getCPUController()->tick();
    getDeniseController()->tick();
    getPortController()->tick();
    getAgnusController()->tick();
}

void
SiAmController::update()
{
    // Coalesced per-frame UI updates (config/info/retroShell dirty flags),
    // following the same rhythm as SiC64Controller::update().
    // Warping is the one piece of state so far that changes on its own
    // (AUTO mode kicks in without any user action), so it's sampled here
    // rather than read straight off the core -- see the warping property.
    bool warping = core().isWarping();
    if (warping != m_warping) {

        m_warping = warping;
        emit warpingChanged();
    }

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
    }
}
