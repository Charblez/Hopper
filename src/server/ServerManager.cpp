#include "ServerManager.h"

#include "../server/ServerFetcher.h"
#include "../core/Logging.h"
#include "../core/SettingsManager.h"
#include "../server/JsonServerMetadataHandler.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QClipboard>
#include <QImage>
#include <QNetworkInterface>
#include <QUdpSocket>
#include <QTextStream>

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
                                     QProcess::splitCommand(arg_javaArgs),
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
        m_consoleBuffers.remove(arg_id);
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

bool ServerManager::renameServer(const QString& arg_id, const QString& arg_name)
{
    Server* server = m_serverLUT.value(arg_id);
    const QString name = arg_name.trimmed();
    if(!server) return mf_actionFailed(arg_id, "rename", tr("Server not found."));
    if(name.isEmpty()) return mf_actionFailed(arg_id, "rename", tr("Server name cannot be empty."));
    if(name.compare(server->name(), Qt::CaseInsensitive) != 0
       && m_serverListModel.containsName(name))
        return mf_actionFailed(arg_id, "rename", tr("A server with that name already exists."));

    const QString oldName = server->name();
    server->setName(name);
    if(!JsonServerMetadataHandler::saveMetadata(*server))
    {
        server->setName(oldName);
        return mf_actionFailed(arg_id, "rename", tr("The metadata file could not be updated."));
    }
    emit serverActionFinished(arg_id, "rename", true, tr("Server renamed."));
    return true;
}

bool ServerManager::changeServerIcon(const QString& arg_id, const QUrl& arg_iconPath)
{
    Server* server = m_serverLUT.value(arg_id);
    if(!server) return mf_actionFailed(arg_id, "icon", tr("Server not found."));

    const QString sourcePath = arg_iconPath.isLocalFile()
                                   ? arg_iconPath.toLocalFile() : arg_iconPath.toString();
    const QImage source(sourcePath);
    if(source.isNull())
        return mf_actionFailed(arg_id, "icon", tr("The selected image could not be opened."));

    const int size = std::min(source.width(), source.height());
    const QImage square = source.copy((source.width() - size) / 2,
                                      (source.height() - size) / 2, size, size);
    const QImage minecraftIcon = square.scaled(64, 64, Qt::IgnoreAspectRatio,
                                                Qt::SmoothTransformation);
    if(!square.save(server->serverDir().filePath("icon.png"), "PNG")
       || !minecraftIcon.save(server->serverDir().filePath("server-icon.png"), "PNG"))
        return mf_actionFailed(arg_id, "icon", tr("The new server icon could not be saved."));

    server->setHasIcon(true);
    server->refreshIcon();
    emit serverActionFinished(arg_id, "icon", true, tr("Server icon updated."));
    return true;
}

bool ServerManager::resetWorld(const QString& arg_id, const QString& arg_confirmation)
{
    Server* server = m_serverLUT.value(arg_id);
    if(!server) return mf_actionFailed(arg_id, "resetWorld", tr("Server not found."));
    if(arg_confirmation != server->name())
        return mf_actionFailed(arg_id, "resetWorld", tr("The confirmation name does not match."));
    if(m_processHandlerLUT.contains(arg_id))
        return mf_actionFailed(arg_id, "resetWorld", tr("Stop the server before resetting its world."));

    const QString levelName = mf_levelName(*server);
    if(levelName.isEmpty())
        return mf_actionFailed(arg_id, "resetWorld", tr("The world name could not be read from server.properties."));

    const QString serverPath = QDir::cleanPath(server->serverDir().absolutePath());
    const QString worldPath = QDir::cleanPath(server->serverDir().absoluteFilePath(levelName));
    const QString relativeWorldPath = QDir(serverPath).relativeFilePath(worldPath);
    if(relativeWorldPath.isEmpty() || relativeWorldPath == "."
       || QDir::isAbsolutePath(relativeWorldPath) || relativeWorldPath == ".."
       || relativeWorldPath.startsWith("../") || relativeWorldPath.startsWith("..\\"))
        return mf_actionFailed(arg_id, "resetWorld", tr("The configured world path is unsafe."));

    QDir world(worldPath);
    if(!world.exists())
        return mf_actionFailed(arg_id, "resetWorld", tr("No generated world was found."));
    if(!world.removeRecursively())
        return mf_actionFailed(arg_id, "resetWorld", tr("The world folder could not be removed."));

    emit serverActionFinished(arg_id, "resetWorld", true,
                              tr("World reset. A fresh world will be generated on the next start."));
    return true;
}

