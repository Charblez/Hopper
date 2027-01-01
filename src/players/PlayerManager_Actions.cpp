//---------------------------------------------------------------------------
// Filename: PlayerManager_Actions.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerManager.h"
//---------------------------------------------------------------------------

#include "src/players/PlayerActivity.h"
#include "src/players/PlayerCommands.h"
#include "src/players/PlayerIdentity.h"
#include "src/properties/ServerPropertiesFile.h"
#include "src/server/ServerManager.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define CONFIRM_TIMEOUT_MS 5000
#define DEFAULT_OP_LEVEL "4"
#define MAX_INCREMENTAL_ONLINE_DELTA 64

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void PlayerManager::setOp(const QString& arg_key, bool arg_op) { mf_performOn(arg_op ? OP : DEOP, arg_key); }
void PlayerManager::ban(const QString& arg_key, const QString& arg_reason) { mf_performOn(BAN, arg_key, arg_reason); }
void PlayerManager::unban(const QString& arg_key) { mf_performOn(UNBAN, arg_key); }
void PlayerManager::kick(const QString& arg_key, const QString& arg_reason) { mf_performOn(KICK, arg_key, arg_reason); }

void PlayerManager::setWhitelisted(const QString& arg_key, bool arg_listed)
{
    mf_performOn(arg_listed ? WHITELIST : UNWHITELIST, arg_key);
}

void PlayerManager::whitelistName(const QString& arg_name)
{
    const QString name = arg_name.trimmed();
    const PlayerRecord* p_known = mp_players->findByName(name);
    mf_perform({WHITELIST, p_known ? p_known->uuid : QString(), p_known ? p_known->name : name, {}});
}

void PlayerManager::turnWhitelistOn() { mf_perform({WHITELIST_ON, {}, {}, {}}); }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void PlayerManager::mf_performOn(eAction arg_type, const QString& arg_key, const QString& arg_reason)
{
    const PlayerRecord* p_player = mp_players->find(arg_key);
    if(p_player) mf_perform({arg_type, p_player->uuid, p_player->name, PlayerCommands::cleanReason(arg_reason)});
}

void PlayerManager::mf_perform(const Action& arg_action)
{
    if(!editable())
    {
        emit actionFinished(false, tr("Wait until the server has finished starting or stopping."));
        return;
    }
    if(arg_action.type != WHITELIST_ON && !PlayerIdentity::isCommandSafe(arg_action.name))
    {
        emit actionFinished(false, tr("\"%1\" isn't a valid player name.").arg(arg_action.name));
        return;
    }
    if(mf_isDone(arg_action))
    {
        //Nothing would change, so there'd be nothing to wait for
        if(arg_action.type == KICK) emit actionFinished(false, tr("%1 isn't online.").arg(arg_action.name));
        else emit actionFinished(true, mf_doneText(arg_action));
        return;
    }
    if(mp_server->status() == Server::RUNNING)
    {
        mf_sendCommand(arg_action);
        return;
    }

    QString error;
    if(!mf_editFiles(arg_action, error))
    {
        emit actionFinished(false, error);
        return;
    }
    mf_refreshAfterEdit();
    emit actionFinished(true, mf_doneText(arg_action));
}

void PlayerManager::mf_sendCommand(const Action& arg_action)
{
    //The server's own files show whether it worked, whatever plugins print
    mf_setPending(m_pending + QList<Action>{arg_action});
    m_confirmTimer.start(CONFIRM_TIMEOUT_MS);
    ServerManager::instance().writeToProcess(mp_server->id(), mf_command(arg_action));
}

