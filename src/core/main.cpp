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
#include "src/core/NetworkConnectionManager.h"
#include "src/core/NetworkAccessManager.h"

#define TEST
//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void registerQmlTypes()
{
    qmlRegisterSingletonInstance("Hopper_Rewrite", 1, 0, "AppConfigManager", &AppConfigManager::instance());
    qmlRegisterSingletonInstance("Hopper_Rewrite", 1, 0, "ThemeManager", &ThemeManager::instance());
    qmlRegisterSingletonInstance("Hopper_Rewrite", 1, 0, "NetworkConnectionManager", &NetworkConnectionManager::instance());
    qmlRegisterSingletonInstance("Hopper_Rewrite", 1, 0, "NetworkAccessManager", &NetworkAccessManager::instance());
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

#ifdef TEST
    FileSystemStager::stage();
    AppConfigManager::instance().init();
    ThemeManager::instance().init();
    NetworkConnectionManager::instance().init();
    NetworkAccessManager::instance().init();
#endif

    //Create QML Engine
    QQmlApplicationEngine engine;

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Hopper_Rewrite", "Main");

    return app.exec();
}
