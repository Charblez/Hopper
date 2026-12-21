//---------------------------------------------------------------------------
// Filename: UpnpHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpHandler.h"
//---------------------------------------------------------------------------

#include "src/core/Logging.h"
#include "src/network/UpnpPortMapper.h"

UpnpHandler::UpnpHandler(QObject* argp_parent)
    : QObject(argp_parent) {}

UpnpHandler::~UpnpHandler()
{
    //Results are posted back to this object, so the worker can't outlive it
    m_requests.clear();
    if(mp_worker)
    {
        mp_worker->wait();
        delete mp_worker;
    }
}

void UpnpHandler::addPortMapping(const QString& arg_requestId,
                                 quint16 arg_port,
                                 const QString& arg_description)
{
    m_requests.enqueue({arg_requestId, arg_port, arg_description, Operation::Add});
    mf_startNext();
}

void UpnpHandler::removePortMapping(const QString& arg_requestId, quint16 arg_port)
{
    m_requests.enqueue({arg_requestId, arg_port, {}, Operation::Remove});
    mf_startNext();
}

void UpnpHandler::mf_startNext()
{
    if(mp_worker || m_requests.isEmpty()) return;

    const Request request = m_requests.dequeue();
    mp_worker = QThread::create([this, request]() {
        const UpnpResult result = request.operation == Operation::Add
            ? UpnpPortMapper::addMapping(request.port, request.description)
            : UpnpPortMapper::removeMapping(request.port);

        QMetaObject::invokeMethod(this, [this, request, result]() {
            qCDebug(NETWORK) << "UPnP" << (request.operation == Operation::Add ? "add" : "remove")
                             << request.port << result.ok << result.details;
            if(!result.ok) emit operationFailed(request.id, result.summary);
            else if(request.operation == Operation::Add)
                emit portMappingAdded(request.id, result.externalAddress, request.port);
            else emit portMappingRemoved(request.id, request.port);
        }, Qt::QueuedConnection);
    });

    connect(mp_worker, &QThread::finished, this, [this]() {
        mp_worker->deleteLater();
        mp_worker = nullptr;
        mf_startNext();
    });
    mp_worker->setObjectName("UPnP");
    mp_worker->start();
}
