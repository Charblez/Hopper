//---------------------------------------------------------------------------
// Filename: UpnpHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "UpnpHandler.h"
//---------------------------------------------------------------------------

#include <QMutex>
#include <QMutexLocker>

#include "src/core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SHUTDOWN_WAIT_MS 250

//---------------------------------------------------------------------------
// Internal Types
//---------------------------------------------------------------------------
struct UpnpHandler::SharedState
{
    QMutex mutex;
    UpnpHandler* owner = nullptr;
    std::atomic_bool cancelled{false};
};

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
UpnpHandler::UpnpHandler(QObject* argp_parent)
    : QObject(argp_parent)
    , m_state(std::make_shared<SharedState>())
{
    m_state->owner = this;
}

UpnpHandler::~UpnpHandler()
{
    m_requests.clear();
    m_state->cancelled.store(true);
    {
        QMutexLocker lock(&m_state->mutex);
        m_state->owner = nullptr;
    }

    if(mp_worker)
    {
        QThread* p_worker = mp_worker.data();
        mp_worker = nullptr;
        p_worker->disconnect(this);

        //Cooperative cancellation lets normal workers stop well under 250ms.
        //If an OS socket call is still stuck, detach cleanup safely instead of
        //blocking the UI thread indefinitely.
        if(p_worker->wait(SHUTDOWN_WAIT_MS))
        {
            delete p_worker;
        }
        else
        {
            qCWarning(NETWORK) << "UPnP worker did not stop within" << SHUTDOWN_WAIT_MS
                               << "ms on shutdown; detaching cleanup";
            QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
        }
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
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

void UpnpHandler::setTaskRunnerForTesting(TaskRunner arg_runner)
{
    m_taskRunner = std::move(arg_runner);
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void UpnpHandler::mf_startNext()
{
    if(mp_worker || m_requests.isEmpty()) return;

    const Request request = m_requests.dequeue();
    const std::shared_ptr<SharedState> state = m_state;
    const TaskRunner runner = m_taskRunner;

    QThread* p_worker = QThread::create([state, request, runner]() {
        const bool isAdd = request.operation == Operation::Add;
        UpnpResult result;
        if(runner)
        {
            result = runner(isAdd, request.port, request.description, &state->cancelled);
        }
        else
        {
            result = isAdd
                ? UpnpPortMapper::addMapping(request.port, request.description, &state->cancelled)
                : UpnpPortMapper::removeMapping(request.port, &state->cancelled);
        }

        if(state->cancelled.load()) return;

        QMutexLocker lock(&state->mutex);
        if(!state->owner || state->cancelled.load()) return;
        UpnpHandler* p_owner = state->owner;
        QMetaObject::invokeMethod(p_owner, [state, p_owner, request, result]() {
            if(state->cancelled.load()) return;
            qCDebug(NETWORK) << "UPnP" << (request.operation == Operation::Add ? "add" : "remove")
                             << request.port << result.ok << result.details;
            if(!result.ok) emit p_owner->operationFailed(request.id, result.summary);
            else if(request.operation == Operation::Add)
                emit p_owner->portMappingAdded(request.id, result.externalAddress, request.port);
            else emit p_owner->portMappingRemoved(request.id, request.port);
        }, Qt::QueuedConnection);
    });

    mp_worker = p_worker;
    connect(p_worker, &QThread::finished, this, [this, p_worker]() {
        p_worker->deleteLater();
        if(mp_worker == p_worker) mp_worker = nullptr;
        mf_startNext();
    });
    p_worker->setObjectName("UPnP");
    p_worker->start();
}
