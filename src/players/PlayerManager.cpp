//---------------------------------------------------------------------------
// Filename: PlayerManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerManager.h"
//---------------------------------------------------------------------------

#include <QDateTime>
#include <QFileInfo>
#include <QSet>
#include <QThread>
#include <utility>

#include "src/core/Logging.h"
#include "src/players/PlayerActivity.h"
#include "src/players/PlayerIdentity.h"
#include "src/properties/ServerPropertiesFile.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define READ_DELAY_MS 150
#define REBUILD_DELAY_MS 100
#define SYNC_READ_MAX_BYTES (256 * 1024)

//---------------------------------------------------------------------------
// Internal Structs
//---------------------------------------------------------------------------
namespace
{
    struct ReadResult
    {
        PlayerRecord::Lists lists;
        bool whitelistOn = false;
        QStringList unreadable;
        QStringList errors;
        bool cancelled = false;
    };

    bool sf_readLists(const QDir& arg_dir, PlayerRecord::Lists& arg_lists,
                      bool arg_includeLastPlayed, bool& arg_whitelistOn,
                      QStringList& arg_unreadable, QStringList& arg_errors,
                      std::atomic_bool* argp_cancel = nullptr)
    {
        if(argp_cancel && argp_cancel->load(std::memory_order_relaxed)) return false;

        if(arg_includeLastPlayed) arg_lists.lastPlayed = PlayerListFile::lastPlayed(arg_dir);
        const auto read = [&](PlayerListFile::eKind arg_kind, QList<PlayerListFile::Entry>& arg_entries)
        {
            if(argp_cancel && argp_cancel->load(std::memory_order_relaxed)) return false;
            QString error;
            if(PlayerListFile::read(arg_dir, arg_kind, arg_entries, &error)) return true;
            arg_unreadable.append(PlayerListFile::fileName(arg_kind));
            arg_errors.append(error);
            return true;
        };
        if(!read(PlayerListFile::NAME_CACHE, arg_lists.cached)) return false;
        if(!read(PlayerListFile::OPS, arg_lists.ops)) return false;
        if(!read(PlayerListFile::WHITELIST, arg_lists.whitelisted)) return false;
        if(!read(PlayerListFile::BANS, arg_lists.banned)) return false;
        if(argp_cancel && argp_cancel->load(std::memory_order_relaxed)) return false;

        arg_whitelistOn = ServerPropertiesFile::value(arg_dir.filePath("server.properties"), "white-list") == "true";
        return true;
    }

    bool sf_hasPlayerDataDir(const QDir& arg_dir)
    {
        const QDir world(arg_dir.filePath(ServerPropertiesFile::value(
            arg_dir.filePath("server.properties"), "level-name", "world")));
        return world.exists("playerdata") || world.exists("players/data");
    }
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayerManager::PlayerManager(QObject* argp_parent)
    : QObject(argp_parent), mp_players(new PlayerListModel(this)), mp_skins(&PlayerSkins::shared())
{
    //One change often touches several files, and a server may still be writing
    m_readTimer.setSingleShot(true);
    m_readTimer.setInterval(READ_DELAY_MS);
    QObject::connect(&m_readTimer, &QTimer::timeout, this, [this]() { mf_readFilesAsync(m_needLastPlayed); });
    QObject::connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_readTimer, qOverload<>(&QTimer::start));
    QObject::connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &PlayerManager::mf_onDirectoryChanged);

    m_rebuildTimer.setSingleShot(true);
    m_rebuildTimer.setInterval(REBUILD_DELAY_MS);
    QObject::connect(&m_rebuildTimer, &QTimer::timeout, this, &PlayerManager::mf_rebuild);

    m_confirmTimer.setSingleShot(true);
    QObject::connect(&m_confirmTimer, &QTimer::timeout, this, &PlayerManager::mf_giveUpWaiting);
    QObject::connect(mp_skins, &PlayerSkins::ready, this, &PlayerManager::mf_onSkinReady);
}

