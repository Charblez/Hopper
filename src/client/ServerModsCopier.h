//---------------------------------------------------------------------------
// Filename: ServerModsCopier.h
// Author: Charles Bassani
// Description: Copies a server's mods into a client one file at a time, so
//              the app stays responsive
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QObject>
#include <QStringList>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerModsCopier : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerModsCopier(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Skips mods that say they only work on a server. Ends with finished or
    //failed, unless cancelled.
    void start(const QDir& arg_serverMods, const QDir& arg_clientMods);
    void cancel();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_next();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QDir m_source;
    QDir m_target;
    QStringList m_files;
    qsizetype m_index = 0;
    int m_run = 0;      //Tells a cancelled run's next step apart

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void progress(qint64 arg_done, qint64 arg_total);
    void finished();
    void failed(const QString& arg_reason);
};
