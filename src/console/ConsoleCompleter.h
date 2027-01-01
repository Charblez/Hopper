//---------------------------------------------------------------------------
// Filename: ConsoleCompleter.h
// Author: Charles Bassani
// Description: Suggests console commands, parameters, connected & known
//              offline players, and live parameter hints for one server
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <array>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class CommandTree;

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
    Q_PROPERTY(QStringList offlinePlayers READ offlinePlayers NOTIFY offlinePlayersChanged)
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
    Q_INVOKABLE QVariantList suggestItems(const QString& arg_input) const;
    Q_INVOKABLE QVariantMap parameterHint(const QString& arg_input) const;
    Q_INVOKABLE QString complete(const QString& arg_input,
                                 const QString& arg_completion,
                                 bool arg_appendSpace = true) const;
    Q_INVOKABLE QString ghostSuffix(const QString& arg_input, const QString& arg_suggestion) const;
    Q_INVOKABLE void refreshKnownPlayers();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    QStringList onlinePlayers() const;
    QStringList offlinePlayers() const;
    bool ready() const;
    bool generating() const;

    void setServer(Server* argp_server);
    void setOnlinePlayers(const QStringList& arg_players);

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct FileStamp
    {
        bool exists = false;
        qint64 size = -1;
        qint64 mtimeMs = -1;
        bool operator==(const FileStamp& arg_other) const = default;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QString mf_version() const;

    //Generated tree for the server's version, or the built-in one until ready
    const CommandTree& mf_tree() const;
    void mf_syncOnlinePlayers();
    void mf_reloadKnownPlayers(bool arg_force = false);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    QStringList m_onlinePlayers;
    QStringList m_offlinePlayers;
    QString m_cachedDir;
    std::array<FileStamp, 4> m_cachedStamps{};
    bool m_cacheValid = false;
    bool m_manualOnlineOverride = false;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void onlinePlayersChanged();
    void offlinePlayersChanged();
    void stateChanged();
};
