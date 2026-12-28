// -----------------------------------------------------------------------------
// This file is part of Silicium UI
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

#include "config.h"
#include "EmulatorApp.h"
#include "AppController.h"
#include "Logger.h"
#include "Preferences.h"
#include "SulfurBridge.h"
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <cstdio>
#include <exception>

int
EmulatorApp::run(int argc, char *argv[]) const
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // Enable logging support
    Logger::start();

    // Identify the application
    QCoreApplication::setOrganizationName("dirkwhoffmann");
    QCoreApplication::setApplicationName(name);

    // Force the application to English/US
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));

    // Configure app appearance
    QQuickStyle::setStyle("Fusion");
#ifndef Q_OS_MACOS
    // On macOS, this call would replace the bundle icon in the Dock
    app.setWindowIcon(QIcon(":" + Assets::getIconUrl(icon).path()));
#endif

    // Tell the UI toolkit what the user has set up
    SulfurBridge::install(icon);

    // Register types and singletons
    qmlRegisterSingletonInstance("Silicium.Assets", 1, 0, "Assets", Assets::instance());
    qmlRegisterSingletonInstance("Silicium.Components", 1, 0, "Logger", Logger::instance());
    qmlRegisterSingletonInstance("Silicium.Controllers", 1, 0, "AppController", &AppController::instance());
    qmlRegisterSingletonInstance("Silicium.Preferences", 1, 0, "Preferences", &Preferences::instance());
    registerTypes();

    // Parse the command line and open the RVM it names
    auto &machine = controller();
    const bool ok = machine.parseArguments(app);

    // Choose between the native and the custom menu bar (see parseArguments)
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar, AppController::instance().getCustomMenu());

    // Launch the emulator core
    machine.initialize();

    /* Detach the core before Qt goes away.
     *
     * 'app' is destroyed as soon as this function returns, while the
     * controller and the core are static objects that live on. The core posts
     * messages throughout its own shutdown, and each of them would be passed
     * to an event loop that no longer exists.
     *
     * Without this, the app crashes on quit whenever nothing else has halted
     * the core before. This is the case if the About dialog is shown instead
     * of a machine window (no RVM, or one that failed to load), because
     * windowDidClose() is never called then.
     */
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &app, [&machine] { machine.shutDown(); });

    // Load the main window, or an alert window if the RVM couldn't be opened
    const QUrl url("qrc:/qt/qml/" + module + "/" + (ok ? window : "Shared/QML/Dialogs/SiAbout.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url, ok, &machine](QObject *obj, const QUrl &objUrl) {

            if (!obj && url == objUrl) {
                QCoreApplication::exit(-1);
                return;
            }

            if (url != objUrl) return;
            if (!ok) return;

            // Wire the main window's lifetime to the controller
            if (auto *window = qobject_cast<QQuickWindow *>(obj)) {
                machine.attachWindow(window);
            }
        });

    // The About window doubles as the error window: tell it what went wrong
    if (!ok) {
        engine.setInitialProperties({
            { "appName", name },
            { "iconSource", Assets::getIconUrl(icon) },
            { "tagline", tagline },
            { "errorMessage", machine.getErrorMessage() },
            { "errorDetails", machine.getErrorDetails() }
        });
    }
    engine.load(url);

    // Run the app
    try {
        return app.exec();
    } catch (std::exception &e) {
        fprintf(stderr, "FATAL ERROR: \n%s\n", e.what());
    }
    return 0;
}
