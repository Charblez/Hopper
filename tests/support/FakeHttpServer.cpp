//---------------------------------------------------------------------------
// Filename: FakeHttpServer.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FakeHttpServer.h"
//---------------------------------------------------------------------------

#include <QHostAddress>
#include <QTcpSocket>
#include <algorithm>
#include <memory>

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
FakeHttpServer::FakeHttpServer()
{
    listen(QHostAddress::LocalHost);
    connect(this, &QTcpServer::newConnection, this, &FakeHttpServer::mf_accept);
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void FakeHttpServer::serve(const QString& path, const QByteArray& body)
{
    route(path, [body](const FakeHttpRequest&) { return FakeHttpReply{200, body}; });
}

void FakeHttpServer::route(const QString& path, const Handler& handler)
{
    m_routes.insert(path, handler);
}

QString FakeHttpServer::url(const QString& path) const
{
    return QString("http://127.0.0.1:%1%2").arg(serverPort()).arg(path);
}

int FakeHttpServer::count(const QString& path) const
{
    return static_cast<int>(std::count_if(requests.cbegin(), requests.cend(),
        [&path](const FakeHttpRequest& request) { return request.path == path; }));
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void FakeHttpServer::mf_accept()
{
    while(QTcpSocket* p_socket = nextPendingConnection())
    {
        auto data = std::make_shared<QByteArray>();
        connect(p_socket, &QTcpSocket::disconnected, p_socket, &QObject::deleteLater);
        connect(p_socket, &QTcpSocket::readyRead, this, [this, p_socket, data]() {
            data->append(p_socket->readAll());
            const qsizetype headerEnd = data->indexOf("\r\n\r\n");
            if(headerEnd < 0) return;

            FakeHttpRequest request;
            const QList<QByteArray> lines = data->left(headerEnd).split('\n');
            const QList<QByteArray> first = lines.first().trimmed().split(' ');
            request.method = first.value(0);
            request.path = QString::fromUtf8(first.value(1));
            for(const QByteArray& line : lines.mid(1))
            {
                const qsizetype colon = line.indexOf(':');
                request.headers.insert(line.left(colon).toLower(), line.mid(colon + 1).trimmed());
            }
            request.body = data->mid(headerEnd + 4);
            if(request.body.size() < request.headers.value("content-length").toLongLong()) return;

            data->clear();
            requests.append(request);
            mf_answer(p_socket, request);
        });
    }
}

void FakeHttpServer::mf_answer(QTcpSocket* socket, const FakeHttpRequest& request)
{
    const auto handler = m_routes.constFind(request.path);
    const FakeHttpReply reply = handler == m_routes.cend() ? FakeHttpReply{404, {}} : (*handler)(request);
    socket->write("HTTP/1.1 " + QByteArray::number(reply.status) + " Reply\r\nContent-Type: "
                  + reply.contentType + "\r\nContent-Length: " + QByteArray::number(reply.body.size())
                  + "\r\nConnection: close\r\n\r\n");
    if(request.method != "HEAD") socket->write(reply.body);
    socket->disconnectFromHost();
}
