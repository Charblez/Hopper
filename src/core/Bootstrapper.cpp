//---------------------------------------------------------------------------
// Filename: Bootstrapper.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "Bootstrapper.h"
#include <QtQml>
#include <exception>
//---------------------------------------------------------------------------

#include "../core/FileSystemStager.h"
#include "../core/NotificationManager.h"
#include "../core/SettingsManager.h"

#include "../theme/BundledFonts.h"
#include "../theme/ThemeManager.h"

#include "../network/NetworkConnectionManager.h"
#include "../network/NetworkAccessManager.h"

#include "../database/DatabaseManager.h"

#include "../version/VersionManifestManager.h"
#include "../version/VersionListFilterProxyModel.h"

#include "../account/AccountManager.h"
#include "../client/ClientManager.h"

#include "../server/ServerManager.h"
#include "../instance/GameInstanceListProxyModel.h"

#include "../java/JavaRuntimeManager.h"

#include "../properties/ServerPropertiesModel.h"
#include "../properties/ServerPropertiesFilterProxyModel.h"
#include "../properties/MotdFormatter.h"

#include "../files/FileLocationsModel.h"

#include "../mods/ModManager.h"

#include "../players/PlayerFilterProxyModel.h"
#include "../players/PlayerManager.h"

#include "../logs/LogFilesModel.h"
#include "../logs/LogDocument.h"

#include "../console/ConsoleCompleter.h"
#include "../console/ConsoleDocument.h"
#include "../console/ConsoleSyntaxHighlighter.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
Bootstrapper::Bootstrapper(QObject *argp_parent)
    : QObject(argp_parent) {}

Bootstrapper::~Bootstrapper()
{
    shutdown();
}

void Bootstrapper::shutdown()
{
    m_stopping = true;
    if(mp_worker)
    {
        mp_worker->requestInterruption();
        mp_worker->wait();
    }
}

void Bootstrapper::boot()
{
    if(m_started || m_stopping) return;
    m_started = true;

    // The loading screen only reads Bootstrapper. These managers and all their
    // children belong exclusively to the worker until local startup completes.
    const QList<QObject*> managers = {
        &SettingsManager::instance(), &ThemeManager::instance(),
        &DatabaseManager::instance(), &VersionManifestManager::instance(),
        &ServerManager::instance(), &ClientManager::instance()
    };
    QThread* uiThread = thread();
    mp_worker = QThread::create([this, managers, uiThread]() {
        QString error;
        auto stage = [this](int percent, const QString& message) {
            QMetaObject::invokeMethod(this, [this, percent, message]() {
                mf_setProgress(percent, message);
            }, Qt::QueuedConnection);
            return !QThread::currentThread()->isInterruptionRequested();
        };

        try
        {
            if(stage(5, tr("Preparing folders")) && !FileSystemStager::stage())
                error = tr("Could not prepare Hopper's data folders.");
            if(error.isEmpty() && stage(15, tr("Loading settings")) && !SettingsManager::instance().init())
                error = tr("Could not load or save settings.");
            if(error.isEmpty() && stage(35, tr("Loading theme")) && !ThemeManager::instance().init())
                error = tr("Could not load or create the default theme.");
            if(error.isEmpty() && stage(50, tr("Loading database")) && !DatabaseManager::instance().init())
                error = tr("Could not open the local version database.");
            if(error.isEmpty() && stage(65, tr("Loading versions")))
                VersionManifestManager::instance().loadCachedVersions();
            if(error.isEmpty() && stage(80, tr("Loading servers")))
                ServerManager::instance().init();
            if(error.isEmpty() && stage(90, tr("Loading clients")))
                ClientManager::instance().init();
        }
        catch(const std::exception& exception)
        {
            error = tr("Startup failed: %1").arg(QString::fromUtf8(exception.what()));
        }
        catch(...)
        {
            error = tr("An unexpected error occurred during startup.");
        }

        // SQL connections have their own affinity, separate from their manager.
        // No queries or worker operations may survive this handoff.
        if(!DatabaseManager::instance().moveConnectionToThread(uiThread) && error.isEmpty())
            error = tr("Could not transfer the local database to the application.");
        for(QObject* manager : managers) manager->moveToThread(uiThread);

        QMetaObject::invokeMethod(this, [this, error]() {
            mf_finish(error);
        }, Qt::QueuedConnection);
    });
    mp_worker->setParent(this);
    mp_worker->setObjectName("Hopper startup");
    for(QObject* manager : managers) manager->moveToThread(mp_worker);
    mp_worker->start();
}

void Bootstrapper::mf_setProgress(int arg_percent, const QString& arg_msg)
{
    if(m_stopping) return;
    m_percentage = arg_percent;
    m_statusText = arg_msg;
    emit stateChanged();
    emit progress(arg_percent, arg_msg);
}