PlayerManager::~PlayerManager()
{
    m_readTimer.stop();
    m_rebuildTimer.stop();
    m_confirmTimer.stop();
    mf_cancelRead();
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void PlayerManager::requestSkin(const QString& arg_uuid)
{
    //A cached skin updates the model at once, which must wait until the view
    //that asks has finished building its row. Context is `this` so a destroyed
    //PlayerManager cancels the queued call against the shared skin cache.
    QMetaObject::invokeMethod(this, [this, arg_uuid]() { mp_skins->request(arg_uuid); }, Qt::QueuedConnection);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* PlayerManager::server() const { return mp_server; }
PlayerListModel* PlayerManager::players() const { return mp_players; }
QString PlayerManager::selectedKey() const { return m_selectedKey; }
bool PlayerManager::busy() const { return !m_pending.isEmpty(); }
bool PlayerManager::whitelistOn() const { return m_whitelistOn; }
QString PlayerManager::problem() const { return m_problem; }

bool PlayerManager::editable() const
{
    //The files belong to the server from launch until it has fully stopped
    if(!mp_server) return false;
    const Server::eServerStatus status = mp_server->status();
    return status == Server::RUNNING || status == Server::STOPPED || status == Server::CRASHED;
}

QVariantMap PlayerManager::selected() const
{
    const PlayerRecord* p_player = mp_players->find(m_selectedKey);
    if(!p_player || !mp_server) return {};

    QVariantList chat;
    const QList<PlayerActivity::ChatLine> lines = mp_server->playerActivity()->chatOf(p_player->name);
    for(const PlayerActivity::ChatLine& line : lines)
        chat.append(QVariantMap{{"time", line.time}, {"text", line.text}});

    return {{"key", p_player->key()},
            {"uuid", PlayerIdentity::dashedUuid(p_player->uuid)},
            {"name", p_player->name},
            {"online", p_player->online},
            {"op", p_player->op},
            {"whitelisted", p_player->whitelisted},
            {"banned", p_player->banned},
            {"banReason", p_player->banReason},
            {"firstSeen", p_player->firstSeen},
            {"lastSeen", p_player->lastSeen},
            {"sessionStart", p_player->sessionStart},
            {"playSeconds", p_player->playSeconds},
            {"skin", p_player->skin},
            {"slimSkin", p_player->slimSkin},
            {"chat", chat}};
}

void PlayerManager::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    mf_cancelRead();
    m_readTimer.stop();
    m_rebuildTimer.stop();
    if(mp_server)
    {
        mp_server->disconnect(this);
        mp_server->playerActivity()->disconnect(this);
    }
    mp_server = argp_server;
    mf_setPending({});
    if(mp_server)
    {
        PlayerActivity* p_activity = mp_server->playerActivity();
        QObject::connect(mp_server, &Server::statusChanged, this, &PlayerManager::editableChanged);
        QObject::connect(mp_server, &Server::serverDirChanged, this, &PlayerManager::mf_openServer);
        QObject::connect(p_activity, &PlayerActivity::changed, this, [this]() { m_rebuildTimer.start(); });
        QObject::connect(p_activity, &PlayerActivity::chatChanged, this, &PlayerManager::mf_onChatChanged);
        QObject::connect(p_activity, &PlayerActivity::onlineChanged, this, &PlayerManager::mf_onOnlineChanged);
    }

    emit serverChanged();
    emit editableChanged();
    setSelectedKey({});
    mf_openServer();
}

void PlayerManager::setSelectedKey(const QString& arg_key)
{
    if(arg_key == m_selectedKey) return;
    m_selectedKey = arg_key;
    emit selectedKeyChanged();
    emit selectedChanged();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void PlayerManager::mf_openServer()
{
    mf_cancelRead();
    m_readTimer.stop();
    m_rebuildTimer.stop();
    m_lists = {};
    if(!mp_server)
    {
        mf_watchFiles();
        mf_rebuild();
        return;
    }

    //Keep small servers immediate while loading large JSON lists and playerdata/ off the UI thread
    m_needLastPlayed = sf_hasPlayerDataDir(mp_server->serverDir());
    if(mf_listFilesBytes() > SYNC_READ_MAX_BYTES)
    {
        m_needLastPlayed = true;
        mp_players->setPlayers({});
        mf_watchFiles();
        mf_readFilesAsync(true);
        return;
    }

    mf_readFilesSync();
    if(m_needLastPlayed) mf_readFilesAsync(true);
}

qint64 PlayerManager::mf_listFilesBytes() const
{
    if(!mp_server) return 0;
    const QDir dir = mp_server->serverDir();
    qint64 total = 0;
    for(const PlayerListFile::eKind kind : {PlayerListFile::NAME_CACHE, PlayerListFile::OPS,
                                            PlayerListFile::WHITELIST, PlayerListFile::BANS})
        total += QFileInfo(dir.filePath(PlayerListFile::fileName(kind))).size();
    return total;
}

void PlayerManager::mf_readFilesSync()
{
    if(!mp_server)
    {
        mf_rebuild();
        return;
    }

    QStringList unreadable;
    QStringList errors;
    bool whitelistOn = m_whitelistOn;
    sf_readLists(mp_server->serverDir(), m_lists, false, whitelistOn, unreadable, errors);
    for(qsizetype i = 0; i < unreadable.size(); ++i)
        qCWarning(FS) << "Couldn't read" << unreadable[i] << ":" << errors[i];
    mf_applyReadResult(m_lists, whitelistOn, unreadable);
}

void PlayerManager::mf_readFilesAsync(bool arg_includeLastPlayed)
{
    if(!mp_server) return;

    mf_cancelRead();
    const QDir dir = mp_server->serverDir();
    const PlayerRecord::Lists previousLists = m_lists;
    const quint64 generation = m_readGeneration;
    auto cancelFlag = std::make_shared<std::atomic_bool>(false);
    m_readCancel = cancelFlag;
    auto p_result = std::make_shared<ReadResult>();
    p_result->lists = previousLists;

    QThread* p_worker = QThread::create([dir, arg_includeLastPlayed, cancelFlag, p_result]()
    {
        if(!sf_readLists(dir, p_result->lists, arg_includeLastPlayed, p_result->whitelistOn,
                         p_result->unreadable, p_result->errors, cancelFlag.get()))
            p_result->cancelled = true;
    });

    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    QObject::connect(p_worker, &QThread::finished, this, [this, generation, arg_includeLastPlayed, p_result]()
    {
        if(generation != m_readGeneration || p_result->cancelled || !mp_server) return;
        m_readCancel.reset();
        if(arg_includeLastPlayed) m_needLastPlayed = false;
        for(qsizetype i = 0; i < p_result->unreadable.size(); ++i)
            qCWarning(FS) << "Couldn't read" << p_result->unreadable[i] << ":" << p_result->errors[i];
        mf_applyReadResult(p_result->lists, p_result->whitelistOn, p_result->unreadable);
    });
    p_worker->start();
}

void PlayerManager::mf_refreshAfterEdit()
{
    if(mf_listFilesBytes() > SYNC_READ_MAX_BYTES) mf_readFilesAsync(m_needLastPlayed);
    else mf_readFilesSync();
}

void PlayerManager::mf_cancelRead()
{
    ++m_readGeneration;
    if(m_readCancel)
    {
        m_readCancel->store(true, std::memory_order_relaxed);
        m_readCancel.reset();
    }
}

void PlayerManager::mf_applyReadResult(const PlayerRecord::Lists& arg_lists, bool arg_whitelistOn,
                                       const QStringList& arg_unreadable)
{
    m_lists = arg_lists;
    const QString problem = arg_unreadable.isEmpty() ? QString() : tr("Couldn't read %1.").arg(arg_unreadable.join(", "));
    if(problem != m_problem)
    {
        m_problem = problem;
        emit problemChanged();
    }
    if(arg_whitelistOn != m_whitelistOn)
    {
        m_whitelistOn = arg_whitelistOn;
        emit whitelistOnChanged();
    }

    mf_watchFiles();
    mf_rebuild();
}

void PlayerManager::mf_watchFiles()
{
    //Replaced files drop off the watch list, so start over each time
    if(!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
    if(!m_watcher.directories().isEmpty()) m_watcher.removePaths(m_watcher.directories());
    m_watchedStamps.clear();
    if(!mp_server) return;

    //The folder catches files being created or replaced
    const QDir dir = mp_server->serverDir();
    QStringList paths{dir.absolutePath(), dir.filePath("server.properties")};
    for(const PlayerListFile::eKind kind : {PlayerListFile::NAME_CACHE, PlayerListFile::OPS,
                                            PlayerListFile::WHITELIST, PlayerListFile::BANS})
        paths.append(dir.filePath(PlayerListFile::fileName(kind)));
    for(const QString& path : std::as_const(paths))
        if(QFileInfo::exists(path)) m_watcher.addPath(path);
    m_watchedStamps = mf_fileStamps();
}

void PlayerManager::mf_onDirectoryChanged()
{
    if(!mp_server) return;
    const QList<FileStamp> current = mf_fileStamps();
    if(current == m_watchedStamps) return;

    m_watchedStamps = current;
    m_readTimer.start();
}

QList<PlayerManager::FileStamp> PlayerManager::mf_fileStamps() const
{
    QList<FileStamp> stamps;
    if(!mp_server) return stamps;
    const QDir dir = mp_server->serverDir();
    stamps.reserve(5);
    for(const QString& name : {QStringLiteral("server.properties"),
                               PlayerListFile::fileName(PlayerListFile::NAME_CACHE),
                               PlayerListFile::fileName(PlayerListFile::OPS),
                               PlayerListFile::fileName(PlayerListFile::WHITELIST),
                               PlayerListFile::fileName(PlayerListFile::BANS)})
    {
        const QFileInfo info(dir.filePath(name));
        const bool exists = info.exists();
        stamps.append({exists, exists ? info.size() : -1, exists ? info.lastModified().toMSecsSinceEpoch() : 0});
    }
    return stamps;
}

void PlayerManager::mf_rebuild()
{
    m_rebuildTimer.stop();
    QList<PlayerRecord> players;
    if(mp_server) players = PlayerRecord::collect(m_lists, mp_server->onlinePlayers(), mp_server->playerActivity());
    for(PlayerRecord& player : players)
    {
        const PlayerSkins::Skin skin = mp_skins->skin(player.uuid);
        player.skin = skin.url;
        player.slimSkin = skin.slim;
    }

    mp_players->setPlayers(players);
    emit selectedChanged();
    mf_finishConfirmed();
}
