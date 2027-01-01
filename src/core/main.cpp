//---------------------------------------------------------------------------
// Filename: main.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include <QApplication>
#include <QIcon>
#include <QQuickWindow>
#include <QWindow>
#include "SettingsManager.h"
#include "../client/ClientManager.h"
#include "../server/ServerManager.h"
#include <QQmlApplicationEngine>

#include "Bootstrapper.h"
#include "Logging.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setOrganizationName("Charble");
    app.setApplicationName("Hopper");
    const QIcon appIcon(QStringLiteral(":/qt/qml/Hopper/rsc/icons/hopper.png"));
    app.setWindowIcon(appIcon);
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

    // Lets ctest start the real executable. Settings and servers load only once
    // the event loop runs, so this never touches user data.
    if(app.arguments().contains(QStringLiteral("--check-startup")))
        return engine.rootObjects().isEmpty() ? 1 : 0;

    if(!engine.rootObjects().isEmpty())
    {
        if(auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first()))
            window->setIcon(appIcon);
    }
    QObject::connect(&bootstrapper, &Bootstrapper::finished, &app, [&engine]() {
        if(!engine.rootObjects().isEmpty())
            SettingsManager::instance().attachWindow(qobject_cast<QWindow*>(engine.rootObjects().first()));
    });
    QObject::connect(&app, &QCoreApplication::aboutToQuit,
                     &ServerManager::instance(), &ServerManager::shutdown);
    QObject::connect(&app, &QCoreApplication::aboutToQuit,
                     &ClientManager::instance(), &ClientManager::shutdown);
    return app.exec();
}
