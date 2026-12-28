//---------------------------------------------------------------------------
// Filename: ServerNetworkHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerNetworkHandler.h"
//---------------------------------------------------------------------------

#include <QNetworkInterface>
#include <QUdpSocket>

#include "../properties/ServerPropertiesFile.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define DEFAULT_SERVER_PORT 25565

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    QString sf_lanAddress()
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
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerNetworkHandler::ServerNetworkHandler(QObject* argp_parent)
    : QObject(argp_parent), m_upnpHandler(this)
{
    QObject::connect(&m_upnpHandler, &UpnpHandler::portMappingAdded, this,
                     [this](const QString& arg_id, const QString& arg_externalAddress, quint16 arg_port)
    {
        m_busyServers.remove(arg_id);
        m_mappedPorts.insert(arg_id, arg_port);
        if(!arg_externalAddress.isEmpty()) m_externalAddresses.insert(arg_id, arg_externalAddress);
        emit networkChanged(arg_id);
        emit ruleFinished(arg_id, true, tr("UPnP is forwarding TCP port %1.").arg(arg_port));
    });

    QObject::connect(&m_upnpHandler, &UpnpHandler::portMappingRemoved, this,
                     [this](const QString& arg_id, quint16)
    {
        m_busyServers.remove(arg_id);
        m_mappedPorts.remove(arg_id);
        m_externalAddresses.remove(arg_id);
        emit networkChanged(arg_id);
        emit ruleFinished(arg_id, true, tr("UPnP rule removed."));
    });

    QObject::connect(&m_upnpHandler, &UpnpHandler::operationFailed, this,
                     [this](const QString& arg_id, const QString& arg_reason)
    {
        m_busyServers.remove(arg_id);
        emit networkChanged(arg_id);
        emit ruleFinished(arg_id, false, arg_reason);
    });
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ServerNetworkHandler::port(const Server& arg_server)
{
    QList<ServerPropertiesFile::Entry> entries;
    if(!ServerPropertiesFile::read(arg_server.serverDir().filePath("server.properties"), entries)) return 0;

    for(const ServerPropertiesFile::Entry& entry : entries)
    {
        if(entry.key != "server-port") continue;
        bool ok = false;
        const int port = entry.value.trimmed().toInt(&ok);
        return ok && port > 0 && port <= 65535 ? port : 0;
    }
    return DEFAULT_SERVER_PORT;
}

QString ServerNetworkHandler::address(const Server& arg_server) const
{
    const int serverPort = port(arg_server);
    if(serverPort == 0) return {};

    QString host = m_externalAddresses.value(arg_server.id());
    if(host.isEmpty()) host = sf_lanAddress();
    if(host.isEmpty()) return {};
    return serverPort == DEFAULT_SERVER_PORT ? host : QString("%1:%2").arg(host).arg(serverPort);
}

bool ServerNetworkHandler::hasPublicAddress(const QString& arg_id) const
{
    return !m_externalAddresses.value(arg_id).isEmpty();
}

bool ServerNetworkHandler::isMapped(const QString& arg_id) const
{
    return m_mappedPorts.contains(arg_id);
}

bool ServerNetworkHandler::isBusy(const QString& arg_id) const
{
    return m_busyServers.contains(arg_id);
}

void ServerNetworkHandler::addRule(const Server& arg_server)
{
    const QString id = arg_server.id();
    if(m_busyServers.contains(id)) return;

    const int serverPort = port(arg_server);
    if(serverPort == 0)
    {
        emit ruleFinished(id, false, tr("A valid server port was not found."));
        return;
    }

    m_busyServers.insert(id);
    emit networkChanged(id);
    m_upnpHandler.addPortMapping(id, static_cast<quint16>(serverPort),
                                 QString("Hopper - %1").arg(arg_server.name()));
}

void ServerNetworkHandler::removeRule(const QString& arg_id, const Server* argp_server)
{
    if(m_busyServers.contains(arg_id)) return;

    //The port may have changed in server.properties since it was mapped
    const int configuredPort = argp_server ? port(*argp_server) : 0;
    const quint16 mappedPort = m_mappedPorts.value(arg_id, static_cast<quint16>(configuredPort));
    if(mappedPort == 0)
    {
        emit ruleFinished(arg_id, false, tr("A valid mapped port was not found."));
        return;
    }

    m_busyServers.insert(arg_id);
    emit networkChanged(arg_id);
    m_upnpHandler.removePortMapping(arg_id, mappedPort);
}
