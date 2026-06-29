//---------------------------------------------------------------------------
// Filename: .cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkAccessManager.h"
//---------------------------------------------------------------------------

#include <QNetworkReply>
#include <chrono>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
NetworkAccessManager &NetworkAccessManager::instance()
{
    static NetworkAccessManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void NetworkAccessManager::init()
{
    //Nothing at the moment. Might check trading-post later on
}

quint64 NetworkAccessManager::fetchData(const QString &arg_url, QFile* argp_file)
{
    //Generate request and add to queue as fetch
    QUrl url(arg_url);
    QNetworkRequest request(url);
    request.setTransferTimeout(std::chrono::milliseconds(5000));
    quint64 id = m_nextId++;

    PendingNetworkRequest* p_request = new PendingNetworkRequest();
    p_request->request = request;
    p_request->id = id;

    if(argp_file)
    {
        p_request->writeFile = true;
        p_request->p_file = argp_file;
    }

    m_pendingRequests.enqueue(p_request);

    mf_pumpRequests();

    return id;
}

quint64 NetworkAccessManager::sendData(const QString &arg_url, const QByteArray &arg_data, QFile* argp_file)
{
    //Generate request and add to queue as fetch
    QUrl url(arg_url);
    QNetworkRequest request(url);
    quint64 id = m_nextId++;

    PendingNetworkRequest* p_request = new PendingNetworkRequest();
    p_request->request = request;
    p_request->isPost = false;
    p_request->id = id;
    p_request->data = arg_data;

    if(argp_file)
    {
        p_request->writeFile = true;
        p_request->p_file = argp_file;
    }

    m_pendingRequests.enqueue(p_request);

    mf_pumpRequests();

    return id;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
const quint64 NetworkAccessManager::concurrentOperations() const { return m_concurrentOperations; }
const quint64 NetworkAccessManager::activeOperations() const { return m_inFlightRequests.size(); }

void NetworkAccessManager::setConcurrentOperations(unsigned int arg_count)
{
    if(arg_count != m_concurrentOperations)
    {
        m_concurrentOperations = arg_count;
        emit concurrentOperationsChanged();
    }
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
NetworkAccessManager::NetworkAccessManager(QObject *argp_parent)
{
    mp_nam = new QNetworkAccessManager();
}

NetworkAccessManager::~NetworkAccessManager()
{
    for(const PendingNetworkRequest* p_val : m_pendingRequests) delete p_val;
    for(const QNetworkReply* p_val : m_inFlightRequests.keys()) delete p_val;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void NetworkAccessManager::mf_pumpRequests()
{
    while(m_inFlightRequests.size() < m_concurrentOperations && !m_pendingRequests.isEmpty())
    {
        const PendingNetworkRequest* p_request = m_pendingRequests.dequeue();
        QNetworkReply* p_reply;
        if(p_request->isPost)
        {
            p_reply = mp_nam->post(p_request->request, p_request->data);
        }
        else
        {
            p_reply = mp_nam->get(p_request->request);
        }

        m_inFlightRequests.insert(p_reply, p_request->id);


        if(p_request->writeFile)
        {
            QFile* p_file = p_request->p_file;
            if(!p_file->open(QIODevice::WriteOnly))
            {
                qCCritical(NETWORK) << "Couldn't open file to stream data into: " << p_file->fileName();
            }
            else
            {
                QObject::connect(p_reply, &QNetworkReply::readyRead, this, [this, p_reply, p_file](){
                    p_file->write(p_reply->readAll());
                });

                QObject::connect(p_reply, &QNetworkReply::finished, this, [this, p_reply, p_file](){
                    mf_fileDataReceived(p_reply, p_file);
                });
            }
        }
        else
        {
            QObject::connect(p_reply, &QNetworkReply::finished, this, [this, p_reply](){
                mf_dataReceived(p_reply);
            });
        }

        delete p_request;
    }
}

void NetworkAccessManager::mf_dataReceived(QNetworkReply *argp_reply)
{
    quint64 id = m_inFlightRequests.take(argp_reply);

    if(argp_reply->error() != QNetworkReply::NoError)
    {
        emit requestFailed(id, argp_reply->errorString());
        qCCritical(NETWORK) << "Network reply error from" << argp_reply->url().toString()
                            << "- Error: " << argp_reply->errorString() << "- ID:" << id;
    }
    else
    {
        emit dataReceived(id, argp_reply->readAll());
        qCDebug(NETWORK) << "Reply received from" << argp_reply->url().toString() << "- ID:" << id;
    }

    argp_reply->deleteLater();

    mf_pumpRequests();
}

void NetworkAccessManager::mf_fileDataReceived(QNetworkReply *argp_reply, QFile* argp_file)
{
    quint64 id = m_inFlightRequests.take(argp_reply);

    if(argp_reply->error() != QNetworkReply::NoError)
    {
        argp_file->close();
        argp_file->remove();
        emit requestFailed(id, argp_reply->errorString());
        qCCritical(NETWORK) << "Network reply error from" << argp_reply->url().toString()
                            << "- Error: " << argp_reply->errorString() << "- ID:" << id;
    }
    else
    {
        argp_file->close();
        emit dataWritten(id, argp_file->fileName());
        qCDebug(NETWORK) << "Reply received from" << argp_reply->url().toString()
                         << "- Written to:" << argp_file->fileName()
                         << "- ID:" << id;
    }

    argp_reply->deleteLater();

    mf_pumpRequests();
}