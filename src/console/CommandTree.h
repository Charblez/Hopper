//---------------------------------------------------------------------------
// Filename: CommandTree.h
// Author: Charles Bassani
// Description: Command grammar from mc's data generator (with a smart
//              built-in fallback), used to suggest commands, parameters,
//              connected/offline players, and syntax hints in the console
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QStringList>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class CommandTree
{
public:
    //-----------------------------------------------------------------------
    // Public Structs
    //-----------------------------------------------------------------------
    struct Suggestion
    {
        QString text;
        QString kind;        //command, subcommand, player, offline, selector, option, registry, snippet
        QString detail;
        QString insertText;
        bool appendSpace = true;
    };

    struct ParameterHint
    {
        QString command;
        QStringList tokens;
        int activeIndex = -1;
        QString activeName;
        QString activeDescription;
        bool executable = false;
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Reports from "--reports": commands.json is required, registries.json optional
    bool load(const QByteArray& arg_commandsJson, const QByteArray& arg_registriesJson, QString* argp_error = nullptr);
    bool isEmpty() const;

    //Rich suggestions for the word being typed (or general options when the
    //prefix is empty after a trailing space). Online players rank first,
    //followed by known offline players and target selectors where relevant.
    QList<Suggestion> suggestRich(const QString& arg_input,
                                  const QStringList& arg_onlinePlayers = {},
                                  const QStringList& arg_offlinePlayers = {}) const;

    //Live syntax breakdown for the current command & active parameter slot
    ParameterHint parameterHint(const QString& arg_input) const;

    //Plain text candidate list (backwards-compatible wrapper over suggestRich)
    QStringList suggest(const QString& arg_input, const QStringList& arg_players = {}) const;

    //Built-in smart command tree used offline or while version data generates
    static const CommandTree& fallbackTree();

    //Top-level & parameter suggestions when no generated data exists
    static QStringList fallbackSuggestions(const QString& arg_input,
                                           const QStringList& arg_onlinePlayers = {},
                                           const QStringList& arg_offlinePlayers = {});

    //Input with its last word replaced by the completion
    static QString complete(const QString& arg_input,
                            const QString& arg_completion,
                            bool arg_appendSpace = true);

    //Inline ghost suffix for the active prefix and top suggestion
    static QString ghostSuffix(const QString& arg_input, const QString& arg_suggestion);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    QJsonObject mf_resolveRedirect(const QJsonObject& arg_node) const;
    QList<QJsonObject> mf_walk(const QStringList& arg_tokens, const QString& arg_command) const;
    QList<Suggestion> mf_argumentCandidates(const QString& arg_name,
                                            const QJsonObject& arg_node,
                                            const QStringList& arg_onlinePlayers,
                                            const QStringList& arg_offlinePlayers,
                                            const QString& arg_prefix) const;
    QStringList mf_registryEntries(const QString& arg_registry) const;
    static QList<Suggestion> mf_rank(const QList<Suggestion>& arg_candidates, const QString& arg_prefix);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QJsonObject m_root;
    QHash<QString, QStringList> m_registries;
};
