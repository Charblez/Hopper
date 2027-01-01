//---------------------------------------------------------------------------
// Filename: NetworkTicket.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkTicket.h"
//---------------------------------------------------------------------------

#include <QFileDevice>
#include <algorithm>
#include <climits>

#include "src/core/Logging.h"
#include "src/network/NetworkAccessManager.h"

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
QByteArray NetworkTicket::errorBody() const { return m_errorBody; }

void NetworkTicket::setMaxRetries(int arg_count)
{
    m_maxRetries = arg_count;
}

void NetworkTicket::setAutoDelete(bool arg_on)
{
    m_autoDelete = arg_on;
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

    QObject::connect(argp_reply, &QNetworkReply::readyRead,
                     this, &NetworkTicket::mf_onReadyRead);

    QObject::connect(argp_reply, &QNetworkReply::downloadProgress,
                     this, &NetworkTicket::progress);

    QObject::connect(argp_reply, &QNetworkReply::finished,
                     this, &NetworkTicket::mf_onFinished);
}

void NetworkTicket::mf_onReadyRead()
{
    if(!mp_reply) return;

    if(m_writeFile && mp_device) mf_writeToDevice(mp_reply->readAll());
    else m_buffer.append(mp_reply->readAll());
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
    m_retryAfterMs = -1;

    if(mp_reply->hasRawHeader("Retry-After"))
    {
        bool ok = false;
        const int secs = mp_reply->rawHeader("Retry-After").toInt(&ok);
        if(ok) m_retryAfterMs = int(std::min<qint64>(qint64(secs) * 1000, INT_MAX));
    }

    const QNetworkReply::NetworkError err = mp_reply->error();

    if(m_state == eState::CANCELLED)
    {
        m_settledOk = false;
        m_retryableError = false;
        if(m_writeFile && mp_device) mp_device->close();
    }
    else if(err != QNetworkReply::NoError)
    {
        m_settledOk = false;
        //Qt also calls it cancelled when the transfer timeout runs out
        m_settledError = err == QNetworkReply::OperationCanceledError ? tr("the server stopped answering")
                                                                      : mp_reply->errorString();
        m_retryableError = mf_isRetryable();
        if(m_writeFile && mp_device) mp_device->close();
        else m_errorBody = m_buffer + mp_reply->readAll();

        qCCritical(NETWORK) << "Network reply error from" << url().toString()
                            << "- Error:" << m_settledError
                            << "- HTTP:" << m_httpStatus
                            << "- ID:" << m_id;
    }
    else
    {
        const QByteArray rest = mp_reply->readAll();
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
            m_settledData = m_buffer;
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
        else emit done(m_settledData);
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
    m_settledData.clear();
    m_settledError.clear();
    m_errorBody.clear();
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
        case 429:
        case 500:
        case 502:
        case 503:
        case 504:
            return true;
        default:
            break;
    }

    if(m_httpStatus >= 400 && m_httpStatus < 600) return false;

    switch(mp_reply ? mp_reply->error() : QNetworkReply::NoError)
    {
        case QNetworkReply::OperationCanceledError:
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
