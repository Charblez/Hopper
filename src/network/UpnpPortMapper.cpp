//---------------------------------------------------------------------------
// Filename: UpnpPortMapper.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpPortMapper.h"
//---------------------------------------------------------------------------

#include <QElapsedTimer>
#include <QEventLoop>
#include <QHash>
#include <QHostAddress>
#include <QNetworkAccessManager>
#include <QNetworkInterface>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSet>
#include <QTimer>
#include <QUdpSocket>
#include <QUrl>
#include <QXmlStreamReader>

#include <algorithm>
#include <memory>
#include <vector>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define DISCOVERY_TIMEOUT_MS 3200
#define DISCOVERY_RESEND_MS 1200
#define HTTP_TIMEOUT_MS 5000
#define MAX_RESPONSE_BYTES (2 * 1024 * 1024)
#define SSDP_ADDRESS "239.255.255.250"
#define SSDP_PORT 1900

//UPnP error codes
#define UPNP_NO_SUCH_ENTRY 714
#define UPNP_CONFLICT 718

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    struct Location
    {
        QUrl url;
        QString localIp;
    };

    struct Service
    {
        QUrl controlUrl;
        QString type;
        QString localIp;
        QString gateway;
    };

    struct HttpResponse
    {
        int status = 0;
        QByteArray body;
        QString error;
    };

    struct SoapResponse
    {
        bool ok = false;
        int errorCode = 0;
        QString errorDescription;
        QHash<QString, QString> values;
    };

    struct ProtocolResult
    {
        bool ok = false;
        bool created = false;
        QString detail;
    };

    HttpResponse sf_http(const QUrl& arg_url, const QByteArray& arg_method,
                         const QList<QPair<QByteArray, QByteArray>>& arg_headers = {},
                         const QByteArray& arg_body = {})
    {
        HttpResponse response;
        if(!arg_url.isValid() || (arg_url.scheme() != "http" && arg_url.scheme() != "https"))
        {
            response.error = QObject::tr("The router returned an invalid control address.");
            return response;
        }

        //Routers are on the LAN; a system proxy can't reach them
        QNetworkAccessManager manager;
        manager.setProxy(QNetworkProxy::NoProxy);

        QNetworkRequest request(arg_url);
        request.setRawHeader("User-Agent", "Hopper/" HOPPER_VERSION " UPnP");
        for(const auto& header : arg_headers) request.setRawHeader(header.first, header.second);

        QNetworkReply* p_reply = arg_method == "GET" ? manager.get(request)
                                                     : manager.sendCustomRequest(request, arg_method, arg_body);
        QEventLoop loop;
        QTimer timeout;
        timeout.setSingleShot(true);
        QObject::connect(p_reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        QObject::connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
        timeout.start(HTTP_TIMEOUT_MS);
        loop.exec();

        if(!p_reply->isFinished())
        {
            response.error = QObject::tr("The router didn't respond in time.");
            p_reply->abort();
        }
        else
        {
            response.status = p_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            response.body = p_reply->read(MAX_RESPONSE_BYTES + 1);
            if(response.body.size() > MAX_RESPONSE_BYTES)
            {
                response.body.clear();
                response.error = QObject::tr("The router's response was unexpectedly large.");
            }
            //SOAP faults arrive as HTTP 500 with a body worth reading
            else if(p_reply->error() != QNetworkReply::NoError && response.body.isEmpty())
            {
                response.error = p_reply->errorString();
            }
        }
        delete p_reply;
        return response;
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

    //Searches from every active IPv4 interface; machines with VPNs or
    //virtual adapters otherwise send discovery out the wrong one
    QList<Location> sf_discover(QString& arg_error)
    {
        struct Socket
        {
            std::unique_ptr<QUdpSocket> socket;
            QString localIp;
        };

        std::vector<Socket> sockets;
        const QList<QByteArray> targets = {
            "upnp:rootdevice",
            "urn:schemas-upnp-org:device:InternetGatewayDevice:1",
            "urn:schemas-upnp-org:device:InternetGatewayDevice:2",
            "urn:schemas-upnp-org:service:WANIPConnection:1",
            "urn:schemas-upnp-org:service:WANIPConnection:2"
        };
        const QHostAddress multicast(SSDP_ADDRESS);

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
                for(const QByteArray& target : targets)
                    socket->writeDatagram(sf_searchRequest(target), multicast, SSDP_PORT);
                sockets.push_back({std::move(socket), address.toString()});
            }
        }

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
            for(Socket& entry : sockets)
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
                for(Socket& entry : sockets)
                    for(const QByteArray& target : targets)
                        entry.socket->writeDatagram(sf_searchRequest(target), multicast, SSDP_PORT);
            }
        }

        if(found.isEmpty())
            arg_error = QObject::tr("No UPnP router answered. Make sure UPnP is enabled on your router.");
        return found;
    }

    QList<Service> sf_parseServices(const QByteArray& arg_description, const Location& arg_location)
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
        QList<Service> services;
        for(const Parsed& service : parsed)
        {
            if(!service.type.startsWith("urn:schemas-upnp-org:service:WANIPConnection:")
               && !service.type.startsWith("urn:schemas-upnp-org:service:WANPPPConnection:")) continue;
            const QUrl control = base.resolved(QUrl(service.controlUrl));
            if(control.isValid()) services.append({control, service.type, arg_location.localIp, arg_location.url.host()});
        }

        //Prefer IP connections, then the newest service version
        std::sort(services.begin(), services.end(), [](const Service& arg_left, const Service& arg_right)
        {
            const bool leftIp = arg_left.type.contains("WANIPConnection");
            const bool rightIp = arg_right.type.contains("WANIPConnection");
            if(leftIp != rightIp) return leftIp;
            return arg_left.type > arg_right.type;
        });
        return services;
    }

    QList<Service> sf_discoverServices(QStringList& arg_details, QString& arg_error)
    {
        QList<Service> services;
        QSet<QString> seen;
        QString lastFailure;
        for(const Location& location : sf_discover(arg_error))
        {
            const HttpResponse description = sf_http(location.url, "GET");
            if(description.status < 200 || description.status >= 300 || description.body.isEmpty())
            {
                lastFailure = !description.error.isEmpty() ? description.error
                    : QObject::tr("The router's description couldn't be read (HTTP %1).").arg(description.status);
                continue;
            }

            for(const Service& service : sf_parseServices(description.body, location))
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

    SoapResponse sf_soap(const Service& arg_service, const QString& arg_action,
                         const QList<QPair<QString, QString>>& arg_arguments)
    {
        QByteArray body = "<?xml version=\"1.0\"?>"
                          "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                          "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
                          "<s:Body><u:" + arg_action.toUtf8() + " xmlns:u=\"" + arg_service.type.toUtf8() + "\">";
        for(const auto& argument : arg_arguments)
            body += "<" + argument.first.toUtf8() + ">" + argument.second.toHtmlEscaped().toUtf8()
                    + "</" + argument.first.toUtf8() + ">";
        body += "</u:" + arg_action.toUtf8() + "></s:Body></s:Envelope>";

        const HttpResponse http = sf_http(arg_service.controlUrl, "POST",
            {{"Content-Type", "text/xml; charset=\"utf-8\""},
             {"SOAPAction", "\"" + arg_service.type.toUtf8() + "#" + arg_action.toUtf8() + "\""}},
            body);

        SoapResponse response;
        QXmlStreamReader xml(http.body);
        while(!xml.atEnd())
        {
            xml.readNext();
            if(!xml.isStartElement()) continue;
            const QString name = xml.name().toString();
            if(name != "errorCode" && name != "errorDescription" && !name.startsWith("New")) continue;
            const QString value = xml.readElementText(QXmlStreamReader::SkipChildElements).trimmed();
            response.values.insert(name, value);
            if(name == "errorCode") response.errorCode = value.toInt();
            else if(name == "errorDescription") response.errorDescription = value;
        }

        response.ok = http.status >= 200 && http.status < 300 && response.errorCode == 0;
        if(!response.ok && response.errorDescription.isEmpty())
            response.errorDescription = !http.error.isEmpty() ? http.error
                : QObject::tr("The router rejected the request (HTTP %1).").arg(http.status);
        return response;
    }

    SoapResponse sf_existingMapping(const Service& arg_service, quint16 arg_port, const QString& arg_protocol)
    {
        return sf_soap(arg_service, "GetSpecificPortMappingEntry",
                       {{"NewRemoteHost", ""}, {"NewExternalPort", QString::number(arg_port)},
                        {"NewProtocol", arg_protocol}});
    }

    bool sf_pointsHere(const SoapResponse& arg_mapping, const Service& arg_service, quint16 arg_port)
    {
        return arg_mapping.ok
               && arg_mapping.values.value("NewInternalClient") == arg_service.localIp
               && arg_mapping.values.value("NewInternalPort") == QString::number(arg_port);
    }

    SoapResponse sf_delete(const Service& arg_service, quint16 arg_port, const QString& arg_protocol)
    {
        return sf_soap(arg_service, "DeletePortMapping",
                       {{"NewRemoteHost", ""}, {"NewExternalPort", QString::number(arg_port)},
                        {"NewProtocol", arg_protocol}});
    }

    ProtocolResult sf_addProtocol(const Service& arg_service, quint16 arg_port,
                                  const QString& arg_protocol, const QString& arg_description)
    {
        const QString port = QString::number(arg_port);
        const SoapResponse response = sf_soap(arg_service, "AddPortMapping",
            {{"NewRemoteHost", ""}, {"NewExternalPort", port}, {"NewProtocol", arg_protocol},
             {"NewInternalPort", port}, {"NewInternalClient", arg_service.localIp},
             {"NewEnabled", "1"}, {"NewPortMappingDescription", arg_description.left(64)},
             {"NewLeaseDuration", "0"}});
        if(response.ok) return {true, true, arg_protocol + " mapping created"};

        //Already mapped: fine if it's ours, from an earlier run
        if(response.errorCode == UPNP_CONFLICT)
        {
            if(sf_pointsHere(sf_existingMapping(arg_service, arg_port, arg_protocol), arg_service, arg_port))
                return {true, false, arg_protocol + " mapping already points here"};
            return {false, false, QObject::tr("Port %1 is already forwarded to another device.").arg(arg_port)};
        }

        return {false, false, response.errorDescription
                              + (response.errorCode > 0 ? QString(" (UPnP error %1)").arg(response.errorCode) : QString())};
    }

    ProtocolResult sf_removeProtocol(const Service& arg_service, quint16 arg_port, const QString& arg_protocol)
    {
        const SoapResponse existing = sf_existingMapping(arg_service, arg_port, arg_protocol);
        if(existing.errorCode == UPNP_NO_SUCH_ENTRY) return {true, false, "No " + arg_protocol + " mapping existed"};
        if(!existing.ok) return {false, false, existing.errorDescription};
        if(!sf_pointsHere(existing, arg_service, arg_port))
            return {false, false, QObject::tr("The forwarding rule belongs to another device, so Hopper left it alone.")};

        const SoapResponse removed = sf_delete(arg_service, arg_port, arg_protocol);
        if(removed.ok || removed.errorCode == UPNP_NO_SUCH_ENTRY) return {true, removed.ok, arg_protocol + " mapping removed"};
        return {false, false, removed.errorDescription};
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
UpnpResult UpnpPortMapper::addMapping(quint16 arg_port, const QString& arg_description)
{
    UpnpResult result;
    QString error;
    const QList<Service> services = sf_discoverServices(result.details, error);
    if(services.isEmpty())
    {
        result.summary = error;
        return result;
    }

    QString lastFailure;
    for(const Service& service : services)
    {
        //Minecraft uses TCP; UDP covers the query protocol
        const ProtocolResult tcp = sf_addProtocol(service, arg_port, "TCP", arg_description);
        result.details.append(tcp.detail);
        if(!tcp.ok)
        {
            lastFailure = tcp.detail;
            continue;
        }

        const ProtocolResult udp = sf_addProtocol(service, arg_port, "UDP", arg_description);
        result.details.append(udp.detail);
        if(!udp.ok)
        {
            if(tcp.created) sf_delete(service, arg_port, "TCP");
            lastFailure = udp.detail;
            continue;
        }

        result.ok = true;
        result.externalAddress = sf_soap(service, "GetExternalIPAddress", {}).values.value("NewExternalIPAddress");
        result.summary = QObject::tr("Port %1 is forwarded to this computer.").arg(arg_port);
        return result;
    }

    result.summary = QObject::tr("The router refused to forward the port: %1").arg(lastFailure);
    return result;
}

UpnpResult UpnpPortMapper::removeMapping(quint16 arg_port)
{
    UpnpResult result;
    QString error;
    const QList<Service> services = sf_discoverServices(result.details, error);
    if(services.isEmpty())
    {
        result.summary = error;
        return result;
    }

    QString lastFailure;
    for(const Service& service : services)
    {
        bool removed = true;
        for(const QString& protocol : {QStringLiteral("TCP"), QStringLiteral("UDP")})
        {
            const ProtocolResult response = sf_removeProtocol(service, arg_port, protocol);
            result.details.append(response.detail);
            if(!response.ok) lastFailure = response.detail;
            removed = removed && response.ok;
        }

        if(removed)
        {
            result.ok = true;
            result.summary = QObject::tr("Port forwarding removed.");
            return result;
        }
    }

    result.summary = QObject::tr("The forwarding rule couldn't be removed: %1").arg(lastFailure);
    return result;
}
