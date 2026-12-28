//---------------------------------------------------------------------------
// Filename: UpnpHandler.h
// Author: Charles Bassani
// Description: Queues UPnP port mapping requests and runs them off the UI
//              thread
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QQueue>
#include <QThread>

class UpnpHandler : public QObject
{
    Q_OBJECT

public:
    explicit UpnpHandler(QObject* argp_parent = nullptr);
    ~UpnpHandler() override;

    void addPortMapping(const QString& arg_requestId,
                        quint16 arg_port,
                        const QString& arg_description);
    void removePortMapping(const QString& arg_requestId, quint16 arg_port);

signals:
    void portMappingAdded(const QString& arg_requestId,
                          const QString& arg_externalAddress,
                          quint16 arg_port);
    void portMappingRemoved(const QString& arg_requestId, quint16 arg_port);
    void operationFailed(const QString& arg_requestId, const QString& arg_reason);

private:
    enum class Operation { Add, Remove };
    struct Request
    {
        QString id;
        quint16 port = 0;
        QString description;
        Operation operation = Operation::Add;
    };

    //Discovery and SOAP calls block for seconds, so one request runs at a time
    void mf_startNext();

    QQueue<Request> m_requests;
    QPointer<QThread> mp_worker;
};
