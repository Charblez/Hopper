//---------------------------------------------------------------------------
// Filename: CommandTree.h
// Author: Charles Bassani
// Description: Command grammar from mc's data generator, used to suggest
//              what can be typed next in the console
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QJsonObject>
#include <QStringList>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class CommandTree
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Reports from "--reports": commands.json is required, registries.json optional
    bool load(const QByteArray& arg_commandsJson, const QByteArray& arg_registriesJson, QString* argp_error = nullptr);
    bool isEmpty() const;

    //Candidates for the word being typed, best matches first.
    //Player names fill entity and player arguments.
    QStringList suggest(const QString& arg_input, const QStringList& arg_players = {}) const;

    //Top-level commands for when no generated data exists
    static QStringList fallbackSuggestions(const QString& arg_input);

    //Input with its last word replaced by the completion
    static QString complete(const QString& arg_input, const QString& arg_completion);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QJsonObject mf_resolveRedirect(const QJsonObject& arg_node) const;
    QStringList mf_argumentCandidates(const QJsonObject& arg_node, const QStringList& arg_players) const;
    static QStringList mf_rank(const QStringList& arg_candidates, const QString& arg_prefix);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QJsonObject m_root;
    QHash<QString, QStringList> m_registries;
};
