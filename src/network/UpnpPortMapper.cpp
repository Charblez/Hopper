//---------------------------------------------------------------------------
// Filename: UpnpPortMapper.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpPortMapper.h"
//---------------------------------------------------------------------------

#include <QObject>

#include "src/network/UpnpDiscovery.h"
#include "src/network/UpnpSoap.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
//UPnP error codes
#define UPNP_NO_SUCH_ENTRY 714
#define UPNP_CONFLICT 718

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    struct ProtocolResult
    {
        bool ok = false;
        bool created = false;
        QString detail;
    };

    UpnpSoapResponse sf_existingMapping(const UpnpService& arg_service, quint16 arg_port, const QString& arg_protocol)
    {
        return UpnpSoap::call(arg_service, "GetSpecificPortMappingEntry",
                              {{"NewRemoteHost", ""}, {"NewExternalPort", QString::number(arg_port)},
                               {"NewProtocol", arg_protocol}});
    }

    bool sf_pointsHere(const UpnpSoapResponse& arg_mapping, const UpnpService& arg_service, quint16 arg_port)
    {
        return arg_mapping.ok
               && arg_mapping.values.value("NewInternalClient") == arg_service.localIp
               && arg_mapping.values.value("NewInternalPort") == QString::number(arg_port);
    }

    UpnpSoapResponse sf_delete(const UpnpService& arg_service, quint16 arg_port, const QString& arg_protocol)
    {
        return UpnpSoap::call(arg_service, "DeletePortMapping",
                              {{"NewRemoteHost", ""}, {"NewExternalPort", QString::number(arg_port)},
                               {"NewProtocol", arg_protocol}});
    }

    ProtocolResult sf_addProtocol(const UpnpService& arg_service, quint16 arg_port,
                                  const QString& arg_protocol, const QString& arg_description)
    {
        const QString port = QString::number(arg_port);
        const UpnpSoapResponse response = UpnpSoap::call(arg_service, "AddPortMapping",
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

    ProtocolResult sf_removeProtocol(const UpnpService& arg_service, quint16 arg_port, const QString& arg_protocol)
    {
        const UpnpSoapResponse existing = sf_existingMapping(arg_service, arg_port, arg_protocol);
        if(existing.errorCode == UPNP_NO_SUCH_ENTRY) return {true, false, "No " + arg_protocol + " mapping existed"};
        if(!existing.ok) return {false, false, existing.errorDescription};
        if(!sf_pointsHere(existing, arg_service, arg_port))
            return {false, false, QObject::tr("The forwarding rule belongs to another device, so Hopper left it alone.")};

        const UpnpSoapResponse removed = sf_delete(arg_service, arg_port, arg_protocol);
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
    const QList<UpnpService> services = UpnpDiscovery::services(result.details, error);
    if(services.isEmpty())
    {
        result.summary = error;
        return result;
    }

    QString lastFailure;
    for(const UpnpService& service : services)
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
        result.externalAddress = UpnpSoap::call(service, "GetExternalIPAddress").values.value("NewExternalIPAddress");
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
    const QList<UpnpService> services = UpnpDiscovery::services(result.details, error);
    if(services.isEmpty())
    {
        result.summary = error;
        return result;
    }

    QString lastFailure;
    for(const UpnpService& service : services)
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