bool ServerManager::deleteServer(const QString &arg_id, const QString& arg_confirmation)
{
    Server* p_server = m_serverLUT.value(arg_id);
    if(!p_server) return mf_actionFailed(arg_id, "delete", tr("Server not found."));
    if(arg_confirmation != p_server->name())
        return mf_actionFailed(arg_id, "delete", tr("The confirmation name does not match."));

    if(auto* handler = m_processHandlerLUT.value(arg_id)) handler->stopAndWait();

    if(m_serverLUT.contains(arg_id))
    {
        //Remove folder recursively
        if(!p_server->serverDir().removeRecursively())
            return mf_actionFailed(arg_id, "delete", tr("The server folder could not be removed."));
        m_serverLUT.take(arg_id);
        m_consoleBuffers.remove(arg_id);

        //Remove server
        m_serverListModel.removeServer(arg_id);
        p_server->deleteLater();

        //Update total servers
        m_totalServers = m_serverListModel.rowCount();
        emit totalServersChanged();
        emit serverActionFinished(arg_id, "delete", true, tr("Server deleted."));
        return true;
    }
    return false;
}

void ServerManager::updateServerMetadata(const QString &arg_id)
{
    JsonServerMetadataHandler::saveMetadata(*m_serverLUT[arg_id]);
}

bool ServerManager::updateJavaSettings(const QString& arg_id,
                                       const QString& arg_javaBinary,
                                       int arg_javaXms,
                                       int arg_javaXmx,
                                       const QString& arg_javaArgs)
{
    Server* server = m_serverLUT.value(arg_id);
    if(!server) return mf_actionFailed(arg_id, "java", tr("Server not found."));
    if(arg_javaXms < 1 || arg_javaXmx < arg_javaXms)
        return mf_actionFailed(arg_id, "java", tr("Maximum RAM must be at least the minimum RAM."));

    const QString oldBinary = server->javaBinary();
    const int oldXms = server->javaXms();
    const int oldXmx = server->javaXmx();
    const QStringList oldArgs = server->javaArgs();

    server->setJavaBinary(arg_javaBinary.trimmed());
    server->setJavaXms(arg_javaXms);
    server->setJavaXmx(arg_javaXmx);
    server->setJavaArgs(QProcess::splitCommand(arg_javaArgs));
    if(!JsonServerMetadataHandler::saveMetadata(*server))
    {
        server->setJavaBinary(oldBinary);
        server->setJavaXms(oldXms);
        server->setJavaXmx(oldXmx);
        server->setJavaArgs(oldArgs);
        return mf_actionFailed(arg_id, "java", tr("The metadata file could not be updated."));
    }

    emit serverActionFinished(arg_id, "java", true,
                              m_processHandlerLUT.contains(arg_id)
                                  ? tr("Java settings saved. They apply the next time the server starts.")
                                  : tr("Java settings saved."));
    return true;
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
            appendConsole(id, arg_data, false);
            emit stdOutReady(id, arg_data);
        });

        QObject::connect(p_sph, &ServerProcessHandler::stdErrReady,
                         this, [this, id](const QByteArray& arg_data)
        {
            appendConsole(id, arg_data, true);
            emit stdErrReady(id, arg_data);
        });

        QObject::connect(p_sph, &ServerProcessHandler::serverCrashed,
                         this, handleProcessFinished);

        QObject::connect(p_sph, &ServerProcessHandler::serverStopped,
                         this, handleProcessFinished);

        // Count before starting, since a launch failure can arrive immediately.
        m_activeServers++;
        emit activeServersChanged();
        p_sph->start();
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
        const QString trimmed = arg_line.trimmed();
        if(!trimmed.isEmpty() && m_processHandlerLUT[arg_id]->writeLine(trimmed))
            appendConsole(arg_id, (QStringLiteral("> ") + trimmed + '\n').toUtf8(), false);
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerManager::init()
{
    QObject::connect(&SettingsManager::instance(), &SettingsManager::appSettingsSaved,
                     this, [this]() {
        if(m_loadedServersDir != SettingsManager::instance().appSettings()->serversDir()
           && canChangeServersDirectory()) reset();
    });
    QObject::connect(&SettingsManager::instance(), &SettingsManager::appSettingsSaved,
                     this, [this]() {
        for(auto it = m_consoleBuffers.begin(); it != m_consoleBuffers.end(); ++it)
        {
            it.value()->setLimit(SettingsManager::instance().appSettings()->consoleLinesBufferLimit());
            emit consoleChanged(it.key());
        }
    });
    reset();
}

