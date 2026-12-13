//---------------------------------------------------------------------------
// Filename: ConsoleCompleter.h
// Author: Charles Bassani
// Description: Suggests console commands for one server, using generated
//              command data when available
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QStringList>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ConsoleCompleter : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(QStringList onlinePlayers READ onlinePlayers WRITE setOnlinePlayers NOTIFY onlinePlayersChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY stateChanged)
    Q_PROPERTY(bool generating READ generating NOTIFY stateChanged)

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ConsoleCompleter(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE QStringList suggestions(const QString& arg_input) const;
    Q_INVOKABLE QString complete(const QString& arg_input, const QString& arg_completion) const;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    QStringList onlinePlayers() const;
    bool ready() const;
    bool generating() const;

    void setServer(Server* argp_server);
    void setOnlinePlayers(const QStringList& arg_players);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QString mf_version() const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    QStringList m_onlinePlayers;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void onlinePlayersChanged();
    void stateChanged();
};
