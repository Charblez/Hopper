//---------------------------------------------------------------------------
// Filename: NetworkAccessManager.h
// Author: Charles Bassani
// Description: Handles sending and receiving data over the network
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPair>

#include "src/network/NetworkTicket.h"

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

    //POST with form fields, which are never logged. OAuth explains a refusal in
    //the ticket's errorBody().
    using FormFields = QList<QPair<QString, QString>>;
    NetworkTicket* sendForm(const QString& arg_url,
                            const FormFields& arg_fields,
                            int arg_priority = NetworkTicket::ePriority::NORMAL);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    unsigned int concurrentOperations() const;
    unsigned int activeOperations() const;

    void setConcurrentOperations(unsigned int arg_count);

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NetworkAccessManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    NetworkTicket* mf_makeTicket(const QNetworkRequest& arg_request,
                                 bool arg_isPost,
                                 const QByteArray& arg_data,
                                 QIODevice* argp_device,
                                 int arg_priority);

    void mf_pumpRequests();
    void mf_settleCancelled();
    NetworkTicket* mf_selectDispatchable();
    void mf_dispatch(NetworkTicket* argp_ticket);
    void mf_onTicketSettled(NetworkTicket* argp_ticket);
    void mf_releaseSlot(NetworkTicket* argp_ticket);

    //-----------------------------------------------------------------------
    // Forward Declarations
    //-----------------------------------------------------------------------
    friend class NetworkTicket;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QNetworkAccessManager* mp_nam = nullptr;

    QList<NetworkTicket*> m_pending;
    QHash<NetworkTicket*, QString> m_inFlightHost;
    QHash<QString, unsigned int> m_hostInFlight;
    unsigned int m_inFlight = 0;

    quint64 m_nextId = 1;
    unsigned int m_concurrentOperations = 6;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void concurrentOperationsChanged();
    void activeOperationsChanged();
};
