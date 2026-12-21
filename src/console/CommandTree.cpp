//---------------------------------------------------------------------------
// Filename: CommandTree.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandTree.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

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
        QStringList tokens;     //Words already finished
        QString prefix;         //Word being typed (empty after trailing space)
    };

    //Console commands may be typed with or without a leading slash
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

    QString sf_literalChild(const QJsonObject& arg_children, const QString& arg_token)
    {
        if(arg_token.isEmpty()) return {};
        if(arg_children.value(arg_token).toObject().value("type").toString() == "literal") return arg_token;

        const QString namespaced = "minecraft:" + arg_token;
        if(!arg_token.contains(':')
           && arg_children.value(namespaced).toObject().value("type").toString() == "literal") return namespaced;
        return {};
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
    const QJsonDocument commands = QJsonDocument::fromJson(arg_commandsJson, &parseError);
    if(!commands.isObject() || !commands.object().value("children").isObject())
    {
        if(argp_error) *argp_error = "commands.json is invalid: " + parseError.errorString();
        return false;
    }

    m_root = commands.object();
    m_registries.clear();

    const QJsonObject registries = QJsonDocument::fromJson(arg_registriesJson).object();
    for(auto it = registries.constBegin(); it != registries.constEnd(); ++it)
    {
        const QStringList entries = it.value().toObject().value("entries").toObject().keys();
        if(!entries.isEmpty()) m_registries.insert(it.key(), entries);
    }
    return true;
}

