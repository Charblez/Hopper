//---------------------------------------------------------------------------
// Filename: main.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTimer>
#include <QtGlobal>
#include <QtQml>
#include <QQmlEngine>

#include "Logging.h"
#include "src/theme/ThemeManager.h"
#include "src/core/FileSystemStager.h"
#include "src/core/AppConfigManager.h"
#include "src/network/NetworkConnectionManager.h"
#include "src/network/NetworkAccessManager.h"
#include "src/version/VersionManifestManager.h"
#include "src/database/DatabaseManager.h"

#include "src/flavor/FlavorInfo.h"
#include "src/server/Server.h"
#include "src/version/VersionInfo.h"

#include "src/version/VersionListFilterProxyModel.h"

#include "../server/ServerManager.h"
#include "../server/ServerListFilterProxyModel.h"

#include "tests/Tests.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define TESTS

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void registerQmlTypes()
{
    //Structs
    qmlRegisterUncreatableType<Server>("Hopper", 1, 0, "Server", "Handled by server manager");
    qmlRegisterUncreatableType<VersionInfo>("Hopper", 1, 0, "VersionInfo", "Handled by version manifest manager");

    //Singletons
    qmlRegisterSingletonInstance("Hopper", 1, 0, "AppConfigManager", &AppConfigManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "ThemeManager", &ThemeManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NetworkConnectionManager", &NetworkConnectionManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NetworkAccessManager", &NetworkAccessManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "VersionManifestManager", &VersionManifestManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "ServerManager", &ServerManager::instance());

    //Proxy Models
    qmlRegisterType<VersionListFilterProxyModel>("Hopper", 1, 0, "VersionListFilterProxyModel");
    qmlRegisterType<ServerListFilterProxyModel>("Hopper", 1, 0, "ServerListFilterProxyModel");
    qmlRegisterType<FlavorInfo>("Hopper", 1, 0, "FlavorInfo");
}

void initManagers()
{
    FileSystemStager::stage();
    AppConfigManager::instance().init();
    ThemeManager::instance().init();
    NetworkConnectionManager::instance().init();
    NetworkAccessManager::instance().init();
    DatabaseManager::instance().init();
    VersionManifestManager::instance().init();
    ServerManager::instance().init();
}

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName("Charble");
    app.setApplicationName("Hopper");

    //Install message handler
    qInstallMessageHandler(customMessagePattern);

    //Register qml types
    registerQmlTypes();

    //init
    initManagers();

#ifdef TESTS
    // test_serverCreation();
    // test_fetchServers();
    // test_runServer();
#endif

    //Create QML Engine
    QQmlApplicationEngine engine;

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Hopper", "Main");

    return app.exec();
}
