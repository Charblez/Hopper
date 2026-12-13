//---------------------------------------------------------------------------
// Filename: main.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include <QApplication>
#include <QWindow>
#include "SettingsManager.h"
#include "../server/ServerManager.h"
#include <QQmlApplicationEngine>

#include "Bootstrapper.h"
#include "Logging.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("Charble");
    app.setApplicationName("Hopper");
    qInstallMessageHandler(customMessagePattern);

    // Outlive the engine, and join startup before application teardown.
    Bootstrapper bootstrapper;
    bootstrapper.registerQmlTypes();
    QObject::connect(&app, &QCoreApplication::aboutToQuit,
                     &bootstrapper, &Bootstrapper::shutdown);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Hopper", "Main");
    QObject::connect(&bootstrapper, &Bootstrapper::finished, &app, [&engine]() {
        if(!engine.rootObjects().isEmpty())
            SettingsManager::instance().attachWindow(qobject_cast<QWindow*>(engine.rootObjects().first()));
    });
    QObject::connect(&app, &QCoreApplication::aboutToQuit,
                     &ServerManager::instance(), &ServerManager::shutdown);
    return app.exec();
}
