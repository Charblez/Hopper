//---------------------------------------------------------------------------
// Filename: CommandTree.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandTree.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <algorithm>

#include "src/console/CommandArguments.h"
#include "src/console/CommandMetadata.h"
#include "src/console/FallbackCommands.h"
#include "src/console/SuggestionRanking.h"

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    struct Input
    {
        QStringList tokens;
        QString prefix;
    };

    struct PendingRedirect
    {
        int nodeIndex = -1;
        QStringList path;
    };

    Input sf_parse(const QString& arg_input)
    {
        QString text = arg_input;
        if(text.startsWith('/')) text.remove(0, 1);
        Input input;
        input.tokens = text.split(' ', Qt::SkipEmptyParts);
        if(!text.endsWith(' ') && !input.tokens.isEmpty())
            input.prefix = input.tokens.takeLast();
        return input;
    }

    QString sf_intern(QHash<QString, QString>& arg_pool, const QString& arg_value)
    {
        if(arg_value.isEmpty()) return {};
        auto it = arg_pool.constFind(arg_value);
        if(it != arg_pool.constEnd()) return it.value();
        arg_pool.insert(arg_value, arg_value);
        return arg_value;
    }

    bool sf_isResourceParser(const QString& arg_parser)
    {
        return arg_parser == "minecraft:resource" || arg_parser == "minecraft:resource_key"
               || arg_parser == "minecraft:resource_or_tag" || arg_parser == "minecraft:resource_or_tag_key";
    }

    CommandTree sf_buildFallbackTree()
    {
        CommandTree tree;
        tree.load(FallbackCommands::commandsJson(), FallbackCommands::registriesJson());
        return tree;
    }

    QStringList sf_texts(const QList<CommandTree::Suggestion>& arg_suggestions)
    {
        QStringList texts;
        texts.reserve(arg_suggestions.size());
        for(const CommandTree::Suggestion& item : arg_suggestions) texts.append(item.text);
        return texts;
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool CommandTree::load(const QByteArray& arg_commandsJson, const QByteArray& arg_registriesJson, QString* argp_error)
{
    QJsonParseError parseError;
    const QJsonDocument commandsDoc = QJsonDocument::fromJson(arg_commandsJson, &parseError);
    if(!commandsDoc.isObject() || !commandsDoc.object().value("children").isObject())
    {
        if(argp_error) *argp_error = "commands.json is invalid: " + parseError.errorString();
        return false;
    }

    QList<Node> nodes;
    QList<ArgSpec> args;
    QList<PendingRedirect> redirects;
    QHash<QString, QString> pool;

    auto buildNode = [&](auto&& self, const QJsonObject& arg_obj) -> int
    {
        const int idx = int(nodes.size());
        nodes.append(Node{});
        nodes[idx].executable = arg_obj.value("executable").toBool();

        if(arg_obj.value("type").toString() == "argument")
        {
            const QString parser = sf_intern(pool, arg_obj.value("parser").toString());
            const QJsonObject props = arg_obj.value("properties").toObject();
            ArgSpec spec{parser, {}, parser == "minecraft:game_profile" || props.value("type").toString() == "players",
                         props.value("amount").toString() == "single"};
            if(sf_isResourceParser(parser))
            {
                QString reg = props.value("registry").toString();
                if(!reg.contains(':') && !reg.isEmpty()) reg.prepend("minecraft:");
                spec.registry = sf_intern(pool, reg);
            }
            nodes[idx].argIndex = int(args.size());
            args.append(spec);
        }

        const QJsonArray redirectArr = arg_obj.value("redirect").toArray();
        if(!redirectArr.isEmpty())
        {
            QStringList path;
            for(const QJsonValue& step : redirectArr) path.append(step.toString());
            redirects.append({idx, std::move(path)});
        }

        const QJsonObject childrenObj = arg_obj.value("children").toObject();
        if(!childrenObj.isEmpty())
        {
            QList<Child> children;
            children.reserve(childrenObj.size());
            for(auto it = childrenObj.constBegin(); it != childrenObj.constEnd(); ++it)
                children.append({sf_intern(pool, it.key()), self(self, it.value().toObject())});
            std::sort(children.begin(), children.end(), [](const Child& a, const Child& b) { return a.name < b.name; });
            children.squeeze();
            nodes[idx].children = std::move(children);
        }
        return idx;
    };

    buildNode(buildNode, commandsDoc.object());

    for(const PendingRedirect& pending : redirects)
    {
        int cursor = 0;
        bool found = true;
        for(const QString& step : pending.path)
        {
            const int childPos = mf_findChild(nodes[cursor].children, step);
            if(childPos < 0) { found = false; break; }
            cursor = nodes[cursor].children[childPos].nodeIndex;
        }
        if(found) nodes[pending.nodeIndex].redirect = cursor;
    }

    QHash<QString, QStringList> registries;
    const QJsonObject regObj = QJsonDocument::fromJson(arg_registriesJson).object();
    for(auto it = regObj.constBegin(); it != regObj.constEnd(); ++it)
    {
        QStringList entries = it.value().toObject().value("entries").toObject().keys();
        if(!entries.isEmpty()) { entries.squeeze(); registries.insert(it.key(), std::move(entries)); }
    }

    nodes.squeeze();
    args.squeeze();
    registries.squeeze();
    m_nodes = std::move(nodes);
    m_args = std::move(args);
    m_registries = std::move(registries);
    return true;
}

bool CommandTree::isEmpty() const { return m_nodes.isEmpty(); }
qsizetype CommandTree::nodeCount() const { return m_nodes.size(); }

const CommandTree& CommandTree::fallbackTree()
{
    static const CommandTree tree = sf_buildFallbackTree();
    return tree;
}

QList<CommandTree::Suggestion> CommandTree::suggestRich(const QString& arg_input,
                                                        const QStringList& arg_onlinePlayers,
                                                        const QStringList& arg_offlinePlayers) const
{
    if(isEmpty()) return fallbackTree().suggestRich(arg_input, arg_onlinePlayers, arg_offlinePlayers);

    const Input input = sf_parse(arg_input);
    const QString command = input.tokens.value(0, input.prefix).toLower();
    const QList<int> nodeIndices = mf_walk(input.tokens, command);
    if(nodeIndices.isEmpty()) return {};

    const CommandArgumentContext context{arg_onlinePlayers, arg_offlinePlayers, m_registries, input.prefix};
    QList<Suggestion> candidates;
    const bool atRoot = input.tokens.isEmpty();
    const bool namingGamerule = command == "gamerule" && input.tokens.size() == 1;

    for(const int nodeIdx : nodeIndices)
    {
        const auto& children = m_nodes[nodeIdx].children;
        for(const Child& child : children)
        {
            const Node& childNode = m_nodes[child.nodeIndex];
            if(childNode.argIndex >= 0)
            {
                candidates << CommandArguments::candidates(child.name, m_args[childNode.argIndex], context);
                continue;
            }
            if(namingGamerule && child.name.startsWith("minecraft:")
               && mf_findChild(children, child.name.mid(10)) >= 0) continue;

            candidates << Suggestion{
                child.name,
                atRoot ? QStringLiteral("command") : QStringLiteral("subcommand"),
                atRoot ? CommandMetadata::commandDescription(child.name)
                       : CommandMetadata::literalDescription(child.name,
                             namingGamerule ? QStringLiteral("Gamerule") : QStringLiteral("Option")),
                child.name, true};
        }

        if(namingGamerule)
        {
            const auto& legacy = CommandMetadata::legacyGamerules();
            for(auto it = legacy.constBegin(); it != legacy.constEnd(); ++it)
                if(mf_literalChild(m_nodes, children, it.value()) >= 0)
                    candidates << Suggestion{it.key(), QStringLiteral("subcommand"), QStringLiteral("Gamerule"), it.key(), true};
        }
    }
    return SuggestionRanking::rank(candidates, input.prefix);
}

CommandTree::ParameterHint CommandTree::parameterHint(const QString& arg_input) const
{
    if(isEmpty()) return fallbackTree().parameterHint(arg_input);

    ParameterHint hint;
    const Input input = sf_parse(arg_input);
    if(input.tokens.isEmpty()) return hint;

    const QString command = input.tokens.first().toLower();
    const QList<int> nodeIndices = mf_walk(input.tokens, command);
    if(nodeIndices.isEmpty()) return hint;

    hint.command = input.tokens.first();
    hint.tokens = input.tokens;
    for(const int nodeIdx : nodeIndices)
        if(m_nodes[nodeIdx].executable) { hint.executable = true; break; }

    QStringList literalOptions;
    QString argLabel, argDesc;
    int nextChainNode = -1;

    for(const int nodeIdx : nodeIndices)
    {
        for(const Child& child : m_nodes[nodeIdx].children)
        {
            const Node& childNode = m_nodes[child.nodeIndex];
            if(childNode.argIndex >= 0)
            {
                if(argLabel.isEmpty())
                {
                    argLabel = "<" + child.name + ">";
                    argDesc = CommandArguments::description(m_args[childNode.argIndex], child.name);
                    nextChainNode = mf_resolveRedirect(child.nodeIndex);
                }
            }
            else if(!child.name.startsWith("minecraft:") && !literalOptions.contains(child.name))
                literalOptions.append(child.name);
        }
    }

    if(!argLabel.isEmpty() || !literalOptions.isEmpty())
    {
        hint.activeIndex = int(hint.tokens.size());
        hint.activeName = !literalOptions.isEmpty() && literalOptions.size() <= 4 && argLabel.isEmpty()
                              ? ("<" + literalOptions.join("|") + ">")
                              : !argLabel.isEmpty() ? argLabel
                              : (command == "gamerule" && input.tokens.size() == 1 ? QStringLiteral("<rule>") : QStringLiteral("<subcommand>"));
        hint.activeDescription = !argLabel.isEmpty() ? argDesc : QStringLiteral("General options");
        hint.tokens.append(hint.activeName);

        int cursor = nextChainNode;
        for(int depth = 0; depth < 2 && cursor >= 0; ++depth)
        {
            const auto& children = m_nodes[cursor].children;
            if(children.isEmpty()) break;
            const bool optional = m_nodes[cursor].executable;
            QString nextName;
            int nextIdx = -1;
            for(const Child& child : children)
                if(m_nodes[child.nodeIndex].argIndex >= 0) { nextName = child.name; nextIdx = mf_resolveRedirect(child.nodeIndex); break; }
            if(nextName.isEmpty()) break;
            hint.tokens.append(optional ? ("[" + nextName + "]") : ("<" + nextName + ">"));
            cursor = nextIdx;
        }
    }
    return hint;
}

QStringList CommandTree::suggest(const QString& arg_input, const QStringList& arg_players) const
{
    return sf_texts(suggestRich(arg_input, arg_players, {}));
}

QStringList CommandTree::fallbackSuggestions(const QString& arg_input,
                                             const QStringList& arg_onlinePlayers,
                                             const QStringList& arg_offlinePlayers)
{
    return sf_texts(fallbackTree().suggestRich(arg_input, arg_onlinePlayers, arg_offlinePlayers));
}

QString CommandTree::complete(const QString& arg_input, const QString& arg_completion, bool arg_appendSpace)
{
    const qsizetype wordStart = arg_input.lastIndexOf(' ') + 1;
    QString head = arg_input.left(wordStart);
    if(wordStart == 0 && arg_input.startsWith('/')) head = "/";
    return head + arg_completion + (arg_appendSpace ? QStringLiteral(" ") : QString());
}

QString CommandTree::ghostSuffix(const QString& arg_input, const QString& arg_suggestion)
{
    if(arg_input.isEmpty() || arg_input.endsWith(' ') || arg_suggestion.isEmpty()) return {};
    const Input input = sf_parse(arg_input);
    if(input.prefix.isEmpty()) return {};
    return arg_suggestion.startsWith(input.prefix, Qt::CaseInsensitive) ? arg_suggestion.mid(input.prefix.size()) : QString();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
int CommandTree::mf_findChild(const QList<Child>& arg_children, const QString& arg_name)
{
    const auto it = std::lower_bound(arg_children.cbegin(), arg_children.cend(), arg_name,
                                     [](const Child& arg_child, const QString& arg_key) { return arg_child.name < arg_key; });
    return (it != arg_children.cend() && it->name == arg_name) ? int(it - arg_children.cbegin()) : -1;
}

int CommandTree::mf_literalChild(const QList<Node>& arg_nodes, const QList<Child>& arg_children, const QString& arg_token)
{
    if(arg_token.isEmpty()) return -1;
    const int direct = mf_findChild(arg_children, arg_token);
    if(direct >= 0 && arg_nodes[arg_children[direct].nodeIndex].argIndex < 0)
        return arg_children[direct].nodeIndex;
    if(!arg_token.contains(':'))
    {
        const int namespaced = mf_findChild(arg_children, "minecraft:" + arg_token);
        if(namespaced >= 0 && arg_nodes[arg_children[namespaced].nodeIndex].argIndex < 0)
            return arg_children[namespaced].nodeIndex;
    }
    return -1;
}

int CommandTree::mf_resolveRedirect(int arg_nodeIndex) const
{
    const int target = m_nodes[arg_nodeIndex].redirect;
    return target >= 0 ? target : arg_nodeIndex;
}

QList<int> CommandTree::mf_walk(const QStringList& arg_tokens, const QString& arg_command) const
{
    QList<int> current = {0};
    for(qsizetype i = 0; i < arg_tokens.size(); ++i)
    {
        QList<int> literalNext, argumentNext;
        for(const int nodeIdx : current)
        {
            const auto& children = m_nodes[nodeIdx].children;
            int literalIdx = mf_literalChild(m_nodes, children, arg_tokens[i]);
            if(literalIdx < 0 && arg_command == "gamerule" && i == 1)
                literalIdx = mf_literalChild(m_nodes, children, CommandMetadata::modernGamerule(arg_tokens[i]));
            if(literalIdx >= 0) { literalNext.append(mf_resolveRedirect(literalIdx)); continue; }
            for(const Child& child : children)
            {
                const Node& childNode = m_nodes[child.nodeIndex];
                if(childNode.argIndex >= 0 && CommandArguments::accepts(m_args[childNode.argIndex], arg_tokens[i]))
                    argumentNext.append(mf_resolveRedirect(child.nodeIndex));
            }
        }
        current = !literalNext.isEmpty() ? literalNext : argumentNext;
        if(current.isEmpty()) return {};
    }
    return current;
}
