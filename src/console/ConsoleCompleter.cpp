//---------------------------------------------------------------------------
// Filename: ConsoleCompleter.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleCompleter.h"
//---------------------------------------------------------------------------

#include "src/console/CommandDataManager.h"
#include "src/console/CommandTree.h"
#include "src/server/Server.h"
#include "src/server/ServerPlayerTracker.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ConsoleCompleter::ConsoleCompleter(QObject* argp_parent)
    : QObject(argp_parent)
{
    QObject::connect(&CommandDataManager::instance(), &CommandDataManager::stateChanged,
                     this, [this](const QString& arg_version)
    {
        if(arg_version == mf_version()) emit stateChanged();
    });
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
QStringList ConsoleCompleter::suggestions(const QString& arg_input) const
{
    const CommandTree* p_tree = CommandDataManager::instance().tree(mf_version());
    const CommandTree& active = p_tree ? *p_tree : CommandTree::fallbackTree();
    const QList<CommandTree::Suggestion> rich = active.suggestRich(arg_input, m_onlinePlayers, m_offlinePlayers);
    QStringList plain;
    plain.reserve(rich.size());
    for(const CommandTree::Suggestion& item : rich) plain.append(item.text);
    return plain;
}

QVariantList ConsoleCompleter::suggestItems(const QString& arg_input) const
{
    const CommandTree* p_tree = CommandDataManager::instance().tree(mf_version());
    const CommandTree& active = p_tree ? *p_tree : CommandTree::fallbackTree();
    const QList<CommandTree::Suggestion> rich = active.suggestRich(arg_input, m_onlinePlayers, m_offlinePlayers);

    QVariantList list;
    list.reserve(rich.size());
    for(const CommandTree::Suggestion& item : rich)
    {
        list.append(QVariantMap{
            {QStringLiteral("text"), item.text},
            {QStringLiteral("kind"), item.kind},
            {QStringLiteral("detail"), item.detail},
            {QStringLiteral("insertText"), item.insertText.isEmpty() ? item.text : item.insertText},
            {QStringLiteral("appendSpace"), item.appendSpace}
        });
    }
    return list;
}

QVariantMap ConsoleCompleter::parameterHint(const QString& arg_input) const
{
    const CommandTree* p_tree = CommandDataManager::instance().tree(mf_version());
    const CommandTree& active = p_tree ? *p_tree : CommandTree::fallbackTree();
    const CommandTree::ParameterHint hint = active.parameterHint(arg_input);
    return QVariantMap{
        {QStringLiteral("command"), hint.command},
        {QStringLiteral("tokens"), hint.tokens},
        {QStringLiteral("activeIndex"), hint.activeIndex},
        {QStringLiteral("activeName"), hint.activeName},
        {QStringLiteral("activeDescription"), hint.activeDescription},
        {QStringLiteral("executable"), hint.executable}
    };
}

QString ConsoleCompleter::complete(const QString& arg_input,
                                   const QString& arg_completion,
                                   bool arg_appendSpace) const
{
    return CommandTree::complete(arg_input, arg_completion, arg_appendSpace);
}

QString ConsoleCompleter::ghostSuffix(const QString& arg_input, const QString& arg_suggestion) const
{
    return CommandTree::ghostSuffix(arg_input, arg_suggestion);
}

void ConsoleCompleter::refreshKnownPlayers()
{
    mf_reloadKnownPlayers();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ConsoleCompleter::server() const { return mp_server; }
QStringList ConsoleCompleter::onlinePlayers() const { return m_onlinePlayers; }
QStringList ConsoleCompleter::offlinePlayers() const { return m_offlinePlayers; }

bool ConsoleCompleter::ready() const
{
    return CommandDataManager::instance().tree(mf_version()) != nullptr;
}

bool ConsoleCompleter::generating() const
{
    return CommandDataManager::instance().state(mf_version()) == CommandDataManager::eState::GENERATING;
}

void ConsoleCompleter::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;
    if(mp_server) mp_server->disconnect(this);

    mp_server = argp_server;
    m_manualOnlineOverride = false;
    emit serverChanged();

    if(mp_server)
    {
        QObject::connect(mp_server, &Server::onlinePlayersChanged, this, [this]() {
            m_manualOnlineOverride = false;
            mf_syncOnlinePlayers();
            mf_reloadKnownPlayers();
        });
        QObject::connect(mp_server, &Server::statusChanged, this, [this]() {
            mf_reloadKnownPlayers();
        });
        CommandDataManager::instance().ensure(*mp_server);
    }

    mf_syncOnlinePlayers();
    mf_reloadKnownPlayers();
    emit stateChanged();
}

void ConsoleCompleter::setOnlinePlayers(const QStringList& arg_players)
{
    m_manualOnlineOverride = true;
    if(arg_players == m_onlinePlayers) return;
    m_onlinePlayers = arg_players;
    emit onlinePlayersChanged();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString ConsoleCompleter::mf_version() const
{
    return mp_server ? mp_server->versionInfo().version : QString();
}

void ConsoleCompleter::mf_syncOnlinePlayers()
{
    if(m_manualOnlineOverride) return;
    const QStringList updated = mp_server ? mp_server->onlinePlayers() : QStringList();
    if(updated == m_onlinePlayers) return;
    m_onlinePlayers = updated;
    emit onlinePlayersChanged();
}

void ConsoleCompleter::mf_reloadKnownPlayers()
{
    const QStringList updated = mp_server ? ServerPlayerTracker::knownPlayers(mp_server->serverDir()) : QStringList();
    if(updated == m_offlinePlayers) return;
    m_offlinePlayers = updated;
    emit offlinePlayersChanged();
}
