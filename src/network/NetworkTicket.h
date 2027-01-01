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
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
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

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    quint64 id() const;
    eState state() const;
    int priority() const;
    QUrl url() const;
    bool isPost() const;
    int retryCount() const;
    int maxRetries() const;
    bool autoDelete() const;

    //For receivers of done() and failed(). The status is 0 without a connection;
    //the body is what the server sent along with an error.
    int httpStatus() const;
    QByteArray errorBody() const;

    void setMaxRetries(int arg_count);
    void setAutoDelete(bool arg_on);

private:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NetworkTicket(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_setState(eState arg_state);
    bool mf_openDevice();
    void mf_bind(QNetworkReply* argp_reply);
    void mf_onReadyRead();
    void mf_writeToDevice(const QByteArray& arg_data);
    void mf_closeDevice();
    void mf_onFinished();
    void mf_deliver();
    void mf_prepareRetry();
    bool mf_isRetryable() const;

    //-----------------------------------------------------------------------
    // Forward Declarations
    //-----------------------------------------------------------------------
    friend class NetworkAccessManager;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    quint64 m_id = 0;
    QNetworkRequest m_request;
    bool m_isPost = false;
    QByteArray m_data;
    QIODevice* mp_device = nullptr;
    bool m_writeFile = false;
    int m_priority = ePriority::NORMAL;

    int m_maxRetries = 0;
    int m_retryCount = 0;

    eState m_state = eState::PENDING;
    QPointer<QNetworkReply> mp_reply;
    QByteArray m_buffer;
    QPointer<NetworkAccessManager> mp_manager;
    bool m_autoDelete = true;

    bool m_settledOk = false;
    QByteArray m_settledData;
    QString m_settledError;
    QByteArray m_errorBody;
    QString m_writeError;
    bool m_retryableError = false;
    int m_httpStatus = 0;
    int m_retryAfterMs = -1;

public slots:
    //-----------------------------------------------------------------------
    // Slots
    //-----------------------------------------------------------------------
    void cancel();

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void done(const QByteArray& arg_data);
    void written();
    void failed(const QString& arg_error);
    void cancelled();
    void progress(qint64 arg_received, qint64 arg_total);
    void stateChanged(NetworkTicket::eState arg_state);

    void settled(NetworkTicket* argp_self);
};
