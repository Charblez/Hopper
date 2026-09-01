#include "ServerManager.h"

#include "../server/ServerFetcher.h"
#include "../core/Logging.h"
#include "../core/SettingsManager.h"
#include "../server/JsonServerMetadataHandler.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
ServerManager &ServerManager::instance()
{
    static ServerManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ServerManager::createServer(const QString& arg_serverName,
                                 const VersionInfo& arg_version,
                                 const FlavorInfo::eFlavors arg_flavor,
                                 const int arg_build,
                                 const QString& arg_loader,
                                 const QString& arg_installer,
                                 const QUrl arg_iconPath,
                                 const int arg_javaXms,
                                 const int arg_javaXmx,
                                 const QString& arg_javaArgs,
                                 const QString& arg_javaBinary)
{
    FlavorInfo info = { .flavor = arg_flavor,
                        .build = arg_build,
                        .loader = arg_loader,
                        .installer = arg_installer };

    ServerCreationHandler* p_sch = new ServerCreationHandler(this);
    Server* p_server = p_sch->create(arg_serverName,
                                     arg_version,
                                     info,
                                     arg_iconPath,
                                     arg_javaXms,
                                     arg_javaXmx,
                                     arg_javaArgs.split(" "),
                                     arg_javaBinary);

    if(!p_server)
    {
        p_sch->deleteLater();
        return;
    }

    QString id = p_server->id();

    //Connect signals
    QObject::connect(p_sch, &ServerCreationHandler::creationProgress,
                     this, [this,id](const QString& arg_status, int arg_percentage){
        emit creationProgress(id, arg_status, arg_percentage);
    });

    QObject::connect(p_sch, &ServerCreationHandler::pendingEulaSignage,
                     this, [this, id](){
        emit pendingEULASignage(id);
    });

    QObject::connect(p_sch, &ServerCreationHandler::serverCreated,
                     this, [this, id, p_sch](){
        emit serverCreated(id);
        m_creationHandlerLUT.remove(id);
        p_sch->deleteLater();
    });

    QObject::connect(p_sch, &ServerCreationHandler::serverCreationFailed,
                     this, [this, id, p_sch](const QString& arg_reason){
        emit serverCreationFailed(id, arg_reason);
        m_creationHandlerLUT.remove(id);
        p_sch->deleteLater();
    });

    //Create and put into LUT and model
    m_creationHandlerLUT.insert(p_server->id(), p_sch);
    m_serverLUT.insert(p_server->id(), p_server);
    m_serverListModel.addServer(p_server);

    //Update total servers
    m_totalServers = m_serverListModel.rowCount();
    emit totalServersChanged();
}

void ServerManager::cancelServerCreation(const QString &arg_id)
{
    if(m_creationHandlerLUT.contains(arg_id))
    {
        //Cancel creation and remove from LUT
        ServerCreationHandler* p_sch = m_creationHandlerLUT.take(arg_id);
        p_sch->cancel();
        p_sch->deleteLater();

        //Remove server from list
        Server* p_server = m_serverLUT.take(arg_id);
        m_serverListModel.removeServer(arg_id);
        p_server->deleteLater();

        //Update total servers
        m_totalServers = m_serverListModel.rowCount();
        emit totalServersChanged();
    }
}

void ServerManager::signServerEULA(const QString &arg_id)
{
    if(m_creationHandlerLUT.contains(arg_id))
    {
        ServerCreationHandler* p_sch = m_creationHandlerLUT[arg_id];
        if(p_sch->pendingEULA()) p_sch->signEULA();
    }
    else if(m_serverLUT.contains(arg_id))
    {
        Server* p_server = m_serverLUT[arg_id];

        //Create and sign the eula file
        QFile eulaFile(p_server->serverDir().filePath("eula.txt"));
        if(!eulaFile.open(QIODevice::WriteOnly))
        {
            qCCritical(SERVER) << "Couldn't open EULA file for writing:"
                               << p_server->name();
            return;
        }

        if(eulaFile.write("eula=true") == -1)
        {
            eulaFile.close();
            qCCritical(SERVER) << "Couldn't write EULA file:"
                               << p_server->name();
            return;
        }

        eulaFile.close();
    }
}

void ServerManager::deleteServer(const QString &arg_id)
{
    cancelServerCreation(arg_id);
    stopServer(arg_id);

    if(m_serverLUT.contains(arg_id))
    {
        //Remove folder recursively
        Server* p_server = m_serverLUT.take(arg_id);
        p_server->serverDir().removeRecursively();

        //Remove server
        m_serverListModel.removeServer(arg_id);
        p_server->deleteLater();

        //Update total servers
        m_totalServers = m_serverListModel.rowCount();
        emit totalServersChanged();
    }
}

void ServerManager::updateServerMetadata(const QString &arg_id)
{
    JsonServerMetadataHandler::saveMetadata(*m_serverLUT[arg_id]);
}

void ServerManager::startServer(const QString &arg_id)
{
    if(m_serverLUT.contains(arg_id) && !m_processHandlerLUT.contains(arg_id))
    {
        //Create handler and put into LUT
        Server* p_server = m_serverLUT[arg_id];
        ServerProcessHandler* p_sph = new ServerProcessHandler(*p_server);
        m_processHandlerLUT.insert(arg_id, p_sph);

        //Connect signals
        QString id = p_server->id();

        auto handleProcessFinished = [this, id]()
        {
            if (m_processHandlerLUT.contains(id))
            {
                ServerProcessHandler* p_sph = m_processHandlerLUT.take(id);
                p_sph->deleteLater();

                if (m_activeServers > 0)
                {
                    m_activeServers--;
                    emit activeServersChanged();
                }
            }
        };

        QObject::connect(p_sph, &ServerProcessHandler::stdOutReady,
                         this, [this, id](const QByteArray& arg_data)
        {
            emit stdOutReady(id, arg_data);
        });

        QObject::connect(p_sph, &ServerProcessHandler::stdErrReady,
                         this, [this, id](const QByteArray& arg_data)
        {
            emit stdErrReady(id, arg_data);
        });

        QObject::connect(p_sph, &ServerProcessHandler::serverCrashed,
                         this, handleProcessFinished);

        QObject::connect(p_sph, &ServerProcessHandler::serverStopped,
                         this, handleProcessFinished);

        //Start the server
        p_sph->start();

        //Update running servers count
        m_activeServers++;
        emit activeServersChanged();
    }
}

void ServerManager::stopServer(const QString &arg_id)
{
    if(m_processHandlerLUT.contains(arg_id))
    {
        /* Only need to stop, cleanup connection already exists
        in startServer */
        m_processHandlerLUT[arg_id]->stop();
    }
}

void ServerManager::writeToProcess(const QString &arg_id, const QString &arg_line)
{
    if(m_processHandlerLUT.contains(arg_id))
    {
        m_processHandlerLUT[arg_id]->writeLine(arg_line);
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerManager::init()
{
    QObject::connect(&SettingsManager::instance(), &SettingsManager::appSettingsSaved,
                     this, &ServerManager::reset);
    reset();
}

void ServerManager::reset()
{
    m_serverLUT.clear();

    QList<Server*>* p_servers = ServerFetcher::fetchServers();
    for(Server* p_server : *p_servers) m_serverLUT.insert(p_server->id(), p_server);
    m_serverListModel.setServers(p_servers);

    m_totalServers = m_serverListModel.rowCount();
    emit totalServersChanged();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
ServerListModel *ServerManager::serverListModel() { return &m_serverListModel; }
int ServerManager::totalServers() const { return m_totalServers; }
int ServerManager::activeServers() const { return m_activeServers; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
ServerManager::ServerManager(QObject *argp_parent)
    : QObject(argp_parent) {}
