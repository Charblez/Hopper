//---------------------------------------------------------------------------
// Filename: UpnpDiscovery.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpDiscovery.h"
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QNetworkInterface>
#include <QObject>
#include <QSet>
#include <QUdpSocket>
#include <QVariant>
#include <QXmlStreamReader>

#include <algorithm>
#include <memory>
#include <vector>

#include "src/core/Logging.h"
#include "src/network/UpnpHttp.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define DISCOVERY_TIMEOUT_MS 3200
#define DISCOVERY_RESEND_MS 1200
#define MAX_SSDP_DATAGRAM_BYTES 8192
#define MAX_DISCOVERED_LOCATIONS 32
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
        QHostAddress responder;
        QString localIp;
    };

    QHostAddress sf_normalizeIpv4(const QHostAddress& arg_address)
    {
        bool ok = false;
        const quint32 ipv4 = arg_address.toIPv4Address(&ok);
        return ok ? QHostAddress(ipv4) : arg_address;
    }

    bool sf_isCancelled(const std::atomic_bool* argp_cancel)
    {
        return argp_cancel && argp_cancel->load();
    }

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

    QList<Location> sf_discover(QString& arg_error, const std::atomic_bool* argp_cancel)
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
        while(elapsed.elapsed() < DISCOVERY_TIMEOUT_MS && found.size() < MAX_DISCOVERED_LOCATIONS)
        {
            if(sf_isCancelled(argp_cancel))
            {
                arg_error = QObject::tr("UPnP discovery was cancelled.");
                return {};
            }

            for(SearchSocket& entry : sockets)
            {
                if(sf_isCancelled(argp_cancel))
                {
                    arg_error = QObject::tr("UPnP discovery was cancelled.");
                    return {};
                }
                if(!entry.socket->hasPendingDatagrams()) entry.socket->waitForReadyRead(25);
                while(entry.socket->hasPendingDatagrams() && found.size() < MAX_DISCOVERED_LOCATIONS)
                {
                    const qint64 pending = entry.socket->pendingDatagramSize();
                    if(pending <= 0 || pending > MAX_SSDP_DATAGRAM_BYTES)
                    {
                        entry.socket->readDatagram(nullptr, 0);
                        continue;
                    }

                    QByteArray datagram(static_cast<qsizetype>(pending), Qt::Uninitialized);
                    QHostAddress sender;
                    const qint64 read = entry.socket->readDatagram(datagram.data(), datagram.size(), &sender);
                    if(read <= 0) continue;
                    datagram.truncate(static_cast<qsizetype>(read));

                    const QUrl location(sf_header(datagram, "LOCATION"));
                    if(!UpnpDiscovery::isValidUrl(location, sender))
                    {
                        qCDebug(NETWORK) << "Rejected UPnP LOCATION URL" << location.toString()
                                         << "from responder" << sender.toString();
                        continue;
                    }

                    const QString key = location.toString().toCaseFolded() + '|' + entry.localIp;
                    if(!seen.contains(key))
                    {
                        seen.insert(key);
                        found.append({location, sf_normalizeIpv4(sender), entry.localIp});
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
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool UpnpDiscovery::isPrivateLanAddress(const QHostAddress& arg_address)
{
    const QHostAddress addr = sf_normalizeIpv4(arg_address);
    if(addr.protocol() != QAbstractSocket::IPv4Protocol) return false;

    const quint32 ip = addr.toIPv4Address();
    const quint8 b0 = static_cast<quint8>((ip >> 24) & 0xFF);
    const quint8 b1 = static_cast<quint8>((ip >> 16) & 0xFF);

    if(b0 == 10) return true;                                  // 10.0.0.0/8
    if(b0 == 172 && b1 >= 16 && b1 <= 31) return true;         // 172.16.0.0/12
    if(b0 == 192 && b1 == 168) return true;                    // 192.168.0.0/16
    if(b0 == 169 && b1 == 254 && ip != 0xA9FEA9FEu) return true; // 169.254.0.0/16 excluding metadata IP
    return false;
}

bool UpnpDiscovery::isValidUrl(const QUrl& arg_url,
                               const QHostAddress& arg_responder,
                               bool arg_allowLoopback)
{
    if(!arg_url.isValid() || arg_responder.isNull()) return false;
    if(arg_url.scheme().compare(QLatin1String("http"), Qt::CaseInsensitive) != 0) return false;
    if(!arg_url.userName().isEmpty() || !arg_url.password().isEmpty()) return false;

    const int port = arg_url.port();
    if(port != -1 && (port < 1 || port > 65535)) return false;

    //Require a literal IP (no DNS names/rebinding or alternative encodings)
    QHostAddress urlAddr;
    if(!urlAddr.setAddress(arg_url.host())) return false;

    const QHostAddress normalizedUrl = sf_normalizeIpv4(urlAddr);
    const QHostAddress normalizedResponder = sf_normalizeIpv4(arg_responder);
    if(normalizedUrl != normalizedResponder) return false;

    if(isPrivateLanAddress(normalizedUrl)) return true;
    return arg_allowLoopback && normalizedUrl.isLoopback();
}

QList<UpnpService> UpnpDiscovery::parseServices(const QByteArray& arg_description,
                                                const QUrl& arg_locationUrl,
                                                const QHostAddress& arg_responder,
                                                const QString& arg_localIp,
                                                bool arg_allowLoopback)
{
    if(!isValidUrl(arg_locationUrl, arg_responder, arg_allowLoopback)) return {};

    struct Parsed { QString type; QString controlUrl; };
    QList<Parsed> parsed;
    QUrl urlBase;
    bool hasUrlBase = false;
    QXmlStreamReader xml(arg_description);
    while(!xml.atEnd())
    {
        xml.readNext();
        if(!xml.isStartElement()) continue;
        if(xml.name() == u"URLBase")
        {
            hasUrlBase = true;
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

    QUrl base = arg_locationUrl;
    if(hasUrlBase)
    {
        if(!isValidUrl(urlBase, arg_responder, arg_allowLoopback))
        {
            qCDebug(NETWORK) << "Rejected UPnP URLBase" << urlBase.toString()
                             << "from responder" << arg_responder.toString();
            return {};
        }
        base = urlBase;
    }

    QList<UpnpService> services;
    for(const Parsed& service : parsed)
    {
        if(!service.type.startsWith("urn:schemas-upnp-org:service:WANIPConnection:")
           && !service.type.startsWith("urn:schemas-upnp-org:service:WANPPPConnection:")) continue;
        const QUrl control = base.resolved(QUrl(service.controlUrl));
        if(!isValidUrl(control, arg_responder, arg_allowLoopback))
        {
            qCDebug(NETWORK) << "Rejected UPnP controlURL" << control.toString()
                             << "from responder" << arg_responder.toString();
            continue;
        }
        services.append({control, service.type, arg_localIp, arg_locationUrl.host()});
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

QList<UpnpService> UpnpDiscovery::services(QStringList& arg_details,
                                           QString& arg_error,
                                           const std::atomic_bool* argp_cancel)
{
    QList<UpnpService> services;
    QSet<QString> seen;
    QString lastFailure;
    for(const Location& location : sf_discover(arg_error, argp_cancel))
    {
        if(sf_isCancelled(argp_cancel))
        {
            arg_error = QObject::tr("UPnP discovery was cancelled.");
            return {};
        }

        const UpnpHttpResponse description = UpnpHttp::send(location.url, "GET", {}, {}, argp_cancel);
        if(description.status < 200 || description.status >= 300 || description.body.isEmpty())
        {
            lastFailure = !description.error.isEmpty() ? description.error
                : QObject::tr("The router's description couldn't be read (HTTP %1).").arg(description.status);
            continue;
        }

        for(const UpnpService& service : parseServices(description.body, location.url,
                                                       location.responder, location.localIp))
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
