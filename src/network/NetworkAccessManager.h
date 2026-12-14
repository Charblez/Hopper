//---------------------------------------------------------------------------
// Filename: NetworkAccessManager.h
// Author: Charles Bassani
// Description: Handles sending and receiving data over the network
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QHash>
#include <QPair>
#include <QVector>
#include <QNetworkAccessManager>
#include <QTimer>
#include <chrono>

#include "src/network/NetworkTicket.h"
#include "src/network/NetworkBatch.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class NetworkBatch;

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
    Q_PROPERTY(unsigned int activeOperations READ activeOperations NOTIFY activeOperationsChanged)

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
    // Public Functions
    //-----------------------------------------------------------------------
    void init();
    NetworkTicket* fetchData(const QString& arg_url,
                             QIODevice* argp_device = nullptr,
                             int arg_priority = NetworkTicket::ePriority::NORMAL);
    NetworkTicket* sendData(const QString& arg_url,
                            const QByteArray& arg_data,
                            QIODevice* argp_device = nullptr,
                            int arg_priority = NetworkTicket::ePriority::NORMAL);
    NetworkBatch* whenAll(const QList<NetworkTicket*>& arg_tickets);

    //Extra request headers (e.g. API keys), which are never logged
    using HeaderList = QList<QPair<QByteArray, QByteArray>>;
    NetworkTicket* fetchDataWithHeaders(const QString& arg_url,
                                        const HeaderList& arg_headers,
                                        QIODevice* argp_device = nullptr,
                                        int arg_priority = NetworkTicket::ePriority::NORMAL);

    //POST with a JSON body and content type
    NetworkTicket* sendJson(const QString& arg_url,
                            const QByteArray& arg_json,
                            const HeaderList& arg_headers,
                            int arg_priority = NetworkTicket::ePriority::NORMAL);


    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    unsigned int concurrentOperations() const;
    unsigned int activeOperations() const;
    unsigned int maxPerHost() const;

    void setConcurrentOperations(unsigned int arg_count);
    void setMaxPerHost(unsigned int arg_count);
    void setRateLimit(double arg_requestsPerSecond, double arg_burst);
    void setDefaultMaxRetries(int arg_count);

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NetworkAccessManager(QObject* argp_parent = nullptr);
    ~NetworkAccessManager() override;

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    NetworkTicket* mf_makeTicket(const QNetworkRequest& arg_request,
                                 bool arg_isPost,
                                 const QByteArray& arg_data,
                                 QIODevice* argp_device,
                                 int arg_priority);

    void mf_pumpRequests();
    NetworkTicket* mf_selectDispatchable();
    bool mf_dispatch(NetworkTicket* argp_ticket);
    void mf_onTicketSettled(NetworkTicket* argp_ticket);
    void mf_releaseSlot(NetworkTicket* argp_ticket);
    void mf_refillTokens();
    int mf_msUntilNextToken() const;

    //-----------------------------------------------------------------------
    // Forward Declarations
    //-----------------------------------------------------------------------
    friend class NetworkTicket;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QNetworkAccessManager* mp_nam = nullptr;
    QTimer* mp_wakeTimer = nullptr;

    QVector<NetworkTicket*> m_pending;
    QHash<NetworkTicket*, QString> m_inFlightHost;
    QHash<QString, unsigned int> m_hostInFlight;
    unsigned int m_inFlight = 0;

    quint64 m_nextId = 1;
    unsigned int m_concurrentOperations = 6;
    unsigned int m_maxPerHost = 6;
    int m_defaultMaxRetries = 1;

    double m_tokens = 0.0;
    double m_tokenCapacity = 0.0;
    double m_refillPerSec = 0.0;
    std::chrono::steady_clock::time_point m_lastRefill;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void concurrentOperationsChanged();
    void activeOperationsChanged();
};

