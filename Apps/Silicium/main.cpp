// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "config.h"
#include "AppController.h"
#include "Assets.h"
#include "AudioController.h"
#include "Backends.h"
#include "Shared/Preferences/SulfurBridge.h"
#include "Shared/Preferences/Preferences.h"
#include "HubController.h"
#include "HubSidebarController.h"
#include "Logger.h"
#include "OnboardingController.h"
#include "PrefController.h"
#include "QuickStart.h"
#include "Silicium.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QFileInfo>
#include <QFileOpenEvent>
#include <QQuickWindow>
#include <QIcon>

/* Opens virtual machines that Finder hands to the app.
 *
 * A document opened from Finder does not arrive on the command line: macOS
 * sends a QFileOpenEvent instead, both for a machine double-clicked while the
 * Hub is already up and for the one that launched it. The launch case is the
 * awkward one -- the event is delivered while the QML engine is still loading,
 * so before HubWindow.qml's Component.onCompleted has called
 * HubController::start() and before there is a library to add anything to.
 *
 * Anything that lands that early is held here and replayed from flush(), which
 * the engine's objectCreated handler calls. That handler is a queued
 * connection, so it runs after engine.load() has returned and start() with it.
 *
 * Machines named on the command line take the same route (see main()).
 */
class FileOpenFilter : public QObject {

    // Documents that arrived before the hub was ready for them
    QList<QUrl> pending;

    // Whether the QML engine has produced its root object
    bool ready = false;

    /* The Hub's window, for bringing it forward. Kept apart from `ready`
     * rather than standing in for it: the two look like the same fact but
     * are not, and a root object that failed to cast would otherwise leave
     * the filter queueing documents forever instead of merely not raising.
     */
    QQuickWindow *window = nullptr;

  public:

    // Holds a document until the hub is up (see flush)
    void queue(const QUrl &url) { pending.append(url); }

    void flush(QObject *root)
    {
        ready = true;
        window = qobject_cast<QQuickWindow *>(root);

        const auto queued = pending;
        pending.clear();

        for (const auto &url : queued) openVM(url);
    }

  protected:

    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() != QEvent::FileOpen) {
            return QObject::eventFilter(object, event);
        }

        const auto url = static_cast<QFileOpenEvent *>(event)->url();

        qCDebug(siLog) << "FileOpen:" << url.toString() << (ready ? "" : "(queued)");

        ready ? openVM(url) : pending.append(url);
        return true;
    }

  private:

    void openVM(const QUrl &url)
    {
        raiseHub();

        // The Hub owns the library, so the add-or-look-up lives there
        HubController::instance().openVM(url);
    }

    /* Brings the Hub forward.
     *
     * Opening a document is the one case where the app acts on a request it
     * did not have the focus for: macOS delivers the event to whichever app
     * owns the type, without necessarily putting it in front. Deminiaturising
     * is done by clearing the one state bit rather than by showNormal(),
     * which would also undo a maximised window the user left that way.
     */
    void raiseHub()
    {
        if (!window) return;

        if (window->windowStates() & Qt::WindowMinimized) {
            window->setWindowStates(window->windowStates() & ~Qt::WindowMinimized);
        }

        window->raise();
        window->requestActivate();
    }
};

void
startLogger(int argc, char *argv[])
{
    // Instantiate logger and install the message handler
    Logger::install();

    // Collect command line arguments
    QStringList quoted;
    const QStringList args = QCoreApplication::arguments();
    for (const auto &arg : args) quoted << QString("\"%1\"").arg(arg);

    // Dump startup information
    qCDebug(siLog).noquote() << quoted.join(' ');
    qCDebug(siLog).noquote() << "Running with Qt Version:" << qVersion();
}

/* Parses the command line and returns the machines to open.
 *
 *   Silicium [files] [-n true|false]
 *
 * Unknown options are ignored, because the operating system or a debugger may
 * add some.
 */
