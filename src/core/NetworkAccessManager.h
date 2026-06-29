//---------------------------------------------------------------------------
// Filename: NetworkAccessManager.h
// Author: Charles Bassani
// Description: Handles sending and receiving data over the network
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QNetworkAccessManager>
#include <QQueue>
#include <QHash>
#include <QFile>

#include "PendingNetworkRequest.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NetworkAccessManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(unsigned int concurrentOperations READ concurrentOperations WRITE setConcurrentOperations NOTIFY concurrentOperationsChanged)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    NetworkAccessManager(const NetworkAccessManager&) = delete;
    NetworkAccessManager(NetworkAccessManager&&) = delete;
    NetworkAccessManager& operator=(const NetworkAccessManager&) = delete;
    NetworkAccessManager& operator=(NetworkAccessManager&&) = delete;
    static NetworkAccessManager& instance();

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    void init();

    quint64 fetchData(const QString& arg_url, QFile* argp_file = nullptr);
    quint64 sendData(const QString& arg_url,
                     const QByteArray& arg_data,
                     QFile* argp_file = nullptr);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    const quint64 concurrentOperations() const;
    const quint64 activeOperations() const;

    void setConcurrentOperations(unsigned int arg_count);

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NetworkAccessManager(QObject* argp_parent = nullptr);
    ~NetworkAccessManager();

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_pumpRequests();
    void mf_dataReceived(QNetworkReply* argp_reply);
    void mf_fileDataReceived(QNetworkReply* argp_reply, QFile* argp_file);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    unsigned int m_concurrentOperations = 1;
    quint64 m_nextId = 1;
    QNetworkAccessManager* mp_nam;
    QQueue<PendingNetworkRequest*> m_pendingRequests;
    QHash<QNetworkReply*, quint64> m_inFlightRequests;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void concurrentOperationsChanged();
    void dataReceived(quint64 arg_id, const QByteArray& arg_data);
    void dataWritten(quint64, const QString& arg_filePath);
    void requestFailed(quint64 arg_id, const QString& arg_msg);
};

