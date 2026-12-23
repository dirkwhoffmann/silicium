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
#include "Logger.h"
#include "Preferences.h"
#include "Si2600Controller.h"
#include "Si2600Renderer.h"
#include "Si2600ConfigController.h"
#include "Si2600InfoController.h"
#include "Inspector/Si2600InspectorController.h"
#include "Inspector/LogicAnalyzer/Si2600LogicView.h"
#include "Inspector/Audio/Si2600Waveform.h"
#include "Inspector/XRay/Si2600XRayView.h"
#include "Si2600ActivityController.h"
#include "SulfurBridge.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QIcon>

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

int
main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // Enable logging support
    startLogger(argc, argv);

    // Identify the application
    QCoreApplication::setOrganizationName("dirkwhoffmann");
    QCoreApplication::setApplicationName("Si2600");

    // Force the application to English/US
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));

    // Configure app appearance
    QQuickStyle::setStyle("Fusion");
#ifndef Q_OS_MACOS
    // On macOS, this call would replace the bundle icon in the Dock
    app.setWindowIcon(QIcon(":/icons/app-tiara.png"));
#endif

    // Register types
    qmlRegisterType<Si2600ConfigController>("Silicium.Controllers", 1, 0, "Si2600ConfigController");
    qmlRegisterType<Si2600InspectorController>("Silicium.Controllers", 1, 0, "Si2600InspectorController");
    qmlRegisterType<Si2600InfoController>("Silicium.Controllers", 1, 0, "Si2600InfoController");
    qmlRegisterType<Si2600ActivityController>("Silicium.Controllers", 1, 0, "Si2600ActivityController");
    qmlRegisterType<Si2600Renderer>("Silicium.Components", 1, 0, "Si2600Renderer");
    qmlRegisterType<Si2600LogicView>("Silicium.Components", 1, 0, "Si2600LogicView");
    qmlRegisterType<Si2600Waveform>("Silicium.Components", 1, 0, "Si2600Waveform");
    qmlRegisterType<Si2600XRayView>("Silicium.Components", 1, 0, "Si2600XRayView");

    // Tell the UI toolkit what the user has set up
    SulfurBridge::install(Assets::Icon::AppTiara);

    // Register singletons
    qmlRegisterSingletonInstance("Silicium.Assets", 1, 0, "Assets", Assets::instance());
    qmlRegisterSingletonInstance("Silicium.Components", 1, 0, "Logger", Logger::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "AppController", &AppController::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "Si2600Controller", &Si2600Controller::instance());
    qmlRegisterSingletonInstance("Silicium.Preferences", 1, 0, "Preferences", &Preferences::instance());

    // Parse the command line
    bool ok = Si2600Controller::instance().parseArguments(app);

    // Choose between the native and the custom menu bar (see parseArguments)
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar, AppController::instance().getCustomMenu());

    // Launch the emulator core
    Si2600Controller::instance().initialize();

    /* Detach the core before Qt goes away. The core is a static object, so it
     * outlives 'app'. While it terminates, it posts a message, which must not
     * be passed to an event loop that no longer exists. Hence, the listener is
     * removed first.
     */
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [] {

        Si2600Controller::core().removeListener();
        Si2600Controller::core().halt();
    });

    // Load the main window, or an alert window if the arguments are invalid
    const QUrl url(ok
        ? QStringLiteral("qrc:/qt/qml/si2600UI/Si2600/Si2600Window.qml")
        : QStringLiteral("qrc:/qt/qml/si2600UI/Shared/QML/Dialogs/SiAbout.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url, ok](QObject *obj, const QUrl &objUrl) {

            if (!obj && url == objUrl) {
                QCoreApplication::exit(-1);
                return;
            }

            if (url != objUrl) return;
            if (!ok) return;

            // Wire the main window's lifetime to the Si2600Controller
            if (auto *window = qobject_cast<QQuickWindow *>(obj)) {
                Si2600Controller::instance().attachWindow(window);
            }
        });

    // The About window doubles as the error window: tell it what went wrong
    if (!ok) {
        engine.setInitialProperties({
            { "appName", "Si2600" },
            { "iconSource", Assets::instance()->iconUrl(Assets::Icon::AppTiara) },
            { "tagline", QObject::tr("Atari 2600 Virtual Machine") },
            { "errorMessage", Si2600Controller::instance().getErrorMessage() },
            { "errorDetails", Si2600Controller::instance().getErrorDetails() }
        });
    }
    engine.load(url);

    // Run the app
    try {
        return app.exec();
    } catch (std::exception &e) {
        fprintf(stderr, "FATAL ERROR: \n%s\n", e.what());
    }
}
