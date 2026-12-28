//---------------------------------------------------------------------------
// Filename: UpnpDiscovery.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpDiscovery.h"
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QObject>
#include <QSet>
#include <QUdpSocket>
#include <QVariant>
#include <QXmlStreamReader>

#include <algorithm>
#include <memory>
#include <vector>

#include "src/network/UpnpHttp.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define DISCOVERY_TIMEOUT_MS 3200
#define DISCOVERY_RESEND_MS 1200
#define SSDP_ADDRESS "239.255.255.250"
#define SSDP_PORT 1900

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    struct Location
    {
        QUrl url;
        QString localIp;
    };

    QString sf_header(const QByteArray& arg_datagram, const QByteArray& arg_name)
    {
        for(QByteArray line : arg_datagram.split('\n'))
        {
            line = line.trimmed();
            const qsizetype colon = line.indexOf(':');
            if(colon > 0 && line.left(colon).trimmed().compare(arg_name, Qt::CaseInsensitive) == 0)
                return QString::fromUtf8(line.mid(colon + 1).trimmed());
        }
        return {};
    }

    QByteArray sf_searchRequest(const QByteArray& arg_target)
    {
        return "M-SEARCH * HTTP/1.1\r\n"
               "HOST: 239.255.255.250:1900\r\n"
               "MAN: \"ssdp:discover\"\r\n"
               "MX: 2\r\n"
               "ST: " + arg_target + "\r\n\r\n";
    }

    struct SearchSocket
    {
        std::unique_ptr<QUdpSocket> socket;
        QString localIp;
    };

    void sf_sendSearch(QUdpSocket& arg_socket)
    {
        static const QList<QByteArray> targets = {
            "upnp:rootdevice",
            "urn:schemas-upnp-org:device:InternetGatewayDevice:1",
            "urn:schemas-upnp-org:device:InternetGatewayDevice:2",
            "urn:schemas-upnp-org:service:WANIPConnection:1",
            "urn:schemas-upnp-org:service:WANIPConnection:2"
        };
        const QHostAddress multicast(SSDP_ADDRESS);
        for(const QByteArray& target : targets)
            arg_socket.writeDatagram(sf_searchRequest(target), multicast, SSDP_PORT);
    }

    //Searches from every active IPv4 interface; machines with VPNs or
    //virtual adapters otherwise send discovery out the wrong one
    std::vector<SearchSocket> sf_openSockets()
    {
        std::vector<SearchSocket> sockets;
        for(const QNetworkInterface& interface : QNetworkInterface::allInterfaces())
        {
            const auto flags = interface.flags();
            if(!flags.testFlag(QNetworkInterface::IsUp) || !flags.testFlag(QNetworkInterface::IsRunning)
               || flags.testFlag(QNetworkInterface::IsLoopBack)) continue;

            for(const QNetworkAddressEntry& entry : interface.addressEntries())
            {
                const QHostAddress address = entry.ip();
                if(address.protocol() != QAbstractSocket::IPv4Protocol || address.isLoopback()
                   || address.isLinkLocal()) continue;

                auto socket = std::make_unique<QUdpSocket>();
                if(!socket->bind(address, 0, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) continue;
                socket->setMulticastInterface(interface);
                socket->setSocketOption(QAbstractSocket::MulticastTtlOption, 2);
                sf_sendSearch(*socket);
                sockets.push_back({std::move(socket), address.toString()});
            }
        }
        return sockets;
    }

    QList<Location> sf_discover(QString& arg_error)
    {
        std::vector<SearchSocket> sockets = sf_openSockets();
        if(sockets.empty())
        {
            arg_error = QObject::tr("No active network connection was found.");
            return {};
        }

        QList<Location> found;
        QSet<QString> seen;
        QElapsedTimer elapsed;
        elapsed.start();
        bool resent = false;
        while(elapsed.elapsed() < DISCOVERY_TIMEOUT_MS)
        {
            for(SearchSocket& entry : sockets)
            {
                if(!entry.socket->hasPendingDatagrams()) entry.socket->waitForReadyRead(25);
                while(entry.socket->hasPendingDatagrams())
                {
                    QByteArray datagram(qsizetype(entry.socket->pendingDatagramSize()), Qt::Uninitialized);
                    entry.socket->readDatagram(datagram.data(), datagram.size());
                    const QUrl location(sf_header(datagram, "LOCATION"));
                    const QString key = location.toString().toCaseFolded() + '|' + entry.localIp;
                    if(location.isValid() && !seen.contains(key))
                    {
                        seen.insert(key);
                        found.append({location, entry.localIp});
                    }
                }
            }

            //Some routers miss the first burst
            if(!resent && elapsed.elapsed() >= DISCOVERY_RESEND_MS)
            {
                resent = true;
                for(SearchSocket& entry : sockets) sf_sendSearch(*entry.socket);
            }
        }

        if(found.isEmpty())
            arg_error = QObject::tr("No UPnP router answered. Make sure UPnP is enabled on your router.");
        return found;
    }

    QList<UpnpService> sf_parseServices(const QByteArray& arg_description, const Location& arg_location)
    {
        struct Parsed { QString type; QString controlUrl; };
        QList<Parsed> parsed;
        QUrl urlBase;
        QXmlStreamReader xml(arg_description);
        while(!xml.atEnd())
        {
            xml.readNext();
            if(!xml.isStartElement()) continue;
            if(xml.name() == u"URLBase")
            {
                urlBase = QUrl(xml.readElementText().trimmed());
                continue;
            }
            if(xml.name() != u"service") continue;

            Parsed service;
            while(!xml.atEnd())
            {
                xml.readNext();
                if(xml.isEndElement() && xml.name() == u"service") break;
                if(!xml.isStartElement()) continue;
                if(xml.name() == u"serviceType") service.type = xml.readElementText().trimmed();
                else if(xml.name() == u"controlURL") service.controlUrl = xml.readElementText().trimmed();
            }
            if(!service.type.isEmpty() && !service.controlUrl.isEmpty()) parsed.append(service);
        }
        if(xml.hasError()) return {};

        const QUrl base = urlBase.isValid() ? urlBase : arg_location.url;
        QList<UpnpService> services;
        for(const Parsed& service : parsed)
        {
            if(!service.type.startsWith("urn:schemas-upnp-org:service:WANIPConnection:")
               && !service.type.startsWith("urn:schemas-upnp-org:service:WANPPPConnection:")) continue;
            const QUrl control = base.resolved(QUrl(service.controlUrl));
            if(control.isValid()) services.append({control, service.type, arg_location.localIp, arg_location.url.host()});
        }

        //Prefer IP connections, then the newest service version
        std::sort(services.begin(), services.end(), [](const UpnpService& arg_left, const UpnpService& arg_right)
        {
            const bool leftIp = arg_left.type.contains("WANIPConnection");
            const bool rightIp = arg_right.type.contains("WANIPConnection");
            if(leftIp != rightIp) return leftIp;
            return arg_left.type > arg_right.type;
        });
        return services;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QList<UpnpService> UpnpDiscovery::services(QStringList& arg_details, QString& arg_error)
{
    QList<UpnpService> services;
    QSet<QString> seen;
    QString lastFailure;
    for(const Location& location : sf_discover(arg_error))
    {
        const UpnpHttpResponse description = UpnpHttp::send(location.url, "GET");
        if(description.status < 200 || description.status >= 300 || description.body.isEmpty())
        {
            lastFailure = !description.error.isEmpty() ? description.error
                : QObject::tr("The router's description couldn't be read (HTTP %1).").arg(description.status);
            continue;
        }

        for(const UpnpService& service : sf_parseServices(description.body, location))
        {
            const QString key = service.controlUrl.toString().toCaseFolded() + '|' + service.type.toCaseFolded();
            if(seen.contains(key)) continue;
            seen.insert(key);
            services.append(service);
        }
    }

    if(services.isEmpty() && arg_error.isEmpty())
        arg_error = !lastFailure.isEmpty() ? lastFailure
            : QObject::tr("A UPnP device answered, but it isn't a router that supports port forwarding.");
    if(!services.isEmpty())
        arg_details.append(QString("Found UPnP gateway %1 from %2").arg(services.first().gateway,
                                                                        services.first().localIp));
    return services;
}