void Bootstrapper::mf_finish(const QString& arg_error)
{
    if(m_stopping) return;
    if(!arg_error.isEmpty())
    {
        m_errorText = arg_error;
        m_statusText = tr("Couldn't start Hopper");
        emit stateChanged();
        emit failed(arg_error);
        return;
    }

    mf_setProgress(95, tr("Preparing app"));
    NetworkConnectionManager::instance().init();
    NetworkAccessManager::instance().init();
    // Uses cached versions immediately; optional downloads stay asynchronous.
    VersionManifestManager::instance().init();
    JavaRuntimeManager::instance().rescan();
    AccountManager::instance().init();
    m_ready = true;
    mf_setProgress(100, tr("Ready"));
    emit finished();
}

void Bootstrapper::registerQmlTypes()
{
    //The first page loads right after this, so its font has to be there already
    BundledFonts::install();

    qmlRegisterSingletonInstance("Hopper", 1, 0, "Bootstrapper", this);

    //Uncreatable Types
    qmlRegisterUncreatableType<GameInstance>("Hopper", 1, 0, "GameInstance", "");
    qmlRegisterUncreatableType<Client>("Hopper", 1, 0, "Client", "");
    qmlRegisterUncreatableType<Server>("Hopper", 1, 0, "Server", "");
    qmlRegisterUncreatableType<VersionInfo>("Hopper", 1, 0, "VersionInfo", "");
    qmlRegisterUncreatableType<FlavorInfo>("Hopper", 1, 0, "FlavorInfo", "");
    qmlRegisterUncreatableType<AppSettings>("Hopper", 1, 0, "AppSettings", "");
    qmlRegisterUncreatableType<DefaultsSettings>("Hopper", 1, 0, "DefaultsSettings", "");
    qmlRegisterUncreatableType<HomePageSettings>("Hopper", 1, 0, "HomePageSettings", "");
    qmlRegisterUncreatableType<NetworkSettings>("Hopper", 1, 0, "NetworkSettings", "");
    qmlRegisterUncreatableType<JavaRuntimeListModel>("Hopper", 1, 0, "JavaRuntimeListModel", "");
    qmlRegisterUncreatableType<ModBrowserModel>("Hopper", 1, 0, "ModBrowserModel", "");
    qmlRegisterUncreatableType<InstalledModsModel>("Hopper", 1, 0, "InstalledModsModel", "");
    qmlRegisterUncreatableType<PlayerListModel>("Hopper", 1, 0, "PlayerListModel", "");

    //Singletons
    qmlRegisterSingletonInstance("Hopper", 1, 0, "SettingsManager", &SettingsManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "ThemeManager", &ThemeManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NetworkConnectionManager", &NetworkConnectionManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NetworkAccessManager", &NetworkAccessManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "VersionManifestManager", &VersionManifestManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "ServerManager", &ServerManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "ClientManager", &ClientManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "AccountManager", &AccountManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "JavaRuntimeManager", &JavaRuntimeManager::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "MotdFormatter", &MotdFormatter::instance());
    qmlRegisterSingletonInstance("Hopper", 1, 0, "NotificationManager", &NotificationManager::instance());

    //Models
    qmlRegisterType<VersionListFilterProxyModel>("Hopper", 1, 0, "VersionListFilterProxyModel");
    qmlRegisterType<GameInstanceListProxyModel>("Hopper", 1, 0, "GameInstanceListProxyModel");

    //Helpers bound to one server or client from its dashboard tab
    qmlRegisterType<ServerPropertiesModel>("Hopper", 1, 0, "ServerPropertiesModel");
    qmlRegisterType<ServerPropertiesFilterProxyModel>("Hopper", 1, 0, "ServerPropertiesFilterProxyModel");
    qmlRegisterType<FileLocationsModel>("Hopper", 1, 0, "FileLocationsModel");
    qmlRegisterType<ModManager>("Hopper", 1, 0, "ModManager");
    qmlRegisterType<PlayerManager>("Hopper", 1, 0, "PlayerManager");
    qmlRegisterType<PlayerFilterProxyModel>("Hopper", 1, 0, "PlayerFilterProxyModel");
    qmlRegisterType<LogFilesModel>("Hopper", 1, 0, "LogFilesModel");
    qmlRegisterType<LogDocument>("Hopper", 1, 0, "LogDocument");
    qmlRegisterType<ConsoleCompleter>("Hopper", 1, 0, "ConsoleCompleter");
    qmlRegisterType<ConsoleDocument>("Hopper", 1, 0, "ConsoleDocument");
    qmlRegisterType<ConsoleSyntaxHighlighter>("Hopper", 1, 0, "ConsoleSyntaxHighlighter");
}