static QStringList
parseArguments(const QGuiApplication &app)
{
    QCommandLineOption nativeOption(
            QStringList() << "n" << "native",
            "Enables native OS integration, such as the native menu bar on macOS. Defaults to true.",
            "true|false", "true");

    QCommandLineParser parser;
    parser.setSingleDashWordOptionMode(QCommandLineParser::ParseAsLongOptions);
    parser.addOption(nativeOption);

    if (!parser.parse(app.arguments())) {
        qCWarning(siLog).noquote() << parser.errorText();
    }

    const QString native = parser.value(nativeOption).toLower();
    if (native != "true" && native != "false") {
        qCWarning(siLog) << "Invalid value for --native: expected true or false";
    }

    AppController::instance().setNative(native != "false");

    // Only macOS has native menus
    AppController::instance().setCustomMenu(!OS_MACOS || native == "false");

    return parser.positionalArguments();
}

int
main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    FileOpenFilter fileOpenFilter;

    // Installed before anything else: on a launch-by-document, the event is
    // already on its way while the rest of this function is still running.
    app.installEventFilter(&fileOpenFilter);

    // Enable logging support
    startLogger(argc, argv);

    /* Machines named on the command line are opened as soon as the hub is up,
     * exactly as if Finder had handed them over. The hub then launches SiC64
     * or SiAmiga, depending on the platform recorded in the RVM.
     */
    for (const auto &arg : parseArguments(app)) {

        const QFileInfo info(arg);
        if (!info.exists()) {
            qCWarning(siLog) << "Ignoring" << arg << "(no such file)";
            continue;
        }
        fileOpenFilter.queue(QUrl::fromLocalFile(info.absoluteFilePath()));
    }

    // Identify the application
    QCoreApplication::setOrganizationName("dirkwhoffmann");
    QCoreApplication::setApplicationName("Silicium");

    // Force the application to English/US
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));

    // Configure app appearance
    QQuickStyle::setStyle("Fusion");
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar, AppController::instance().getCustomMenu());
#ifndef Q_OS_MACOS
    // On macOS, this call would replace the bundle icon in the Dock
    app.setWindowIcon(QIcon(":/images/si-icon.png"));
#endif

    // Register types (Controllers)
    qmlRegisterType<AudioController>("Silicium.Controllers", 1, 0, "AudioController");
    qmlRegisterType<HubController>("Silicium.Controllers", 1, 0, "HubController");
    qmlRegisterType<PrefController>("Silicium.Controllers", 1, 0, "PrefController");
    qmlRegisterType<HubSidebarController>("Silicium.Controllers", 1, 0, "HubSidebarController");
    qmlRegisterType<OnboardingController>("Silicium.Controllers", 1, 0, "OnboardingController");

    qmlRegisterUncreatableType<MetricsHistory>("Silicium.Controllers", 1, 0, "MetricsHistory", "Provided by the HubController");
    qmlRegisterUncreatableType<MetricSeries>("Silicium.Controllers", 1, 0, "MetricSeries", "Provided by the MetricsHistory");

    // Register meta types
    qRegisterMetaType<EmulationKey>("EmulationKey");

    // Tell the UI toolkit what the user has set up
    SulfurBridge::install(Assets::Icon::SiIcon);

    // Register singletons
    qmlRegisterSingletonInstance("Silicium.Assets", 1, 0, "Assets", Assets::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "Backends", &Backends::instance());
    qmlRegisterSingletonInstance("Silicium.Components", 1, 0, "Logger", Logger::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "Silicium", &Silicium::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "AppController", &AppController::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "HubController", &HubController::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "QuickStart", &QuickStart::instance());
    qmlRegisterSingletonInstance("Silicium.Preferences", 1, 0, "Preferences", &Preferences::instance());

    // Load the QML file
    const QUrl url(QStringLiteral("qrc:/qt/qml/siliciumUI/Silicium/Hub/HubWindow.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url, &fileOpenFilter](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl) QCoreApplication::exit(-1);

            // The hub is up: hand it whatever Finder asked for at launch
            if (obj && url == objUrl) fileOpenFilter.flush(obj);
        },
        Qt::QueuedConnection);
    engine.load(url);

    // Run the app
    try {
        return app.exec();
    } catch (std::exception &e) {
        fprintf(stderr, "FATAL ERROR: \n%s\n", e.what());
    }
}
