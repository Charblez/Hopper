//---------------------------------------------------------------------------
// Filename: FakeHttpServer.h
// Author: Charles Bassani
// Description: Local web server with a reply per path, standing in for
//              Mojang, Microsoft, Fabric and the Forge mavens
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QTcpServer>
#include <functional>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct FakeHttpRequest
{
    QByteArray method;
    QString path;       //With its query
    QHash<QByteArray, QByteArray> headers;  //Lower case names
    QByteArray body;
};

struct FakeHttpReply
{
    int status = 200;
    QByteArray body;
    QByteArray contentType = "application/octet-stream";
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FakeHttpServer : public QTcpServer
{
public:
    using Handler = std::function<FakeHttpReply(const FakeHttpRequest&)>;

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    FakeHttpServer();

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Paths are exact; anything without a route answers 404
    void serve(const QString& path, const QByteArray& body);
    void route(const QString& path, const Handler& handler);

    QString url(const QString& path = QString()) const;
    int count(const QString& path) const;

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QList<FakeHttpRequest> requests;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_accept();
    void mf_answer(class QTcpSocket* socket, const FakeHttpRequest& request);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QHash<QString, Handler> m_routes;
};
