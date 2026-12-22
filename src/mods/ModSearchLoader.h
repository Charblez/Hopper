//---------------------------------------------------------------------------
// Filename: ModSearchLoader.h
// Author: Charles Bassani
// Description: Loads pages of mod browser search results, one request at a time
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QString>

#include "ModBrowserReplies.h"
#include "../network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
struct ModSearchQuery;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModSearchLoader : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModSearchLoader(QObject* argp_parent = nullptr);
    ~ModSearchLoader() override;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Replaces any request still running; answered through pageReady
    void fetch(const ModSearchQuery& arg_query, const QString& arg_source);
    void cancel();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    bool loading() const;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_setLoading(bool arg_loading);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<NetworkTicket> mp_ticket;
    bool m_loading = false;
    int m_generation = 0;       //Replies to an older request are dropped

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void loadingChanged();
    void pageReady(const ModSearchPage& arg_page, int arg_offset);
    void errorOccurred(const QString& arg_message);
};
