//---------------------------------------------------------------------------
// Filename: NetworkTicket.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkTicket.h"
//---------------------------------------------------------------------------

#include <QFileDevice>
#include <QVariant>
#include <utility>

#include "src/core/Logging.h"
#include "src/network/NetworkAccessManager.h"
#include "src/network/NetworkHttpPolicy.h"

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
quint64 NetworkTicket::id() const { return m_id; }
NetworkTicket::eState NetworkTicket::state() const { return m_state; }
int NetworkTicket::priority() const { return m_priority; }
QUrl NetworkTicket::url() const { return m_request.url(); }
bool NetworkTicket::isPost() const { return m_isPost; }
int NetworkTicket::retryCount() const { return m_retryCount; }
int NetworkTicket::maxRetries() const { return m_maxRetries; }
bool NetworkTicket::autoDelete() const { return m_autoDelete; }
int NetworkTicket::httpStatus() const { return m_httpStatus; }
int NetworkTicket::retryAfterMs() const { return m_retryAfterMs; }
qint64 NetworkTicket::maxResponseBytes() const { return m_maxResponseBytes; }

void NetworkTicket::setMaxRetries(int arg_count) { m_maxRetries = arg_count; }
void NetworkTicket::setAutoDelete(bool arg_on) { m_autoDelete = arg_on; }

