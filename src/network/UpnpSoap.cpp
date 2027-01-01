//---------------------------------------------------------------------------
// Filename: UpnpSoap.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpSoap.h"
//---------------------------------------------------------------------------

#include <QObject>
#include <QXmlStreamReader>

#include "src/network/UpnpDiscovery.h"
#include "src/network/UpnpHttp.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
UpnpSoapResponse UpnpSoap::call(const UpnpService& arg_service,
                                const QString& arg_action,
                                const QList<QPair<QString, QString>>& arg_arguments,
                                const std::atomic_bool* argp_cancel)
{
    QByteArray body = "<?xml version=\"1.0\"?>"
                      "<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
                      "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\">"
                      "<s:Body><u:" + arg_action.toUtf8() + " xmlns:u=\"" + arg_service.type.toUtf8() + "\">";
    for(const auto& argument : arg_arguments)
        body += "<" + argument.first.toUtf8() + ">" + argument.second.toHtmlEscaped().toUtf8()
                + "</" + argument.first.toUtf8() + ">";
    body += "</u:" + arg_action.toUtf8() + "></s:Body></s:Envelope>";

    const UpnpHttpResponse http = UpnpHttp::send(arg_service.controlUrl, "POST",
        {{"Content-Type", "text/xml; charset=\"utf-8\""},
         {"SOAPAction", "\"" + arg_service.type.toUtf8() + "#" + arg_action.toUtf8() + "\""}},
        body,
        argp_cancel);

    UpnpSoapResponse response;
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
