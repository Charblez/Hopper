//---------------------------------------------------------------------------
// Filename: CommandDataManager.h
// Author: Charles Bassani
// Description: Generates, caches and asynchronously loads compact command
//              data per mc version (keeping at most 1 version resident)
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QThread>
#include <atomic>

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
    // Constants
    //-----------------------------------------------------------------------
    static constexpr int MAX_RESIDENT_VERSIONS = 1;

    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum class eState
    {
        NONE = 0,
        LOADING,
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
    //Loads cached data asynchronously for the server's version, generating it if needed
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
    ~CommandDataManager() override;

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_startLoadCache(const QString& arg_version, const QString& arg_serverJar,
                           const QString& arg_javaBinary, bool arg_isVanilla,
                           bool arg_fallbackToGenerate);
    void mf_insertTree(const QString& arg_version, CommandTree&& arg_tree);
    void mf_generate(const QString& arg_version, const QString& arg_jarPath, const QString& arg_javaBinary);
    void mf_downloadVanillaThenGenerate(const QString& arg_version, const QString& arg_javaBinary);
    void mf_setState(const QString& arg_version, eState arg_state);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QHash<QString, CommandTree> m_trees;
    QStringList m_loadOrder;
    QHash<QString, eState> m_states;
    QList<QPointer<QThread>> m_loadThreads;
    std::atomic_bool m_shuttingDown{false};

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void stateChanged(const QString& arg_version);
};
