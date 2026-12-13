//---------------------------------------------------------------------------
// Filename: ConsoleCompleter.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleCompleter.h"
//---------------------------------------------------------------------------

#include "src/console/CommandDataManager.h"
#include "src/server/Server.h"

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
    return p_tree ? p_tree->suggest(arg_input, m_onlinePlayers) : CommandTree::fallbackSuggestions(arg_input);
}

QString ConsoleCompleter::complete(const QString& arg_input, const QString& arg_completion) const
{
    return CommandTree::complete(arg_input, arg_completion);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ConsoleCompleter::server() const { return mp_server; }
QStringList ConsoleCompleter::onlinePlayers() const { return m_onlinePlayers; }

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
    mp_server = argp_server;
    emit serverChanged();

    if(mp_server) CommandDataManager::instance().ensure(*mp_server);
    emit stateChanged();
}

void ConsoleCompleter::setOnlinePlayers(const QStringList& arg_players)
{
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
