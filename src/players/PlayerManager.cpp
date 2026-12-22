//---------------------------------------------------------------------------
// Filename: PlayerManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerManager.h"
//---------------------------------------------------------------------------

#include <QFileInfo>

#include "src/core/Logging.h"
#include "src/players/PlayerActivity.h"
#include "src/players/PlayerIdentity.h"
#include "src/properties/ServerPropertiesFile.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define READ_DELAY_MS 150

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayerManager::PlayerManager(QObject* argp_parent)
    : QObject(argp_parent), mp_players(new PlayerListModel(this)), mp_skins(new PlayerSkins(this))
{
    //One change often touches several files, and a server may still be writing
    m_readTimer.setSingleShot(true);
    m_readTimer.setInterval(READ_DELAY_MS);
    QObject::connect(&m_readTimer, &QTimer::timeout, this, &PlayerManager::mf_readFiles);
    QObject::connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_readTimer, qOverload<>(&QTimer::start));
    QObject::connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_readTimer, qOverload<>(&QTimer::start));

    m_confirmTimer.setSingleShot(true);
    QObject::connect(&m_confirmTimer, &QTimer::timeout, this, &PlayerManager::mf_giveUpWaiting);
    QObject::connect(mp_skins, &PlayerSkins::ready, this, &PlayerManager::mf_rebuild);
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void PlayerManager::requestSkin(const QString& arg_uuid)
{
    //A cached skin updates the model at once, which must wait until the view
    //that asks has finished building its row
    QMetaObject::invokeMethod(mp_skins, [this, arg_uuid]() { mp_skins->request(arg_uuid); }, Qt::QueuedConnection);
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

    if(mp_server)
    {
        mp_server->disconnect(this);
        mp_server->playerActivity()->disconnect(this);
    }
    mp_server = argp_server;
    mf_setPending({});
    if(mp_server)
    {
        QObject::connect(mp_server, &Server::statusChanged, this, &PlayerManager::editableChanged);
        QObject::connect(mp_server, &Server::serverDirChanged, this, &PlayerManager::mf_openServer);
        QObject::connect(mp_server->playerActivity(), &PlayerActivity::changed, this, &PlayerManager::mf_rebuild);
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
    //Later dates come from the history, which follows the console
    m_lists = {};
    if(mp_server) m_lists.lastPlayed = PlayerListFile::lastPlayed(mp_server->serverDir());
    mf_readFiles();
}

void PlayerManager::mf_readFiles()
{
    if(!mp_server)
    {
        mf_rebuild();
        return;
    }

    //A list that can't be read keeps its last contents
    QStringList unreadable;
    const QDir dir = mp_server->serverDir();
    const auto read = [&dir, &unreadable](PlayerListFile::eKind arg_kind, QList<PlayerListFile::Entry>& arg_entries)
    {
        QString error;
        if(PlayerListFile::read(dir, arg_kind, arg_entries, &error)) return;
        unreadable.append(PlayerListFile::fileName(arg_kind));
        qCWarning(FS) << "Couldn't read" << unreadable.last() << ":" << error;
    };
    read(PlayerListFile::NAME_CACHE, m_lists.cached);
    read(PlayerListFile::OPS, m_lists.ops);
    read(PlayerListFile::WHITELIST, m_lists.whitelisted);
    read(PlayerListFile::BANS, m_lists.banned);

    const QString problem = unreadable.isEmpty() ? QString() : tr("Couldn't read %1.").arg(unreadable.join(", "));
    if(problem != m_problem)
    {
        m_problem = problem;
        emit problemChanged();
    }

    const bool whitelistOn = ServerPropertiesFile::value(dir.filePath("server.properties"), "white-list") == "true";
    if(whitelistOn != m_whitelistOn)
    {
        m_whitelistOn = whitelistOn;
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

    //The folder catches files being created or replaced
    const QDir dir = mp_server->serverDir();
    QStringList paths{dir.absolutePath(), dir.filePath("server.properties")};
    for(const PlayerListFile::eKind kind : {PlayerListFile::NAME_CACHE, PlayerListFile::OPS,
                                            PlayerListFile::WHITELIST, PlayerListFile::BANS})
        paths.append(dir.filePath(PlayerListFile::fileName(kind)));
    for(const QString& path : std::as_const(paths))
        if(QFileInfo::exists(path)) m_watcher.addPath(path);
}

void PlayerManager::mf_rebuild()
{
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