void ServerManager::reset()
{
    m_loadedServersDir = SettingsManager::instance().appSettings()->serversDir();
    m_consoleBuffers.clear();
    m_serverLUT.clear();

    QList<Server*>* p_servers = ServerFetcher::fetchServers();
    for(Server* p_server : *p_servers)
    {
        p_server->setParent(this);
        m_serverLUT.insert(p_server->id(), p_server);
    }
    m_serverListModel.setServers(p_servers);

    m_totalServers = m_serverListModel.rowCount();
    emit totalServersChanged();
}

bool ServerManager::canChangeServersDirectory() const
{
    return m_processHandlerLUT.isEmpty() && m_creationHandlerLUT.isEmpty();
}

int ServerManager::serverPort(const QString& arg_id) const
{
    const Server* server = m_serverLUT.value(arg_id);
    if(!server) return 0;
    QFile file(server->serverDir().filePath("server.properties"));
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) return 0;
    QTextStream stream(&file);
    while(!stream.atEnd())
    {
        const QString line = stream.readLine().trimmed();
        if(!line.startsWith("server-port=")) continue;
        bool ok = false;
        const int port = line.section('=', 1).trimmed().toInt(&ok);
        return ok && port > 0 && port <= 65535 ? port : 0;
    }
    return 25565;
}

QString ServerManager::serverAddress(const QString& arg_id) const
{
    const int port = serverPort(arg_id);
    const QString address = m_externalAddresses.value(arg_id, mf_lanAddress());
    if(address.isEmpty() || port == 0) return {};
    return port == 25565 ? address : QString("%1:%2").arg(address).arg(port);
}

bool ServerManager::serverAddressIsPublic(const QString& arg_id) const
{
    return !m_externalAddresses.value(arg_id).isEmpty();
}

bool ServerManager::copyServerAddress(const QString& arg_id) const
{
    const QString address = serverAddress(arg_id);
    if(address.isEmpty() || !QGuiApplication::clipboard()) return false;
    QGuiApplication::clipboard()->setText(address);
    return true;
}

bool ServerManager::isUpnpMapped(const QString& arg_id) const
{
    return m_upnpPorts.contains(arg_id);
}

bool ServerManager::isUpnpBusy(const QString& arg_id) const
{
    return m_upnpBusyServers.contains(arg_id);
}

void ServerManager::addUpnpRule(const QString& arg_id)
{
    Server* server = m_serverLUT.value(arg_id);
    if(!server || m_upnpBusyServers.contains(arg_id)) return;
    const int port = serverPort(arg_id);
    if(port == 0)
    {
        mf_actionFailed(arg_id, "upnp", tr("A valid server port was not found."));
        return;
    }
    m_upnpBusyServers.insert(arg_id);
    emit serverNetworkChanged(arg_id);
    m_upnpHandler.addPortMapping(arg_id, static_cast<quint16>(port),
                                 QString("Hopper - %1").arg(server->name()));
}

void ServerManager::removeUpnpRule(const QString& arg_id)
{
    if(m_upnpBusyServers.contains(arg_id)) return;
    const quint16 port = m_upnpPorts.value(arg_id, static_cast<quint16>(serverPort(arg_id)));
    if(port == 0)
    {
        mf_actionFailed(arg_id, "upnp", tr("A valid mapped port was not found."));
        return;
    }
    m_upnpBusyServers.insert(arg_id);
    emit serverNetworkChanged(arg_id);
    m_upnpHandler.removePortMapping(arg_id, port);
}

