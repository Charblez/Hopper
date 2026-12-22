//---------------------------------------------------------------------------
// Filename: StaticHttpServer.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "StaticHttpServer.h"
//---------------------------------------------------------------------------

#include <QTcpSocket>

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
StaticHttpServer::StaticHttpServer(const QByteArray& body)
    : m_body(body)
{
    connect(this, &QTcpServer::newConnection, this, [this]()
    {
        QTcpSocket* socket = nextPendingConnection();
        connect(socket, &QTcpSocket::readyRead, socket, [this, socket]()
        {
            if(!socket->readAll().contains("\r\n\r\n")) return;
            socket->write("HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: "
                          + QByteArray::number(m_body.size()) + "\r\nConnection: close\r\n\r\n" + m_body);
            socket->disconnectFromHost();
        });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    });
    listen(QHostAddress::LocalHost);
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString StaticHttpServer::url(const QString& path) const
{
    return QString("http://127.0.0.1:%1/%2").arg(serverPort()).arg(path);
}
