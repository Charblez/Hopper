//---------------------------------------------------------------------------
// Filename: NeworkBatch.h
// Author: Charles Bassani
// Description: Aggregates a set of tickets and emits finished once the last
//              one settles
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QList>

#include "src/network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NetworkBatch : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
public:
    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    int total() const;
    int completed() const;
    int succeeded() const;
    int failed() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit NetworkBatch(const QList<NetworkTicket*> &arg_tickets, QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onChildOk();
    void mf_onChildFail();
    void mf_tally();

    //-----------------------------------------------------------------------
    // Forward Declarations
    //-----------------------------------------------------------------------
    friend class NetworkAccessManager;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    int m_total = 0;
    int m_succeeded = 0;
    int m_failed = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void progress(int arg_completed, int arg_total);
    void finished(int arg_succeeded, int arg_failed);
};

