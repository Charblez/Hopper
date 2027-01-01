//---------------------------------------------------------------------------
// Filename: NetworkTicket.h
// Author: Charles Bassani
// Description: Ticket for a network request
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QIODevice>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QPointer>
#include <QUrl>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class NetworkAccessManager;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NetworkTicket : public QObject
{
    Q_OBJECT

public:
    enum class eState
    {
        PENDING,
        IN_FLIGHT,
        SUCCEEDED,
        FAILED,
        CANCELLED
    };
    Q_ENUM(eState)

    enum ePriority
    {
        LOW = 0,
        NORMAL = 10,
        HIGH = 20,
        CRITICAL = 30
    };
    Q_ENUM(ePriority)

    static constexpr qint64 DEFAULT_MAX_IN_MEMORY_BYTES = 16 * 1024 * 1024;
    static constexpr qint64 DEFAULT_MAX_STREAM_BYTES = 512 * 1024 * 1024;

    quint64 id() const;
    eState state() const;
    int priority() const;
    QUrl url() const;
    bool isPost() const;
    int retryCount() const;
    int maxRetries() const;
    bool autoDelete() const;
    int httpStatus() const;
    int retryAfterMs() const;
    qint64 maxResponseBytes() const;

    void setMaxRetries(int arg_count);
    void setAutoDelete(bool arg_on);
    void setMaxResponseBytes(qint64 arg_bytes);

private:
    explicit NetworkTicket(QObject* argp_parent = nullptr);

    void mf_setState(eState arg_state);
    bool mf_openDevice();
    void mf_bind(QNetworkReply* argp_reply);
    void mf_onMetaDataChanged();
    void mf_onReadyRead();
    void mf_abortForSizeLimit();
    void mf_finishSizeLimitFailure();
    bool mf_tryHandleRedirect();
    void mf_writeToDevice(const QByteArray& arg_data);
    void mf_closeDevice();
    void mf_onFinished();
    void mf_deliver();
    void mf_prepareRetry();
    bool mf_isRetryable() const;

    friend class NetworkAccessManager;

    quint64 m_id = 0;
    QNetworkRequest m_request;
    bool m_isPost = false;
    QByteArray m_data;
    QIODevice* mp_device = nullptr;
    bool m_writeFile = false;
    int m_priority = ePriority::NORMAL;

    int m_maxRetries = 0;
    int m_retryCount = 0;
    int m_redirectCount = 0;
    qint64 m_maxResponseBytes = DEFAULT_MAX_IN_MEMORY_BYTES;
    qint64 m_bytesReceived = 0;
    bool m_sizeExceeded = false;

    eState m_state = eState::PENDING;
    QPointer<QNetworkReply> mp_reply;
    QByteArray m_buffer;
    QPointer<NetworkAccessManager> mp_manager;
    bool m_autoDelete = true;

    bool m_settledOk = false;
    QByteArray m_settledData;
    QString m_settledError;
    QString m_writeError;
    bool m_retryableError = false;
    int m_httpStatus = 0;
    int m_retryAfterMs = -1;

public slots:
    void cancel();

signals:
    void done(const QByteArray& arg_data);
    void written();
    void failed(const QString& arg_error);
    void cancelled();
    void progress(qint64 arg_received, qint64 arg_total);
    void stateChanged(NetworkTicket::eState arg_state);

    void settled(NetworkTicket* argp_self);
};