bool PlayerManager::mf_editFiles(const Action& arg_action, QString& arg_error) const
{
    const QDir dir = mp_server->serverDir();
    const QString properties = dir.filePath("server.properties");
    QString error;
    bool done = false;

    const bool adds = arg_action.type == OP || arg_action.type == WHITELIST || arg_action.type == BAN;
    if(adds && arg_action.uuid.isEmpty())
    {
        arg_error = tr("%1 hasn't joined yet. Start the server to look them up.").arg(arg_action.name);
        return false;
    }

    switch(arg_action.type)
    {
        case OP:
        {
            const int level = ServerPropertiesFile::value(properties, "op-permission-level", DEFAULT_OP_LEVEL).toInt();
            done = PlayerListFile::add(dir, PlayerListFile::OPS, arg_action.uuid, arg_action.name,
                                       PlayerListFile::opDetails(qBound(1, level, 4)), &error);
            break;
        }
        case DEOP:
            done = PlayerListFile::remove(dir, PlayerListFile::OPS, arg_action.uuid, arg_action.name, &error);
            break;
        case WHITELIST:
            done = PlayerListFile::add(dir, PlayerListFile::WHITELIST, arg_action.uuid, arg_action.name, {}, &error);
            break;
        case UNWHITELIST:
            done = PlayerListFile::remove(dir, PlayerListFile::WHITELIST, arg_action.uuid, arg_action.name, &error);
            break;
        case BAN:
            done = PlayerListFile::add(dir, PlayerListFile::BANS, arg_action.uuid, arg_action.name,
                                       PlayerListFile::banDetails(arg_action.reason), &error);
            break;
        case UNBAN:
            done = PlayerListFile::remove(dir, PlayerListFile::BANS, arg_action.uuid, arg_action.name, &error);
            break;
        case KICK:
            error = tr("The server isn't running.");    //Nobody is online then
            break;
        case WHITELIST_ON:
            done = ServerPropertiesFile::write(properties, {{"white-list", "true"}}, &error);
            break;
    }

    if(!done) arg_error = tr("Couldn't change the server's files: %1").arg(error);
    return done;
}

bool PlayerManager::mf_isDone(const Action& arg_action) const
{
    if(arg_action.type == WHITELIST_ON) return m_whitelistOn;

    //Someone new gets an id once the server has looked them up
    const PlayerRecord* p_player = arg_action.uuid.isEmpty() ? nullptr : mp_players->find(arg_action.uuid);
    if(!p_player) p_player = mp_players->findByName(arg_action.name);

    const PlayerRecord player = p_player ? *p_player : PlayerRecord();
    switch(arg_action.type)
    {
        case OP: return player.op;
        case DEOP: return !player.op;
        case WHITELIST: return player.whitelisted;
        case UNWHITELIST: return !player.whitelisted;
        case BAN: return player.banned;
        case UNBAN: return !player.banned;
        default: return !player.online;
    }
}

QString PlayerManager::mf_command(const Action& arg_action)
{
    switch(arg_action.type)
    {
        case OP: return PlayerCommands::op(arg_action.name, true);
        case DEOP: return PlayerCommands::op(arg_action.name, false);
        case WHITELIST: return PlayerCommands::whitelist(arg_action.name, true);
        case UNWHITELIST: return PlayerCommands::whitelist(arg_action.name, false);
        case BAN: return PlayerCommands::ban(arg_action.name, arg_action.reason);
        case UNBAN: return PlayerCommands::pardon(arg_action.name);
        case KICK: return PlayerCommands::kick(arg_action.name, arg_action.reason);
        case WHITELIST_ON: return QStringLiteral("whitelist on");
    }
    Q_UNREACHABLE_RETURN(QString());
}

QString PlayerManager::mf_doneText(const Action& arg_action)
{
    switch(arg_action.type)
    {
        case OP: return tr("%1 is now an operator.").arg(arg_action.name);
        case DEOP: return tr("%1 is no longer an operator.").arg(arg_action.name);
        case WHITELIST: return tr("%1 is on the whitelist.").arg(arg_action.name);
        case UNWHITELIST: return tr("%1 is off the whitelist.").arg(arg_action.name);
        case BAN: return tr("%1 is banned.").arg(arg_action.name);
        case UNBAN: return tr("%1 is no longer banned.").arg(arg_action.name);
        case KICK: return tr("%1 was kicked.").arg(arg_action.name);
        case WHITELIST_ON: return tr("The whitelist is on.");
    }
    Q_UNREACHABLE_RETURN(QString());
}

void PlayerManager::mf_setPending(const QList<Action>& arg_pending)
{
    const bool wasBusy = busy();
    m_pending = arg_pending;
    if(m_pending.isEmpty()) m_confirmTimer.stop();
    if(wasBusy != busy()) emit busyChanged();
}

void PlayerManager::mf_finishConfirmed()
{
    QList<Action> waiting;
    QStringList done;
    for(const Action& action : std::as_const(m_pending))
    {
        if(mf_isDone(action)) done.append(mf_doneText(action));
        else waiting.append(action);
    }
    if(done.isEmpty()) return;

    mf_setPending(waiting);
    for(const QString& message : std::as_const(done)) emit actionFinished(true, message);
}