void ServerManager::shutdown()
{
    const auto handlers = m_processHandlerLUT.values();
    for(auto* handler : handlers)
    {
        if(SettingsManager::instance().appSettings()->detachServersOnClose()) handler->detachOnExit();
        else handler->stopAndWait();
    }
}

void ServerManager::appendConsole(const QString& id, const QByteArray& data, bool stderrStream)
{
    auto& buffer = m_consoleBuffers[id];
    if(!buffer) buffer = std::make_shared<ConsoleBufferHandler>();
    buffer->setLimit(SettingsManager::instance().appSettings()->consoleLinesBufferLimit());
    buffer->append(data, stderrStream);
    emit consoleChanged(id);
}

QString ServerManager::consoleText(const QString& id) const
{
    const auto buffer = m_consoleBuffers.value(id);
    return buffer ? buffer->text() : QString();
}

void ServerManager::clearConsole(const QString& arg_id)
{
    auto it = m_consoleBuffers.find(arg_id);
    if(it != m_consoleBuffers.end() && it.value())
    {
        it.value()->clear();
        emit consoleChanged(arg_id);
    }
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
    : QObject(argp_parent), m_serverListModel(this), m_upnpHandler(this)
{
    connect(&m_upnpHandler, &UpnpHandler::portMappingAdded, this,
            [this](const QString& id, const QString& externalAddress, quint16 port) {
        m_upnpBusyServers.remove(id);
        m_upnpPorts.insert(id, port);
        if(!externalAddress.isEmpty()) m_externalAddresses.insert(id, externalAddress);
        emit serverNetworkChanged(id);
        emit serverActionFinished(id, "upnp", true,
                                  tr("UPnP is forwarding TCP port %1.").arg(port));
    });
    connect(&m_upnpHandler, &UpnpHandler::portMappingRemoved, this,
            [this](const QString& id, quint16) {
        m_upnpBusyServers.remove(id);
        m_upnpPorts.remove(id);
        m_externalAddresses.remove(id);
        emit serverNetworkChanged(id);
        emit serverActionFinished(id, "upnp", true, tr("UPnP rule removed."));
    });
    connect(&m_upnpHandler, &UpnpHandler::operationFailed, this,
            [this](const QString& id, const QString& reason) {
        m_upnpBusyServers.remove(id);
        emit serverNetworkChanged(id);
        emit serverActionFinished(id, "upnp", false, reason);
    });
}

QString ServerManager::mf_levelName(const Server& arg_server) const
{
    QFile file(arg_server.serverDir().filePath("server.properties"));
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    QTextStream stream(&file);
    while(!stream.atEnd())
    {
        const QString line = stream.readLine().trimmed();
        if(line.startsWith("level-name=")) return line.section('=', 1).trimmed();
    }
    return {};
}

QString ServerManager::mf_lanAddress() const
{
    QUdpSocket routeProbe;
    routeProbe.connectToHost(QHostAddress("8.8.8.8"), 53);
    if(!routeProbe.localAddress().isNull()
       && routeProbe.localAddress() != QHostAddress::AnyIPv4)
        return routeProbe.localAddress().toString();

    for(const QNetworkInterface& interface : QNetworkInterface::allInterfaces())
    {
        if(!(interface.flags() & QNetworkInterface::IsUp)
           || !(interface.flags() & QNetworkInterface::IsRunning)
           || interface.flags() & QNetworkInterface::IsLoopBack) continue;
        for(const QNetworkAddressEntry& entry : interface.addressEntries())
        {
            if(entry.ip().protocol() == QAbstractSocket::IPv4Protocol
               && !entry.ip().isLoopback()) return entry.ip().toString();
        }
    }
    return {};
}

bool ServerManager::mf_actionFailed(const QString& arg_id, const QString& arg_action,
                                    const QString& arg_reason)
{
    emit serverActionFinished(arg_id, arg_action, false, arg_reason);
    return false;
}
