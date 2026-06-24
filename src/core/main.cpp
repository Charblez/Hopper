#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTimer>
#include <QtGlobal>
#include <QtQml>
#include <QQmlEngine>


#include "Logging.h"
#include "src/theme/ThemeManager.h"
#include "src/core/FileSystemValidator.h"

void initSingletons()
{
    ThemeManager::instance();
}

void registerQmlTypes()
{
}


int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName("Charble");
    app.setApplicationName("Hopper");

    //Install message handler
    qInstallMessageHandler(customMessagePattern);

    FileSystemValidator::validate();

    //Init singletons
    initSingletons();

    //Register qml types
    registerQmlTypes();

    //Create QML Engine
    QQmlApplicationEngine engine;

    //Register QML singletons
    engine.rootContext()->setContextProperty("ThemeManager", &ThemeManager::instance());

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("Hopper_Rewrite", "Main");

    return app.exec();
}
