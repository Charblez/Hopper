//---------------------------------------------------------------------------
// Filename: NetworkBatch.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "NetworkBatch.h"
//---------------------------------------------------------------------------

#include "src/network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
int NetworkBatch::total() const { return m_total; };
int NetworkBatch::completed() const { return m_succeeded + m_failed; };
int NetworkBatch::succeeded() const { return m_succeeded; };
int NetworkBatch::failed() const { return m_failed; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
NetworkBatch::NetworkBatch(const QList<NetworkTicket *> &arg_tickets, QObject *argp_parent)
{
    m_total = arg_tickets.size();

    if(m_total == 0)
    {
        QMetaObject::invokeMethod(this, [this]{
            emit finished(0, 0);
            deleteLater();
        }, Qt::QueuedConnection);
        return;
    }

    for(NetworkTicket* p_ticket : arg_tickets)
    {
        if(!p_ticket)
        {
            QMetaObject::invokeMethod(this, &NetworkBatch::mf_onChildFail, Qt::QueuedConnection);
            continue;
        }

        QObject::connect(p_ticket, &NetworkTicket::done,
                         this, [this](const QByteArray&){ mf_onChildOk(); });
        QObject::connect(p_ticket, &NetworkTicket::written,
                         this, &NetworkBatch::mf_onChildOk);
        QObject::connect(p_ticket, &NetworkTicket::failed,
                         this, [this](const QString&){ mf_onChildFail(); });
        QObject::connect(p_ticket, &NetworkTicket::cancelled,
                         this, &NetworkBatch::mf_onChildFail);

        const NetworkTicket::eState state = p_ticket->state();
        if(state == NetworkTicket::eState::SUCCEEDED)
        {
            QMetaObject::invokeMethod(this, &NetworkBatch::mf_onChildOk, Qt::QueuedConnection);
        }
        else if(state == NetworkTicket::eState::FAILED || state == NetworkTicket::eState::CANCELLED)
        {
            QMetaObject::invokeMethod(this, &NetworkBatch::mf_onChildFail, Qt::QueuedConnection);
        }
    }
};

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void NetworkBatch::mf_onChildOk()
{
    ++m_succeeded;
    mf_tally();
}

void NetworkBatch::mf_onChildFail()
{
    ++m_failed;
    mf_tally();
}

void NetworkBatch::mf_tally()
{
    emit progress(completed(), m_total);

    if(completed() >= m_total)
    {
        emit finished(m_succeeded, m_failed);
        deleteLater();
    }
}