bool CommandTree::isEmpty() const
{
    return m_root.isEmpty();
}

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
    const QList<QJsonObject> nodes = mf_walk(input.tokens, command);
    if(nodes.isEmpty()) return {};

    const CommandArgumentContext context{arg_onlinePlayers, arg_offlinePlayers, m_registries, input.prefix};
    QList<Suggestion> candidates;
    const bool atRoot = input.tokens.isEmpty();
    const bool namingGamerule = command == "gamerule" && input.tokens.size() == 1;

    for(const QJsonObject& node : nodes)
    {
        const QJsonObject children = node.value("children").toObject();
        for(auto it = children.constBegin(); it != children.constEnd(); ++it)
        {
            const QJsonObject child = it.value().toObject();
            if(child.value("type").toString() == "argument")
            {
                candidates << CommandArguments::candidates(it.key(), child, context);
                continue;
            }

            //Skip "minecraft:rule" when "rule" is also offered
            if(namingGamerule && it.key().startsWith("minecraft:")
               && children.contains(it.key().mid(QStringLiteral("minecraft:").size()))) continue;

            Suggestion item;
            item.text = it.key();
            item.insertText = it.key();
            item.kind = atRoot ? QStringLiteral("command") : QStringLiteral("subcommand");
            item.detail = atRoot ? CommandMetadata::commandDescription(it.key())
                                 : CommandMetadata::literalDescription(it.key(),
                                       namingGamerule ? QStringLiteral("Gamerule") : QStringLiteral("Option"));
            candidates << item;
        }

        if(namingGamerule)
        {
            const QMap<QString, QString>& legacy = CommandMetadata::legacyGamerules();
            for(auto it = legacy.constBegin(); it != legacy.constEnd(); ++it)
            {
                if(!sf_literalChild(children, it.value()).isEmpty())
                {
                    candidates << Suggestion{it.key(), QStringLiteral("subcommand"), QStringLiteral("Gamerule"), it.key(), true};
                }
            }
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
    const QList<QJsonObject> nodes = mf_walk(input.tokens, command);
    if(nodes.isEmpty()) return hint;

    hint.command = input.tokens.first();
    hint.tokens = input.tokens;
    for(const QJsonObject& node : nodes)
    {
        if(node.value("executable").toBool())
        {
            hint.executable = true;
            break;
        }
    }

    //Collect the next parameter slot(s) from the active node(s)
    QStringList literalOptions;
    QString argLabel;
    QString argDesc;
    QJsonObject nextChainNode;

    for(const QJsonObject& node : nodes)
    {
        const QJsonObject children = node.value("children").toObject();
        for(auto it = children.constBegin(); it != children.constEnd(); ++it)
        {
            const QJsonObject child = it.value().toObject();
            if(child.value("type").toString() == "argument")
            {
                if(argLabel.isEmpty())
                {
                    argLabel = "<" + it.key() + ">";
                    argDesc = CommandArguments::description(child, it.key());
                    nextChainNode = mf_resolveRedirect(child);
                }
            }
            else if(!it.key().startsWith("minecraft:"))
            {
                if(!literalOptions.contains(it.key())) literalOptions.append(it.key());
            }
        }
    }

    if(!argLabel.isEmpty() || !literalOptions.isEmpty())
    {
        hint.activeIndex = hint.tokens.size();
        if(!literalOptions.isEmpty() && literalOptions.size() <= 4 && argLabel.isEmpty())
        {
            hint.activeName = "<" + literalOptions.join("|") + ">";
            hint.activeDescription = QStringLiteral("General options");
        }
        else if(!argLabel.isEmpty())
        {
            hint.activeName = argLabel;
            hint.activeDescription = argDesc;
        }
        else
        {
            hint.activeName = (command == "gamerule" && input.tokens.size() == 1)
                                  ? QStringLiteral("<rule>")
                                  : QStringLiteral("<subcommand>");
            hint.activeDescription = QStringLiteral("General options");
        }
        hint.tokens.append(hint.activeName);

        //Preview up to 2 upcoming parameters along the primary argument branch
        QJsonObject cursor = nextChainNode;
        for(int depth = 0; depth < 2 && !cursor.isEmpty(); ++depth)
        {
            const QJsonObject children = cursor.value("children").toObject();
            if(children.isEmpty()) break;

            const bool optional = cursor.value("executable").toBool();
            QString nextName;
            QJsonObject nextObj;
            for(auto it = children.constBegin(); it != children.constEnd(); ++it)
            {
                const QJsonObject child = it.value().toObject();
                if(child.value("type").toString() == "argument")
                {
                    nextName = it.key();
                    nextObj = mf_resolveRedirect(child);
                    break;
                }
            }
            if(nextName.isEmpty()) break;
            hint.tokens.append(optional ? ("[" + nextName + "]") : ("<" + nextName + ">"));
            cursor = nextObj;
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

    if(arg_suggestion.startsWith(input.prefix, Qt::CaseInsensitive))
        return arg_suggestion.mid(input.prefix.size());

    return {};
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QJsonObject CommandTree::mf_resolveRedirect(const QJsonObject& arg_node) const
{
    const QJsonArray redirect = arg_node.value("redirect").toArray();
    if(redirect.isEmpty()) return arg_node;

    QJsonObject node = m_root;
    for(const QJsonValue& step : redirect)
    {
        node = node.value("children").toObject().value(step.toString()).toObject();
        if(node.isEmpty()) return arg_node;
    }
    return node;
}

QList<QJsonObject> CommandTree::mf_walk(const QStringList& arg_tokens, const QString& arg_command) const
{
    QList<QJsonObject> current = {m_root};

    for(qsizetype i = 0; i < arg_tokens.size(); ++i)
    {
        QList<QJsonObject> literalNext;
        QList<QJsonObject> argumentNext;

        for(const QJsonObject& node : current)
        {
            const QJsonObject children = node.value("children").toObject();
            QString literal = sf_literalChild(children, arg_tokens[i]);
            if(literal.isEmpty() && arg_command == "gamerule" && i == 1)
                literal = sf_literalChild(children, CommandMetadata::modernGamerule(arg_tokens[i]));

            if(!literal.isEmpty())
            {
                literalNext.append(mf_resolveRedirect(children.value(literal).toObject()));
                continue;
            }

            for(const QJsonValue& childVal : children)
            {
                const QJsonObject child = childVal.toObject();
                if(child.value("type").toString() == "argument"
                   && CommandArguments::accepts(child, arg_tokens[i]))
                {
                    argumentNext.append(mf_resolveRedirect(child));
                }
            }
        }

        current = !literalNext.isEmpty() ? literalNext : argumentNext;
        if(current.isEmpty()) return {};
    }

    return current;
}