void PlayerManager::mf_giveUpWaiting()
{
    mf_setPending({});
    emit actionFinished(false, tr("The server didn't confirm the change. Check the console."));
}

//---------------------------------------------------------------------------
// Incremental Updates
//---------------------------------------------------------------------------
void PlayerManager::mf_onChatChanged(const QString& arg_playerName)
{
    if(m_selectedKey.isEmpty()) return;
    const PlayerRecord* p_selected = mp_players->find(m_selectedKey);
    if(p_selected && p_selected->name.compare(arg_playerName, Qt::CaseInsensitive) == 0)
        emit selectedChanged();
}

void PlayerManager::mf_onOnlineChanged(const QStringList& arg_names)
{
    if(!mp_server) return;
    if(arg_names.size() > MAX_INCREMENTAL_ONLINE_DELTA)
    {
        m_rebuildTimer.start();
        return;
    }

    const PlayerRecord* p_selected = m_selectedKey.isEmpty() ? nullptr : mp_players->find(m_selectedKey);
    const QString selectedName = p_selected ? p_selected->name : QString();
    QList<PlayerRecord> updates;
    updates.reserve(arg_names.size());
    bool touchesSelected = false;
    for(const QString& name : arg_names)
    {
        PlayerRecord record = mf_buildRecordForName(name);
        if(!m_selectedKey.isEmpty()
           && (record.key() == m_selectedKey
               || (!selectedName.isEmpty() && selectedName.compare(name, Qt::CaseInsensitive) == 0)))
            touchesSelected = true;
        updates.append(record);
    }

    mp_players->updatePlayers(updates);
    if(touchesSelected) emit selectedChanged();
    mf_finishConfirmed();
}

void PlayerManager::mf_onSkinReady(const QString& arg_uuid)
{
    const PlayerSkins::Skin skin = mp_skins->skin(arg_uuid);
    if(mp_players->updateSkin(arg_uuid, skin.url, skin.slim) && m_selectedKey == arg_uuid)
        emit selectedChanged();
}

PlayerRecord PlayerManager::mf_buildRecordForName(const QString& arg_name) const
{
    PlayerActivity* p_activity = mp_server->playerActivity();
    const QString activityUuid = p_activity->uuidOf(arg_name);
    const PlayerRecord* p_existing = activityUuid.isEmpty() ? nullptr : mp_players->find(activityUuid);
    if(!p_existing) p_existing = mp_players->findByName(arg_name);

    PlayerRecord record = p_existing ? *p_existing : PlayerRecord();
    if(record.name.isEmpty()) record.name = arg_name;
    if(record.uuid.isEmpty()) record.uuid = activityUuid;

    if(!p_existing)
    {
        const auto matches = [&record](const PlayerListFile::Entry& arg_entry)
        {
            if(!record.uuid.isEmpty() && !arg_entry.uuid.isEmpty()) return record.uuid == arg_entry.uuid;
            return arg_entry.name.compare(record.name, Qt::CaseInsensitive) == 0;
        };
        for(const PlayerListFile::Entry& entry : m_lists.ops)
            if(matches(entry)) { record.op = true; break; }
        for(const PlayerListFile::Entry& entry : m_lists.whitelisted)
            if(matches(entry)) { record.whitelisted = true; break; }
        const QDateTime now = QDateTime::currentDateTime();
        for(const PlayerListFile::Entry& entry : m_lists.banned)
        {
            if(matches(entry) && (!entry.expires.isValid() || entry.expires > now))
            {
                record.banned = true;
                record.banReason = entry.reason;
                break;
            }
        }
        if(!record.uuid.isEmpty()) record.lastSeen = m_lists.lastPlayed.value(record.uuid);
    }

    if(const PlayerHistory::Entry* p_hist = p_activity->history().find(record.uuid, record.name))
    {
        record.firstSeen = p_hist->firstSeen;
        if(!record.lastSeen.isValid() || p_hist->lastSeen > record.lastSeen) record.lastSeen = p_hist->lastSeen;
        record.playSeconds = p_hist->playSeconds;
    }

    record.sessionStart = p_activity->sessionStart(arg_name);
    record.online = record.sessionStart.isValid();
    const PlayerSkins::Skin skin = mp_skins->skin(record.uuid);
    record.skin = skin.url;
    record.slimSkin = skin.slim;
    return record;
}
