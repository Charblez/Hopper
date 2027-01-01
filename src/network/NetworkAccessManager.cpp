//---------------------------------------------------------------------------
// Filename: NetworkAccessManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkAccessManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QNetworkDiskCache>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>
#include <chrono>

#include "src/core/FileSystemStager.h"
#include "src/core/Logging.h"
#include "src/core/SettingsManager.h"
#include "src/network/NetworkHttpPolicy.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
//Some APIs (PaperMC's Fill) reject requests without an identifying agent
#define HOPPER_USER_AGENT "Hopper/" HOPPER_VERSION
#define TRANSFER_TIMEOUT_MS 5000
#define MAX_PER_HOST 6u
#define DEFAULT_MAX_RETRIES 1

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    QNetworkRequest sf_request(const QString& arg_url, const NetworkAccessManager::HeaderList& arg_headers = {})
    {
        QNetworkRequest request{QUrl(arg_url)};
        request.setHeader(QNetworkRequest::UserAgentHeader, HOPPER_USER_AGENT);
        request.setTransferTimeout(std::chrono::milliseconds(TRANSFER_TIMEOUT_MS));
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        for(const auto& header : arg_headers) request.setRawHeader(header.first, header.second);
        //Never persist responses for requests carrying API keys, auth tokens, or cookies
        if(NetworkHttpPolicy::hasSensitiveHeaders(request))
        {
            request.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
            request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
        }
        return request;
    }
}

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

    if(!mp_diskCache && !QStandardPaths::isTestModeEnabled())
        setDiskCacheDirectory(FileSystemStager::directoryPath("cache") + "/http", DISK_CACHE_MAX_BYTES);
}

void NetworkAccessManager::setDiskCacheDirectory(const QString& arg_dir, qint64 arg_maxBytes)
{
    if(arg_dir.isEmpty() || arg_maxBytes <= 0)
    {
        disableDiskCache();
        return;
    }

    QDir().mkpath(arg_dir);
    auto* p_cache = new QNetworkDiskCache(mp_nam);
    p_cache->setCacheDirectory(arg_dir);
    p_cache->setMaximumCacheSize(arg_maxBytes);
    mp_nam->setCache(p_cache);
    mp_diskCache = p_cache;
}

void NetworkAccessManager::disableDiskCache()
{
    mp_nam->setCache(nullptr);
    mp_diskCache = nullptr;
}

QString NetworkAccessManager::diskCacheDirectory() const
{
    return mp_diskCache ? mp_diskCache->cacheDirectory() : QString();
}

NetworkTicket *NetworkAccessManager::fetchData(const QString &arg_url, QIODevice *argp_device, int arg_priority)
{
    return mf_makeTicket(sf_request(arg_url), false, QByteArray(), argp_device, arg_priority);
}

NetworkTicket* NetworkAccessManager::fetchDataWithHeaders(const QString& arg_url,
                                                          const HeaderList& arg_headers,
                                                          QIODevice* argp_device,
                                                          int arg_priority)
{
    return mf_makeTicket(sf_request(arg_url, arg_headers), false, QByteArray(), argp_device, arg_priority);
}

NetworkTicket* NetworkAccessManager::sendJson(const QString& arg_url,
                                              const QByteArray& arg_json,
                                              const HeaderList& arg_headers,
                                              int arg_priority)
{
    QNetworkRequest request = sf_request(arg_url, arg_headers);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/json"));
    return mf_makeTicket(request, /*isPost*/true, arg_json, nullptr, arg_priority);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
unsigned int NetworkAccessManager::concurrentOperations() const { return m_concurrentOperations; }
unsigned int NetworkAccessManager::activeOperations() const { return m_inFlight; }

void NetworkAccessManager::setConcurrentOperations(unsigned int arg_count)
{
    if(arg_count != m_concurrentOperations)
    {
        m_concurrentOperations = arg_count;
        emit concurrentOperationsChanged();
        mf_pumpRequests();
    }
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
NetworkAccessManager::NetworkAccessManager(QObject *argp_parent)
    : QObject(argp_parent)
{
    mp_nam = new QNetworkAccessManager(this);
    mp_nam->setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy);
}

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
    p_ticket->m_maxRetries = DEFAULT_MAX_RETRIES;

    if(argp_device)
    {
        p_ticket->m_writeFile = true;
        p_ticket->mp_device   = argp_device;
        p_ticket->m_maxResponseBytes = NetworkTicket::DEFAULT_MAX_STREAM_BYTES;
        p_ticket->m_request.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
        p_ticket->m_request.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    }
    else
    {
        p_ticket->m_maxResponseBytes = NetworkTicket::DEFAULT_MAX_IN_MEMORY_BYTES;
    }

    QObject::connect(p_ticket, &NetworkTicket::settled,
                     this, &NetworkAccessManager::mf_onTicketSettled);

    m_pending.append(p_ticket);
    mf_pumpRequests();

    return p_ticket;
}

