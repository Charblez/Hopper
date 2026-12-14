//---------------------------------------------------------------------------
// Filename: NetworkAccessManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkAccessManager.h"
//---------------------------------------------------------------------------

#include <QNetworkReply>
#include <QTimer>
#include <QIODevice>
#include <algorithm>
#include <cmath>
#include <chrono>

#include "../core/SettingsManager.h"
#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
//Some APIs (PaperMC's Fill) reject requests without an identifying agent
#define HOPPER_USER_AGENT "Hopper/" HOPPER_VERSION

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
    NetworkSettings* p_settings = SettingsManager::instance().networkSettings();
    setConcurrentOperations(qMax(1, p_settings->concurrentOperations()));
    QObject::connect(p_settings, &NetworkSettings::concurrentOperationsChanged,
                     this, [this, p_settings]()
    {
        setConcurrentOperations(qMax(1, p_settings->concurrentOperations()));
    });

    //Might check trading-post later on
}

NetworkTicket *NetworkAccessManager::fetchData(const QString &arg_url, QIODevice *argp_device, int arg_priority)
{
    QNetworkRequest request{QUrl(arg_url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, HOPPER_USER_AGENT);
    request.setTransferTimeout(std::chrono::milliseconds(5000));
    return mf_makeTicket(request, false, QByteArray(), argp_device, arg_priority);
}

NetworkTicket* NetworkAccessManager::sendData(const QString &arg_url,
                                              const QByteArray &arg_data,
                                              QIODevice* argp_device,
                                              int arg_priority)
{
    QNetworkRequest request{QUrl(arg_url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, HOPPER_USER_AGENT);
    request.setTransferTimeout(std::chrono::milliseconds(5000));
    return mf_makeTicket(request, /*isPost*/true, arg_data, argp_device, arg_priority);
}

NetworkBatch* NetworkAccessManager::whenAll(const QList<NetworkTicket*> &arg_tickets)
{
    return new NetworkBatch(arg_tickets, this);
}

NetworkTicket* NetworkAccessManager::fetchDataWithHeaders(const QString& arg_url,
                                                          const HeaderList& arg_headers,
                                                          QIODevice* argp_device,
                                                          int arg_priority)
{
    QNetworkRequest request{QUrl(arg_url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, HOPPER_USER_AGENT);
    request.setTransferTimeout(std::chrono::milliseconds(5000));
    for(const auto& header : arg_headers) request.setRawHeader(header.first, header.second);
    return mf_makeTicket(request, false, QByteArray(), argp_device, arg_priority);
}

NetworkTicket* NetworkAccessManager::sendJson(const QString& arg_url,
                                              const QByteArray& arg_json,
                                              const HeaderList& arg_headers,
                                              int arg_priority)
{
    QNetworkRequest request{QUrl(arg_url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, HOPPER_USER_AGENT);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/json"));
    request.setTransferTimeout(std::chrono::milliseconds(5000));
    for(const auto& header : arg_headers) request.setRawHeader(header.first, header.second);
    return mf_makeTicket(request, /*isPost*/true, arg_json, nullptr, arg_priority);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
unsigned int NetworkAccessManager::concurrentOperations() const { return m_concurrentOperations; }
unsigned int NetworkAccessManager::activeOperations() const { return m_inFlight; }
unsigned int NetworkAccessManager::maxPerHost() const { return m_maxPerHost; }

void NetworkAccessManager::setConcurrentOperations(unsigned int arg_count)
{
    if(arg_count != m_concurrentOperations)
    {
        m_concurrentOperations = arg_count;
        emit concurrentOperationsChanged();
        mf_pumpRequests();
    }
}

void NetworkAccessManager::setMaxPerHost(unsigned int arg_count)
{
    if(arg_count != m_maxPerHost)
    {
        m_maxPerHost = arg_count;
        mf_pumpRequests();
    }
}

void NetworkAccessManager::setRateLimit(double arg_requestsPerSecond, double arg_burst)
{
    m_refillPerSec  = arg_requestsPerSecond;
    m_tokenCapacity = arg_burst;
    m_tokens        = arg_burst;
    m_lastRefill    = std::chrono::steady_clock::now();
    mf_pumpRequests();
}

void NetworkAccessManager::setDefaultMaxRetries(int arg_count)
{
    m_defaultMaxRetries = arg_count;
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
NetworkAccessManager::NetworkAccessManager(QObject *argp_parent)
    : QObject(argp_parent)
{
    mp_nam = new QNetworkAccessManager(this);

    mp_wakeTimer = new QTimer(this);
    mp_wakeTimer->setSingleShot(true);
    QObject::connect(mp_wakeTimer, &QTimer::timeout,
                     this, &NetworkAccessManager::mf_pumpRequests);

    m_lastRefill = std::chrono::steady_clock::now();
}

NetworkAccessManager::~NetworkAccessManager() {}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
NetworkTicket* NetworkAccessManager::mf_makeTicket(const QNetworkRequest &arg_request,
                                                   bool arg_isPost,
                                                   const QByteArray &arg_data,
                                                   QIODevice* argp_device,
                                                   int arg_priority)
{
    NetworkTicket* p_ticket = new NetworkTicket(this);
    p_ticket->mp_manager   = this;
    p_ticket->m_id         = m_nextId++;
    p_ticket->m_request    = arg_request;
    p_ticket->m_isPost     = arg_isPost;
    p_ticket->m_data       = arg_data;
    p_ticket->m_priority   = arg_priority;
    p_ticket->m_maxRetries = m_defaultMaxRetries;

    if(argp_device)
    {
        p_ticket->m_writeFile = true;
        p_ticket->mp_device   = argp_device;
    }

    QObject::connect(p_ticket, &NetworkTicket::settled,
                     this, &NetworkAccessManager::mf_onTicketSettled);

    m_pending.append(p_ticket);
    mf_pumpRequests();

    return p_ticket;
}

void NetworkAccessManager::mf_pumpRequests()
{
    mf_refillTokens();

    while(m_inFlight < m_concurrentOperations)
    {
        const bool rateLimited = (m_tokenCapacity > 0.0);

        if(rateLimited && m_tokens < 1.0)
        {
            const int wait = mf_msUntilNextToken();
            if(wait > 0) mp_wakeTimer->start(wait);
            break;
        }

        NetworkTicket* p_ticket = mf_selectDispatchable();
        if(!p_ticket) break;

        if(mf_dispatch(p_ticket) && rateLimited) m_tokens -= 1.0;
    }
}

NetworkTicket* NetworkAccessManager::mf_selectDispatchable()
{
    for(int i = m_pending.size() - 1; i >= 0; --i)
    {
        NetworkTicket* p_t = m_pending.at(i);
        if(p_t->m_state == NetworkTicket::eState::CANCELLED)
        {
            m_pending.removeAt(i);
            p_t->mf_deliver();
            if(p_t->m_autoDelete) p_t->deleteLater();
        }
    }

    NetworkTicket* p_best = nullptr;
    for(NetworkTicket* p_t : m_pending)
    {
        const QString host = p_t->url().host();
        if(m_hostInFlight.value(host, 0) < m_maxPerHost)
        {
            if(!p_best || p_t->m_priority > p_best->m_priority) p_best = p_t;
        }
    }

    if(p_best) m_pending.removeOne(p_best);
    return p_best;
}

bool NetworkAccessManager::mf_dispatch(NetworkTicket* argp_ticket)
{
    if(argp_ticket->m_writeFile && !argp_ticket->mf_openDevice())
    {
        argp_ticket->m_settledOk      = false;
        argp_ticket->m_settledError   = "Couldn't open output device";
        argp_ticket->m_retryableError = false;

        qCCritical(NETWORK) << "Couldn't open IO device for request" << argp_ticket->m_id;

        QPointer<NetworkTicket> guard(argp_ticket);
        QMetaObject::invokeMethod(this, [this, guard]{
            if(guard) mf_onTicketSettled(guard);
        }, Qt::QueuedConnection);

        return false;
    }

    argp_ticket->mf_setState(NetworkTicket::eState::IN_FLIGHT);

    QNetworkReply* p_reply = argp_ticket->m_isPost
                                 ? mp_nam->post(argp_ticket->m_request, argp_ticket->m_data)
                                 : mp_nam->get(argp_ticket->m_request);

    const QString host = argp_ticket->url().host();
    m_hostInFlight[host] += 1;
    m_inFlightHost.insert(argp_ticket, host);
    ++m_inFlight;

    argp_ticket->mf_bind(p_reply);

    qCDebug(NETWORK) << "Dispatched" << (argp_ticket->m_isPost ? "POST" : "GET")
                     << argp_ticket->url().toString()
                     << "- ID:" << argp_ticket->m_id
                     << "- host active:" << m_hostInFlight.value(host)
                     << "- total active:" << m_inFlight;

    return true;
}

void NetworkAccessManager::mf_onTicketSettled(NetworkTicket* argp_ticket)
{
    mf_releaseSlot(argp_ticket);

    const bool cancelled = (argp_ticket->m_state == NetworkTicket::eState::CANCELLED);

    if(argp_ticket->m_settledOk || cancelled)
    {
        argp_ticket->mf_deliver();
        if(argp_ticket->m_autoDelete) argp_ticket->deleteLater();
    }
    else if(argp_ticket->m_retryableError
             && argp_ticket->m_retryCount < argp_ticket->m_maxRetries)
    {
        argp_ticket->m_retryCount++;

        const int backoff = (argp_ticket->m_retryAfterMs >= 0)
                                ? argp_ticket->m_retryAfterMs
                                : std::min(30000, 500 * (1 << (argp_ticket->m_retryCount - 1)));

        qCDebug(NETWORK) << "Retry" << argp_ticket->m_retryCount << "of"
                         << argp_ticket->m_maxRetries << "in" << backoff
                         << "ms - ID:" << argp_ticket->m_id;

        argp_ticket->mf_prepareRetry();

        QPointer<NetworkTicket> guard(argp_ticket);
        QTimer::singleShot(backoff, this, [this, guard]{
            if(!guard) return;
            m_pending.append(guard);
            mf_pumpRequests();
        });
    }
    else
    {
        argp_ticket->mf_deliver();
        if(argp_ticket->m_autoDelete) argp_ticket->deleteLater();
    }

    mf_pumpRequests();
}

void NetworkAccessManager::mf_releaseSlot(NetworkTicket* argp_ticket)
{
    auto it = m_inFlightHost.find(argp_ticket);
    if(it == m_inFlightHost.end()) return;

    const QString host = it.value();
    m_inFlightHost.erase(it);

    auto hit = m_hostInFlight.find(host);
    if(hit != m_hostInFlight.end() && --(hit.value()) <= 0) m_hostInFlight.erase(hit);

    if(m_inFlight > 0) --m_inFlight;
}

//---------------------------------------------------------------------------
// Token Bucket
//---------------------------------------------------------------------------
void NetworkAccessManager::mf_refillTokens()
{
    if(m_tokenCapacity <= 0.0) return;

    const auto now  = std::chrono::steady_clock::now();
    const double dt = std::chrono::duration<double>(now - m_lastRefill).count();
    m_lastRefill    = now;

    m_tokens = std::min(m_tokenCapacity, m_tokens + dt * m_refillPerSec);
}

int NetworkAccessManager::mf_msUntilNextToken() const
{
    if(m_refillPerSec <= 0.0) return 0;

    const double need = 1.0 - m_tokens;
    if(need <= 0.0) return 0;

    return static_cast<int>(std::ceil(need / m_refillPerSec * 1000.0));
}
