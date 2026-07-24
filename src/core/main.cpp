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
#include "src/server/VersionManifestManager.h"

#include "src/flavor/FlavorInfo.h"
#include "src/server/Server.h"
#include "src/server/VersionInfo.h"

#include "src/database/DatabaseManager.h"

#include "src/vanilla/VanillaJarDownloader.h"
#include "src/server/ServerCreationHandler.h"

#include "src/server/ServerValidator.h"

#include "src/server/VersionListFilterProxyModel.h"

#define TEST
//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void registerQmlTypes()
{
    //Structs
    qmlRegisterUncreatableType<FlavorInfo>("Hopper", 1, 0, "FlavorInfo", "");
    qmlRegisterUncreatableType<Server>("Hopper", 1, 0, "ServerInfo", "");
    qmlRegisterUncreatableType<VersionInfo>("Hopper", 1, 0, "VersionInfo", "");

    //Singletons
    qmlRegisterSingletonInstance("Hopper", 1, 0, "AppConfigManager", &AppConfigManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "ThemeManager", &ThemeManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NetworkConnectionManager", &NetworkConnectionManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NetworkAccessManager", &NetworkAccessManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "VersionManifestManager", &VersionManifestManager::instance());

    //Proxy Models
    qmlRegisterType<VersionListFilterProxyModel>("Hopper", 1, 0, "VersionListFilterProxyModel");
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

#ifdef TEST
    ServerCreationHandler* sch = new ServerCreationHandler();

    QObject::connect(sch, &ServerCreationHandler::pendingEulaSignage, [sch](){
        sch->signEula();
    });

    Server* p_server = sch->create("Image Test", FlavorInfo::VANILLA, "26.2", "", QUrl("C:/Users/Charlie/Downloads/Goose.png"));

    QObject::connect(p_server, &Server::statusChanged, [p_server](){
        qDebug() << p_server->status();
    });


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