void NetworkAccessManager::mf_pumpRequests()
{
    mf_settleCancelled();

    while(m_inFlight < m_concurrentOperations)
    {
        NetworkTicket* p_ticket = mf_selectDispatchable();
        if(!p_ticket) break;
        mf_dispatch(p_ticket);
    }
}

void NetworkAccessManager::mf_settleCancelled()
{
    //Receivers may start requests of their own, which changes the queue
    QList<NetworkTicket*> cancelled;
    for(qsizetype i = m_pending.size() - 1; i >= 0; --i)
    {
        if(m_pending[i]->m_state == NetworkTicket::eState::CANCELLED) cancelled.append(m_pending.takeAt(i));
    }

    for(NetworkTicket* p_ticket : std::as_const(cancelled))
    {
        p_ticket->mf_deliver();
        if(p_ticket->m_autoDelete) p_ticket->deleteLater();
    }
}

NetworkTicket* NetworkAccessManager::mf_selectDispatchable()
{
    NetworkTicket* p_best = nullptr;
    for(NetworkTicket* p_t : m_pending)
    {
        const QString host = p_t->url().host();
        if(m_hostInFlight.value(host, 0) < MAX_PER_HOST)
        {
            if(!p_best || p_t->m_priority > p_best->m_priority) p_best = p_t;
        }
    }

    if(p_best) m_pending.removeOne(p_best);
    return p_best;
}

void NetworkAccessManager::mf_dispatch(NetworkTicket* argp_ticket)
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

        return;
    }

    argp_ticket->mf_setState(NetworkTicket::eState::IN_FLIGHT);

    QNetworkReply* p_reply = argp_ticket->m_isPost
                                 ? mp_nam->post(argp_ticket->m_request, argp_ticket->m_data)
                                 : mp_nam->get(argp_ticket->m_request);

    const QString host = argp_ticket->url().host();
    m_hostInFlight[host] += 1;
    m_inFlightHost.insert(argp_ticket, host);
    ++m_inFlight;
    emit activeOperationsChanged();

    argp_ticket->mf_bind(p_reply);

    qCDebug(NETWORK) << "Dispatched" << (argp_ticket->m_isPost ? "POST" : "GET")
                     << argp_ticket->url().toString()
                     << "- ID:" << argp_ticket->m_id
                     << "- host active:" << m_hostInFlight.value(host)
                     << "- total active:" << m_inFlight;
}

void NetworkAccessManager::mf_followRedirect(NetworkTicket* argp_ticket)
{
    const QString oldHost = m_inFlightHost.value(argp_ticket);
    const QString newHost = argp_ticket->url().host();
    if(oldHost != newHost)
    {
        auto oldIt = m_hostInFlight.find(oldHost);
        if(oldIt != m_hostInFlight.end() && --(oldIt.value()) <= 0) m_hostInFlight.erase(oldIt);
        m_hostInFlight[newHost] += 1;
        m_inFlightHost.insert(argp_ticket, newHost);
    }

    //Dispatch on the next event-loop turn instead of re-entering QNetworkAccessManager
    //from inside QNetworkReply::finished().
    QPointer<NetworkTicket> guard(argp_ticket);
    QMetaObject::invokeMethod(this, [this, guard]()
    {
        if(!guard || guard->m_state == NetworkTicket::eState::CANCELLED) return;
        QNetworkReply* p_reply = guard->m_isPost
                                     ? mp_nam->post(guard->m_request, guard->m_data)
                                     : mp_nam->get(guard->m_request);
        guard->mf_bind(p_reply);
        qCDebug(NETWORK) << "Followed redirect to" << guard->url().toString()
                         << "- ID:" << guard->m_id;
    }, Qt::QueuedConnection);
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
    emit activeOperationsChanged();
}
