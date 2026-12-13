//---------------------------------------------------------------------------
// Filename: CommandDataManager.h
// Author: Charles Bassani
// Description: Generates, caches and loads command data per mc version
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QObject>
#include <QStringList>

#include "../console/CommandTree.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Server;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class CommandDataManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum class eState
    {
        NONE = 0,
        GENERATING,
        READY,
        FAILED
    };

    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    CommandDataManager(const CommandDataManager&) = delete;
    CommandDataManager(CommandDataManager&&) = delete;
    CommandDataManager& operator=(const CommandDataManager&) = delete;
    CommandDataManager& operator=(CommandDataManager&&) = delete;
    static CommandDataManager& instance();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Loads cached data for the server's version, generating it if needed
    void ensure(const Server& arg_server);

    eState state(const QString& arg_version) const;

    //Null until the version is ready
    const CommandTree* tree(const QString& arg_version) const;

    //Where generated reports for a version are kept
    static QString cacheDir(const QString& arg_version);

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit CommandDataManager(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    bool mf_loadCache(const QString& arg_version);
    void mf_generate(const QString& arg_version, const QString& arg_jarPath, const QString& arg_javaBinary);
    void mf_downloadVanillaThenGenerate(const QString& arg_version, const QString& arg_javaBinary);
    void mf_setState(const QString& arg_version, eState arg_state);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QHash<QString, CommandTree> m_trees;
    QStringList m_loadOrder;
    QHash<QString, eState> m_states;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void stateChanged(const QString& arg_version);
};
