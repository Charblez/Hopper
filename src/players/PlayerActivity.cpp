//---------------------------------------------------------------------------
// Filename: PlayerActivity.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerActivity.h"
//---------------------------------------------------------------------------

#include <QSet>

#include "src/core/Logging.h"
#include "src/players/PlayerIdentity.h"
#include "src/players/PlayerLogLine.h"
#include "src/server/Server.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SAVE_DELAY_MS 2000

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
PlayerActivity::PlayerActivity(Server& arg_server)
    : QObject(&arg_server), m_server(arg_server), m_saveTimer(this)
{
    //Several players joining at once cost one write
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(SAVE_DELAY_MS);
    QObject::connect(&m_saveTimer, &QTimer::timeout, this, &PlayerActivity::mf_save);

    QObject::connect(&m_server, &Server::onlinePlayersChanged, this, &PlayerActivity::mf_onOnlinePlayersChanged);
    QObject::connect(&m_server, &Server::statusChanged, this, &PlayerActivity::mf_onStatusChanged);
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void PlayerActivity::processLine(const PlayerLogLine& arg_line)
{
    const QString key = arg_line.name.toLower();
    if(arg_line.type == PlayerLogLine::UUID)
    {
        mf_recordUuid(key, PlayerIdentity::normalizedUuid(arg_line.text));
    }
    else if(arg_line.type == PlayerLogLine::CHAT && m_sessions.contains(key))
    {
        mf_recordChat(key, arg_line.text);
        emit chatChanged(arg_line.name);
    }
}

void PlayerActivity::endSessions()
{
    if(m_sessions.isEmpty()) return;
    const QStringList keys = m_sessions.keys();
    for(const QString& key : keys) mf_endSession(key);
    mf_save();
    emit changed();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
const PlayerHistory& PlayerActivity::history()
{
    if(!m_historyLoaded)
    {
        QString error;
        m_historyLoaded = true;
        m_historySavable = m_history.load(m_server.serverDir(), &error);
        if(!m_historySavable) qCWarning(FS) << "Couldn't read the player history:" << error;
    }
    return m_history;
}

QString PlayerActivity::uuidOf(const QString& arg_name) const
{
    const auto it = m_uuids.constFind(arg_name.toLower());
    return it == m_uuids.constEnd() ? QString() : it->uuid;
}

QDateTime PlayerActivity::sessionStart(const QString& arg_name) const { return m_sessions.value(arg_name.toLower()).start; }

QList<PlayerActivity::ChatLine> PlayerActivity::chatOf(const QString& arg_name) const
{
    const auto it = m_chat.constFind(arg_name.toLower());
    return it == m_chat.constEnd() ? QList<ChatLine>() : it->lines;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void PlayerActivity::mf_onOnlinePlayersChanged()
{
    history();    //Loads before the first change
    const QDateTime now = QDateTime::currentDateTime();

    QSet<QString> online;
    QStringList affected;
    const QStringList names = m_server.onlinePlayers();
    online.reserve(names.size());
    for(const QString& name : names)
    {
        const QString key = name.toLower();
        online.insert(key);
        if(m_sessions.contains(key)) continue;
        m_sessions.insert(key, {name, now});
        m_history.record(uuidOf(name), name, now);
        affected.append(name);
    }

    const QStringList keys = m_sessions.keys();
    for(const QString& key : keys)
    {
        if(!online.contains(key))
        {
            affected.append(m_sessions.value(key).name);
            mf_endSession(key);
        }
    }

    if(affected.isEmpty()) return;
    m_saveTimer.start();
    emit onlineChanged(affected);
}

void PlayerActivity::mf_onStatusChanged()
{
    const Server::eServerStatus status = m_server.status();
    if(status == Server::STARTING)
    {
        m_uuids.clear();
        m_uuidOrder.clear();
        m_chat.clear();
        m_chatOrder.clear();
        emit changed();
    }
    else if((status == Server::STOPPED || status == Server::CRASHED) && m_saveTimer.isActive())
    {
        mf_save();
    }
}

void PlayerActivity::mf_recordUuid(const QString& arg_key, const QString& arg_uuid)
{
    auto it = m_uuids.find(arg_key);
    if(it != m_uuids.end())
    {
        it->uuid = arg_uuid;
        m_uuidOrder.splice(m_uuidOrder.end(), m_uuidOrder, it->lruIt);
        return;
    }

    m_uuidOrder.push_back(arg_key);
    m_uuids.insert(arg_key, {arg_uuid, std::prev(m_uuidOrder.end())});

    while(m_uuids.size() > MAX_CACHED_UUIDS)
    {
        auto victim = m_uuidOrder.begin();
        while(victim != m_uuidOrder.end() && m_sessions.contains(*victim)) ++victim;
        if(victim == m_uuidOrder.end()) victim = m_uuidOrder.begin();
        m_uuids.remove(*victim);
        m_uuidOrder.erase(victim);
    }
}

void PlayerActivity::mf_recordChat(const QString& arg_key, const QString& arg_text)
{
    auto it = m_chat.find(arg_key);
    if(it == m_chat.end())
    {
        m_chatOrder.push_back(arg_key);
        it = m_chat.insert(arg_key, {{}, std::prev(m_chatOrder.end())});
    }
    else
    {
        m_chatOrder.splice(m_chatOrder.end(), m_chatOrder, it->lruIt);
    }

    it->lines.append({QDateTime::currentDateTime(), arg_text});
    if(it->lines.size() > MAX_CHAT_LINES) it->lines.removeFirst();

    while(m_chat.size() > MAX_CHAT_PLAYERS)
    {
        const QString oldest = m_chatOrder.front();
        m_chatOrder.pop_front();
        m_chat.remove(oldest);
    }
}

void PlayerActivity::mf_endSession(const QString& arg_key)
{
    const Session session = m_sessions.take(arg_key);
    const QDateTime now = QDateTime::currentDateTime();
    m_history.record(uuidOf(session.name), session.name, now, session.start.secsTo(now));
}

void PlayerActivity::mf_save()
{
    m_saveTimer.stop();
    if(!m_historySavable) return;

    QString error;
    if(!m_history.save(m_server.serverDir(), &error))
        qCWarning(FS) << "Couldn't save the player history of" << m_server.name() << ":" << error;
}
