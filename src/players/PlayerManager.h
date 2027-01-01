//---------------------------------------------------------------------------
// Filename: PlayerManager.h
// Author: Charles Bassani
// Description: Lists the players of the open server and changes their
//              roles, through the console while it runs and in its files
//              while it is stopped
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QFileSystemWatcher>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantMap>
#include <atomic>
#include <memory>

#include "src/players/PlayerListModel.h"
#include "src/players/PlayerRecord.h"
#include "src/players/PlayerSkins.h"
#include "src/server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerManager : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(PlayerListModel* players READ players CONSTANT)
    Q_PROPERTY(QString selectedKey READ selectedKey WRITE setSelectedKey NOTIFY selectedKeyChanged)
    Q_PROPERTY(QVariantMap selected READ selected NOTIFY selectedChanged)
    Q_PROPERTY(bool editable READ editable NOTIFY editableChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool whitelistOn READ whitelistOn NOTIFY whitelistOnChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit PlayerManager(QObject* argp_parent = nullptr);
    ~PlayerManager();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    //All of these report through actionFinished()
    Q_INVOKABLE void setOp(const QString& arg_key, bool arg_op);
    Q_INVOKABLE void setWhitelisted(const QString& arg_key, bool arg_listed);
    Q_INVOKABLE void ban(const QString& arg_key, const QString& arg_reason);
    Q_INVOKABLE void unban(const QString& arg_key);
    Q_INVOKABLE void kick(const QString& arg_key, const QString& arg_reason);

    //Players who never joined can only be looked up by a running server
    Q_INVOKABLE void whitelistName(const QString& arg_name);
    Q_INVOKABLE void turnWhitelistOn();

    //For players that are on screen
    Q_INVOKABLE void requestSkin(const QString& arg_uuid);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    PlayerListModel* players() const;
    QString selectedKey() const;
    QVariantMap selected() const;    //Empty without a selection
    bool editable() const;
    bool busy() const;
    bool whitelistOn() const;
    QString problem() const;

    void setServer(Server* argp_server);
    void setSelectedKey(const QString& arg_key);

private:
    //-----------------------------------------------------------------------
    // Enumerations
    //-----------------------------------------------------------------------
    enum eAction
    {
        OP = 0,
        DEOP,
        WHITELIST,
        UNWHITELIST,
        BAN,
        UNBAN,
        KICK,
        WHITELIST_ON
    };

    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Action
    {
        eAction type;
        QString uuid;
        QString name;
        QString reason;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_performOn(eAction arg_type, const QString& arg_key, const QString& arg_reason = {});
    void mf_perform(const Action& arg_action);
    void mf_sendCommand(const Action& arg_action);
    bool mf_editFiles(const Action& arg_action, QString& arg_error) const;
    bool mf_isDone(const Action& arg_action) const;
    static QString mf_command(const Action& arg_action);
    static QString mf_doneText(const Action& arg_action);

    void mf_setPending(const QList<Action>& arg_pending);
    void mf_finishConfirmed();
    void mf_giveUpWaiting();

    void mf_openServer();
    qint64 mf_listFilesBytes() const;
    void mf_readFilesSync();
    void mf_readFilesAsync(bool arg_includeLastPlayed);
    void mf_refreshAfterEdit();
    void mf_cancelRead();
    void mf_applyReadResult(const PlayerRecord::Lists& arg_lists, bool arg_whitelistOn,
                            const QStringList& arg_unreadable);
    struct FileStamp
    {
        bool exists = false;
        qint64 size = -1;
        qint64 lastModifiedMs = 0;

        bool operator==(const FileStamp&) const = default;
    };

    void mf_watchFiles();
    void mf_onDirectoryChanged();
    QList<FileStamp> mf_fileStamps() const;
    void mf_rebuild();
    void mf_onChatChanged(const QString& arg_playerName);
    void mf_onOnlineChanged(const QStringList& arg_names);
    void mf_onSkinReady(const QString& arg_uuid);
    PlayerRecord mf_buildRecordForName(const QString& arg_name) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    PlayerListModel* mp_players = nullptr;
    PlayerSkins* mp_skins = nullptr;
    PlayerRecord::Lists m_lists;
    QString m_selectedKey;
    QString m_problem;
    bool m_whitelistOn = false;

    //Commands the server hasn't visibly carried out yet
    QList<Action> m_pending;
    QTimer m_confirmTimer;

    QFileSystemWatcher m_watcher;
    QList<FileStamp> m_watchedStamps;
    QTimer m_readTimer;
    QTimer m_rebuildTimer;
    quint64 m_readGeneration = 0;
    bool m_needLastPlayed = false;
    std::shared_ptr<std::atomic_bool> m_readCancel;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void selectedKeyChanged();
    void selectedChanged();
    void editableChanged();
    void busyChanged();
    void whitelistOnChanged();
    void problemChanged();
    void actionFinished(bool arg_success, const QString& arg_message);
};
