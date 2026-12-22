//---------------------------------------------------------------------------
// Filename: CommandArguments.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandArguments.h"
//---------------------------------------------------------------------------

#include <QSet>

#include "src/console/CommandMetadata.h"

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    using Suggestion = CommandTree::Suggestion;

    Suggestion sf_suggestion(const QString& arg_text, const QString& arg_kind, const QString& arg_detail)
    {
        return {arg_text, arg_kind, arg_detail, arg_text, true};
    }

    Suggestion sf_option(const QString& arg_text, const QString& arg_detail)
    {
        return sf_suggestion(arg_text, QStringLiteral("option"), arg_detail);
    }

    Suggestion sf_snippet(const QString& arg_text, const QString& arg_detail)
    {
        return sf_suggestion(arg_text, QStringLiteral("snippet"), arg_detail);
    }

    QList<Suggestion> sf_options(const QStringList& arg_texts, const QString& arg_detail)
    {
        QList<Suggestion> options;
        options.reserve(arg_texts.size());
        for(const QString& text : arg_texts) options << sf_option(text, arg_detail);
        return options;
    }

    const QStringList& sf_gamemodes()
    {
        static const QStringList gamemodes = {"survival", "creative", "adventure", "spectator"};
        return gamemodes;
    }

    //Modern parsers that name their registry in the node's properties
    bool sf_isResourceParser(const QString& arg_parser)
    {
        return arg_parser == "minecraft:resource" || arg_parser == "minecraft:resource_key"
               || arg_parser == "minecraft:resource_or_tag" || arg_parser == "minecraft:resource_or_tag_key";
    }

    //Namespaced registry the argument's values come from; empty when none
    QString sf_registryOf(const QJsonObject& arg_node)
    {
        const QString parser = arg_node.value("parser").toString();
        if(!sf_isResourceParser(parser)) return CommandMetadata::parserRegistry(parser);

        QString registry = arg_node.value("properties").toObject().value("registry").toString();
        if(!registry.contains(':') && !registry.isEmpty()) registry.prepend("minecraft:");
        return registry;
    }

    bool sf_isPlayerParser(const QString& arg_parser)
    {
        return arg_parser == "minecraft:entity" || arg_parser == "minecraft:game_profile"
               || arg_parser == "minecraft:score_holder";
    }

    QList<Suggestion> sf_playerCandidates(const QJsonObject& arg_node, const CommandArgumentContext& arg_context)
    {
        QList<Suggestion> out;
        QSet<QString> onlineLower;
        for(const QString& player : arg_context.onlinePlayers)
        {
            if(player.trimmed().isEmpty()) continue;
            onlineLower.insert(player.toLower());
            out << sf_suggestion(player, QStringLiteral("player"), QStringLiteral("Online"));
        }

        for(const QString& offline : arg_context.offlinePlayers)
        {
            if(offline.trimmed().isEmpty() || onlineLower.contains(offline.toLower())) continue;
            out << sf_suggestion(offline, QStringLiteral("offline"), QStringLiteral("Offline"));
        }

        const QJsonObject props = arg_node.value("properties").toObject();
        const bool playersOnly = arg_node.value("parser").toString() == "minecraft:game_profile"
                                 || props.value("type").toString() == "players";
        const bool singleOnly = props.value("amount").toString() == "single";

        QStringList selectors;
        if(singleOnly) selectors = {"@p", "@r", "@s"};
        else if(playersOnly) selectors = {"@a", "@p", "@r", "@s"};
        else selectors = {"@a", "@p", "@r", "@s", "@e"};

        for(const QString& selector : std::as_const(selectors))
            out << sf_suggestion(selector, QStringLiteral("selector"), CommandMetadata::selectorDescription(selector));
        return out;
    }

    //Typical amounts, chosen by what the argument is called
    QList<Suggestion> sf_integerCandidates(const QString& arg_name)
    {
        const QString lower = arg_name.toLower();
        if(lower.contains("count") || lower.contains("amount"))
            return {sf_snippet("1", QStringLiteral("Single item")),
                    sf_snippet("16", QStringLiteral("Quarter stack")),
                    sf_snippet("64", QStringLiteral("Full stack"))};
        if(lower.contains("second") || lower.contains("duration"))
            return {sf_snippet("30", QStringLiteral("30 seconds")),
                    sf_snippet("60", QStringLiteral("1 minute")),
                    sf_snippet("300", QStringLiteral("5 minutes"))};
        if(lower.contains("level") || lower.contains("amplifier"))
            return {sf_snippet("1", QStringLiteral("Level 1")),
                    sf_snippet("2", QStringLiteral("Level 2")),
                    sf_snippet("5", QStringLiteral("Level 5"))};
        return {};
    }

    QList<Suggestion> sf_registryCandidates(const QString& arg_registry, const CommandArgumentContext& arg_context)
    {
        const QStringList entries = arg_context.registries.value(arg_registry);
        if(entries.isEmpty()) return {};

        const QString label = CommandMetadata::registryLabel(arg_registry, QStringLiteral("Resource"));
        QList<Suggestion> out;
        QSet<QString> emitted;

        //When prefix is empty, bubble popular/general entries to the top
        if(arg_context.prefix.isEmpty())
        {
            const QSet<QString> entrySet(entries.cbegin(), entries.cend());
            for(const QString& popular : CommandMetadata::popularEntries(arg_registry))
            {
                if(!entrySet.contains(popular)) continue;
                emitted.insert(popular);
                out << sf_suggestion(popular, QStringLiteral("registry"), label);
            }
        }

        for(const QString& entry : entries)
        {
            if(!emitted.contains(entry)) out << sf_suggestion(entry, QStringLiteral("registry"), label);
        }
        return out;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool CommandArguments::accepts(const QJsonObject& arg_node, const QString& arg_token)
{
    const QString parser = arg_node.value("parser").toString();
    if(parser == "brigadier:bool")
        return arg_token.compare("true", Qt::CaseInsensitive) == 0
               || arg_token.compare("false", Qt::CaseInsensitive) == 0;
    if(parser == "minecraft:gamemode") return sf_gamemodes().contains(arg_token.toLower());
    if(parser == "brigadier:integer")
    {
        bool ok = false;
        arg_token.toInt(&ok);
        return ok;
    }
    if(parser == "brigadier:float" || parser == "brigadier:double")
    {
        bool ok = false;
        arg_token.toDouble(&ok);
        return ok;
    }
    return true;
}

QString CommandArguments::description(const QJsonObject& arg_node, const QString& arg_name)
{
    const QString parser = arg_node.value("parser").toString();
    const QJsonObject props = arg_node.value("properties").toObject();

    if(parser == "minecraft:entity")
        return props.value("type").toString() == "players"
                   ? QStringLiteral("Players & selectors")
                   : QStringLiteral("Players, entities & selectors");
    if(parser == "minecraft:game_profile") return QStringLiteral("Player name");
    if(parser == "minecraft:score_holder") return QStringLiteral("Player or score holder");
    if(parser == "minecraft:gamemode") return QStringLiteral("Gamemode");
    if(parser == "brigadier:bool") return QStringLiteral("Boolean (true / false)");
    if(parser == "brigadier:integer") return QStringLiteral("Whole number");
    if(parser == "brigadier:float" || parser == "brigadier:double") return QStringLiteral("Number");
    if(parser == "minecraft:vec3" || parser == "minecraft:block_pos") return QStringLiteral("Coordinates (x y z)");
    if(parser == "minecraft:vec2" || parser == "minecraft:column_pos") return QStringLiteral("Coordinates (x z)");
    if(parser == "minecraft:rotation") return QStringLiteral("Rotation (yaw pitch)");
    if(parser == "minecraft:time") return QStringLiteral("Time duration");
    if(parser == "minecraft:color") return QStringLiteral("Color");
    if(parser == "minecraft:message" || parser == "brigadier:string") return QStringLiteral("Text");
    if(sf_isResourceParser(parser))
        return CommandMetadata::registryLabel(sf_registryOf(arg_node), QStringLiteral("Resource ID"));

    const QString registry = CommandMetadata::parserRegistry(parser);
    if(!registry.isEmpty()) return CommandMetadata::registryLabel(registry, QStringLiteral("ID"));

    return arg_name.isEmpty() ? QStringLiteral("Argument") : arg_name;
}

QList<CommandTree::Suggestion> CommandArguments::candidates(const QString& arg_name,
                                                            const QJsonObject& arg_node,
                                                            const CommandArgumentContext& arg_context)
{
    const QString parser = arg_node.value("parser").toString();

    if(parser == "minecraft:gamemode")
    {
        QList<Suggestion> modes;
        for(const QString& mode : sf_gamemodes()) modes << sf_option(mode, CommandMetadata::literalDescription(mode));
        return modes;
    }

    if(parser == "brigadier:bool")
        return {sf_option("true", QStringLiteral("Enabled")), sf_option("false", QStringLiteral("Disabled"))};

    if(sf_isPlayerParser(parser)) return sf_playerCandidates(arg_node, arg_context);

    if(parser == "minecraft:color")
        return sf_options({"white", "gold", "green", "red", "aqua", "yellow", "blue", "gray",
                           "dark_green", "dark_red", "dark_aqua", "dark_blue", "dark_purple",
                           "dark_gray", "light_purple", "black", "reset"}, QStringLiteral("Color"));

    if(parser == "minecraft:scoreboard_slot")
        return sf_options({"sidebar", "list", "below_name"}, QStringLiteral("Display slot"));

    if(parser == "minecraft:entity_anchor")
        return {sf_option("eyes", QStringLiteral("Eye level")), sf_option("feet", QStringLiteral("Feet position"))};

    if(parser == "minecraft:heightmap")
        return sf_options({"world_surface", "motion_blocking", "motion_blocking_no_leaves", "ocean_floor"},
                          QStringLiteral("Heightmap"));

    if(parser == "minecraft:swizzle")
        return sf_options({"x", "y", "z", "xy", "xz", "yz", "xyz"}, QStringLiteral("Axes"));

    if(parser == "minecraft:item_slot" || parser == "minecraft:item_slots")
        return sf_options({"weapon.mainhand", "weapon.offhand", "armor.head", "armor.chest",
                           "armor.legs", "armor.feet", "hotbar.0", "hotbar.1", "hotbar.2"}, QStringLiteral("Slot"));

    if(parser == "minecraft:vec3" || parser == "minecraft:block_pos")
        return {sf_snippet("~ ~ ~", QStringLiteral("Current position")),
                sf_snippet("0 64 0", QStringLiteral("World origin"))};

    if(parser == "minecraft:vec2" || parser == "minecraft:column_pos" || parser == "minecraft:rotation")
        return {sf_snippet("~ ~", QStringLiteral("Relative (x z)"))};

    if(parser == "minecraft:time")
        return {sf_snippet("1d", QStringLiteral("1 in-game day")),
                sf_snippet("60s", QStringLiteral("60 seconds")),
                sf_snippet("1000", QStringLiteral("1000 ticks"))};

    if(parser == "brigadier:integer" && arg_context.prefix.isEmpty()) return sf_integerCandidates(arg_name);

    const QString registry = sf_registryOf(arg_node);
    return registry.isEmpty() ? QList<Suggestion>() : sf_registryCandidates(registry, arg_context);
}