void NetworkTicket::setMaxResponseBytes(qint64 arg_bytes)
{
    if(arg_bytes > 0) m_maxResponseBytes = arg_bytes;
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
NetworkTicket::NetworkTicket(QObject *argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void NetworkTicket::mf_setState(eState arg_state)
{
    if(m_state != arg_state)
    {
        m_state = arg_state;
        emit stateChanged(arg_state);
    }
}

bool NetworkTicket::mf_openDevice()
{
    if(!mp_device) return false;
    m_writeError.clear();
    if(mp_device->isOpen()) mp_device->close();
    return mp_device->open(QIODevice::WriteOnly);
}

void NetworkTicket::mf_bind(QNetworkReply *argp_reply)
{
    mp_reply = argp_reply;
    m_buffer.clear();
    m_bytesReceived = 0;
    m_sizeExceeded = false;

    QObject::connect(argp_reply, &QNetworkReply::metaDataChanged, this, &NetworkTicket::mf_onMetaDataChanged);
    QObject::connect(argp_reply, &QNetworkReply::readyRead, this, &NetworkTicket::mf_onReadyRead);
    QObject::connect(argp_reply, &QNetworkReply::downloadProgress, this, &NetworkTicket::progress);
    QObject::connect(argp_reply, &QNetworkReply::finished, this, &NetworkTicket::mf_onFinished);
}

void NetworkTicket::mf_onMetaDataChanged()
{
    if(!mp_reply || m_sizeExceeded || m_state == eState::CANCELLED) return;
    bool ok = false;
    const qint64 contentLength = mp_reply->header(QNetworkRequest::ContentLengthHeader).toLongLong(&ok);
    if(ok && contentLength > m_maxResponseBytes) mf_abortForSizeLimit();
}

void NetworkTicket::mf_onReadyRead()
{
    if(!mp_reply || m_sizeExceeded || m_state == eState::CANCELLED) return;

    const bool isRedirect = mp_reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl().isValid();
    if(mp_reply->bytesAvailable() > m_maxResponseBytes - m_bytesReceived)
    {
        mf_abortForSizeLimit();
        return;
    }

    const QByteArray chunk = mp_reply->readAll();
    if(chunk.size() > m_maxResponseBytes - m_bytesReceived)
    {
        mf_abortForSizeLimit();
        return;
    }
    m_bytesReceived += chunk.size();
    if(isRedirect) return;

    if(m_writeFile && mp_device) mf_writeToDevice(chunk);
    else m_buffer.append(chunk);
}

void NetworkTicket::mf_abortForSizeLimit()
{
    if(m_sizeExceeded) return;
    m_sizeExceeded = true;
    m_settledOk = false;
    m_retryableError = false;
    m_settledError = tr("Response exceeded the maximum allowed size (%1 bytes).").arg(m_maxResponseBytes);
    m_buffer.clear();
    m_buffer.squeeze();
    qCCritical(NETWORK).noquote() << "Aborted reply from" << url().toString()
                                  << "- Exceeded max size:" << m_maxResponseBytes << "- ID:" << m_id;
    if(mp_reply) mp_reply->abort();
}

void NetworkTicket::mf_finishSizeLimitFailure()
{
    m_sizeExceeded = true;
    m_settledOk = false;
    m_retryableError = false;
    m_settledError = tr("Response exceeded the maximum allowed size (%1 bytes).").arg(m_maxResponseBytes);
    m_buffer.clear();
    m_buffer.squeeze();
    if(m_writeFile && mp_device) mp_device->close();
    if(mp_reply)
    {
        mp_reply->deleteLater();
        mp_reply = nullptr;
    }
    emit settled(this);
}

bool NetworkTicket::mf_tryHandleRedirect()
{
    if(!mp_reply || !mp_manager || m_state == eState::CANCELLED) return false;
    if(!NetworkHttpPolicy::isRedirectStatus(m_httpStatus)) return false;

    const QUrl target = mp_reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
    if(!target.isValid()) return false;

    auto failRedirect = [this](const QString& arg_msg)
    {
        m_settledOk = false;
        m_retryableError = false;
        m_settledError = arg_msg;
        return true;
    };

    const QUrl currentUrl = mp_reply->url();
    const QUrl nextUrl = currentUrl.resolved(target);
    const QString scheme = nextUrl.scheme().toLower();
    if(!nextUrl.isValid() || (scheme != QLatin1String("http") && scheme != QLatin1String("https")))
        return failRedirect(tr("Refused redirect to unsupported URL scheme."));
    if(currentUrl.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) == 0 && scheme == QLatin1String("http"))
        return failRedirect(tr("Refused insecure redirect from HTTPS to HTTP."));
    if(m_redirectCount >= NetworkHttpPolicy::MAX_REDIRECTS)
        return failRedirect(tr("Too many redirects."));

    QNetworkRequest nextRequest = m_request;
    nextRequest.setUrl(nextUrl);
    nextRequest.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    if(!NetworkHttpPolicy::isSameOrigin(currentUrl, nextUrl))
    {
        NetworkHttpPolicy::stripSensitiveHeaders(nextRequest);
        qCDebug(NETWORK) << "Stripped sensitive headers on cross-origin redirect from"
                         << currentUrl.host() << "to" << nextUrl.host() << "- ID:" << m_id;
    }

    bool nextIsPost = m_isPost;
    QByteArray nextData = m_data;
    if(m_httpStatus == 303 || ((m_httpStatus == 301 || m_httpStatus == 302) && m_isPost))
    {
        nextIsPost = false;
        nextData.clear();
        nextRequest.setHeader(QNetworkRequest::ContentTypeHeader, QVariant());
    }

    m_request = nextRequest;
    m_isPost = nextIsPost;
    m_data = nextData;
    ++m_redirectCount;
    m_buffer.clear();
    m_bytesReceived = 0;
    m_sizeExceeded = false;

    if(m_writeFile && !mf_openDevice()) return failRedirect(tr("Couldn't open output device"));

    mp_reply->deleteLater();
    mp_reply = nullptr;
    mp_manager->mf_followRedirect(this);
    return true;
}

void NetworkTicket::mf_writeToDevice(const QByteArray& arg_data)
{
    if(!m_writeError.isEmpty() || mp_device->write(arg_data) == arg_data.size()) return;
    m_writeError = mp_device->errorString();
}

void NetworkTicket::mf_closeDevice()
{
    mp_device->close();
    //Buffered data is only flushed on close, so a full disk can surface here
    const QFileDevice* p_file = qobject_cast<QFileDevice*>(mp_device);
    if(p_file && m_writeError.isEmpty() && p_file->error() != QFileDevice::NoError) m_writeError = p_file->errorString();
}

void NetworkTicket::mf_onFinished()
{
    if(!mp_reply) return;

    m_httpStatus = mp_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    m_retryAfterMs = mp_reply->hasRawHeader("Retry-After")
                         ? NetworkHttpPolicy::parseRetryAfterMs(mp_reply->rawHeader("Retry-After"))
                         : -1;

    if(m_sizeExceeded)
    {
        mf_finishSizeLimitFailure();
        return;
    }
    const QNetworkReply::NetworkError err = mp_reply->error();
    if(m_state != eState::CANCELLED && NetworkHttpPolicy::isRedirectStatus(m_httpStatus)
       && mp_reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl().isValid())
    {
        const bool handled = mf_tryHandleRedirect();
        if(!mp_reply) return;
        if(handled)
        {
            if(m_writeFile && mp_device) mp_device->close();
            mp_reply->deleteLater();
            mp_reply = nullptr;
            emit settled(this);
            return;
        }
    }

    if(m_state == eState::CANCELLED || err == QNetworkReply::OperationCanceledError)
    {
        mf_setState(eState::CANCELLED);
        m_settledOk = false;
        m_retryableError = false;
        if(m_writeFile && mp_device) mp_device->close();
    }
    else if(err != QNetworkReply::NoError)
    {
        m_settledOk = false;
        m_settledError = mp_reply->errorString();
        m_retryableError = mf_isRetryable();
        if(m_writeFile && mp_device) mp_device->close();
        qCCritical(NETWORK) << "Network reply error from" << url().toString()
                            << "- Error:" << m_settledError
                            << "- HTTP:" << m_httpStatus << "- ID:" << m_id;
    }
    else
    {
        if(mp_reply->bytesAvailable() > m_maxResponseBytes - m_bytesReceived)
        {
            mf_finishSizeLimitFailure();
            return;
        }
        const QByteArray rest = mp_reply->readAll();
        if(rest.size() > m_maxResponseBytes - m_bytesReceived)
        {
            mf_finishSizeLimitFailure();
            return;
        }
        m_bytesReceived += rest.size();
        m_settledOk = true;

        if(m_writeFile && mp_device)
        {
            if(!rest.isEmpty()) mf_writeToDevice(rest);
            mf_closeDevice();
            const QFileDevice* p_file = qobject_cast<QFileDevice*>(mp_device);
            const QString name = p_file ? p_file->fileName() : QString();
            if(m_writeError.isEmpty())
            {
                qCDebug(NETWORK) << "Reply received from" << url().toString()
                                 << "- Written to:" << name << "- ID:" << m_id;
            }
            else
            {
                m_settledOk = false;
                m_settledError = tr("Couldn't write the download to disk: %1").arg(m_writeError);
                m_retryableError = false;
                qCCritical(NETWORK) << "Couldn't write reply from" << url().toString()
                                    << "- To:" << name << "- Error:" << m_writeError << "- ID:" << m_id;
            }
        }
        else
        {
            m_buffer.append(rest);
            m_settledData = std::move(m_buffer);
            m_buffer.clear();
            m_buffer.squeeze();
            qCDebug(NETWORK) << "Reply received from" << url().toString() << "- ID:" << m_id;
        }
    }

    mp_reply->deleteLater();
    mp_reply = nullptr;
    emit settled(this);
}

void NetworkTicket::mf_deliver()
{
    if(m_state == eState::CANCELLED)
    {
        emit cancelled();
        return;
    }

    if(m_settledOk)
    {
        mf_setState(eState::SUCCEEDED);
        if(m_writeFile) emit written();
        else
        {
            const QByteArray data = std::move(m_settledData);
            m_settledData.clear();
            m_settledData.squeeze();
            emit done(data);
        }
    }
    else
    {
        mf_setState(eState::FAILED);
        emit failed(m_settledError);
    }
}

void NetworkTicket::mf_prepareRetry()
{
    m_buffer.clear();
    m_buffer.squeeze();
    m_settledData.clear();
    m_settledData.squeeze();
    m_settledError.clear();
    m_bytesReceived  = 0;
    m_sizeExceeded   = false;
    m_settledOk      = false;
    m_retryableError = false;
    m_httpStatus     = 0;
    m_retryAfterMs   = -1;
    mf_setState(eState::PENDING);
}

bool NetworkTicket::mf_isRetryable() const
{
    switch(m_httpStatus)
    {
        case 429: case 500: case 502: case 503: case 504: return true;
        default: break;
    }
    if(m_httpStatus >= 400 && m_httpStatus < 600) return false;

    switch(mp_reply ? mp_reply->error() : QNetworkReply::NoError)
    {
        case QNetworkReply::TimeoutError:
        case QNetworkReply::TemporaryNetworkFailureError:
        case QNetworkReply::ConnectionRefusedError:
        case QNetworkReply::RemoteHostClosedError:
        case QNetworkReply::ProxyConnectionRefusedError:
        case QNetworkReply::ProxyTimeoutError:
        case QNetworkReply::UnknownNetworkError:
            return true;
        default:
            return false;
    }
}

//---------------------------------------------------------------------------
// Public Slots
//---------------------------------------------------------------------------
void NetworkTicket::cancel()
{
    if(m_state == eState::SUCCEEDED || m_state == eState::FAILED || m_state == eState::CANCELLED) return;

    if(m_state == eState::IN_FLIGHT && mp_reply)
    {
        mf_setState(eState::CANCELLED);
        mp_reply->abort();
    }
    else
    {
        mf_setState(eState::CANCELLED);
        if(mp_manager) mp_manager->mf_pumpRequests();
    }
}
