//---------------------------------------------------------------------------
// Filename: CommandTree.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandTree.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSet>
#include <algorithm>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define MAX_SUGGESTIONS 50

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    //Argument parsers whose values come from a registry
    const QHash<QString, QString> k_registryParsers = {
        {"minecraft:item_stack", "minecraft:item"},
        {"minecraft:item_predicate", "minecraft:item"},
        {"minecraft:block_state", "minecraft:block"},
        {"minecraft:block_predicate", "minecraft:block"},
        {"minecraft:entity_summon", "minecraft:entity_type"},
        {"minecraft:mob_effect", "minecraft:mob_effect"},
        {"minecraft:enchantment", "minecraft:enchantment"},
        {"minecraft:particle", "minecraft:particle_type"},
        {"minecraft:dimension", "minecraft:dimension_type"}
    };

    //Newer versions renamed gamerules to snake_case. Keep the familiar
    //names working by mapping them to the generated ones.
    const QHash<QString, QString> k_legacyGamerules = {
        {"announceAdvancements", "show_advancement_messages"},
        {"blockExplosionDropDecay", "block_explosion_drop_decay"},
        {"commandBlockOutput", "command_block_output"},
        {"commandModificationBlockLimit", "max_block_modifications"},
        {"doDaylightCycle", "advance_time"},
        {"doEntityDrops", "entity_drops"},
        {"doImmediateRespawn", "immediate_respawn"},
        {"doLimitedCrafting", "limited_crafting"},
        {"doMobLoot", "mob_drops"},
        {"doMobSpawning", "spawn_mobs"},
        {"doPatrolSpawning", "spawn_patrols"},
        {"doTileDrops", "block_drops"},
        {"doTraderSpawning", "spawn_wandering_traders"},
        {"doVinesSpread", "spread_vines"},
        {"doWardenSpawning", "spawn_wardens"},
        {"doWeatherCycle", "advance_weather"},
        {"drowningDamage", "drowning_damage"},
        {"enderPearlsVanishOnDeath", "ender_pearls_vanish_on_death"},
        {"fallDamage", "fall_damage"},
        {"fireDamage", "fire_damage"},
        {"forgiveDeadPlayers", "forgive_dead_players"},
        {"freezeDamage", "freeze_damage"},
        {"globalSoundEvents", "global_sound_events"},
        {"keepInventory", "keep_inventory"},
        {"lavaSourceConversion", "lava_source_conversion"},
        {"logAdminCommands", "log_admin_commands"},
        {"maxCommandChainLength", "max_command_sequence_length"},
        {"maxCommandForkCount", "max_command_forks"},
        {"maxEntityCramming", "max_entity_cramming"},
        {"mobExplosionDropDecay", "mob_explosion_drop_decay"},
        {"mobGriefing", "mob_griefing"},
        {"naturalRegeneration", "natural_health_regeneration"},
        {"playersNetherPortalCreativeDelay", "players_nether_portal_creative_delay"},
        {"playersNetherPortalDefaultDelay", "players_nether_portal_default_delay"},
        {"playersSleepingPercentage", "players_sleeping_percentage"},
        {"projectilesCanBreakBlocks", "projectiles_can_break_blocks"},
        {"randomTickSpeed", "random_tick_speed"},
        {"reducedDebugInfo", "reduced_debug_info"},
        {"sendCommandFeedback", "send_command_feedback"},
        {"showDeathMessages", "show_death_messages"},
        {"snowAccumulationHeight", "max_snow_accumulation_height"},
        {"spectatorsGenerateChunks", "spectators_generate_chunks"},
        {"tntExplosionDropDecay", "tnt_explosion_drop_decay"},
        {"universalAnger", "universal_anger"},
        {"waterSourceConversion", "water_source_conversion"}
    };

    const QStringList k_fallbackCommands = {
        "advancement", "ban", "ban-ip", "banlist", "bossbar", "clear", "clone", "data", "datapack",
        "defaultgamemode", "deop", "difficulty", "effect", "enchant", "execute", "experience", "fill",
        "forceload", "function", "gamemode", "gamerule", "give", "help", "item", "kick", "kill", "list",
        "locate", "loot", "me", "msg", "op", "pardon", "pardon-ip", "particle", "place", "playsound",
        "recipe", "reload", "save-all", "save-off", "save-on", "say", "schedule", "scoreboard", "seed",
        "setblock", "setidletimeout", "setworldspawn", "spawnpoint", "spectate", "spreadplayers", "stop",
        "stopsound", "summon", "tag", "team", "teleport", "tell", "tellraw", "time", "title", "tp",
        "trigger", "weather", "whitelist", "worldborder", "xp"
    };

    struct Input
    {
        QStringList tokens;     //Words already finished
        QString prefix;         //Word being typed
    };

    //Console commands may be typed with or without a leading slash
    Input sf_parse(const QString& arg_input)
    {
        QString text = arg_input;
        if(text.startsWith('/')) text.remove(0, 1);

        Input input;
        input.tokens = text.split(' ', Qt::SkipEmptyParts);
        if(!text.isEmpty() && !text.endsWith(' ') && !input.tokens.isEmpty())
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

    QString sf_legacyGamerule(const QString& arg_rule)
    {
        for(auto it = k_legacyGamerules.constBegin(); it != k_legacyGamerules.constEnd(); ++it)
        {
            if(it.key().compare(arg_rule, Qt::CaseInsensitive) == 0) return it.value();
        }
        return {};
    }

    //0: starts with the prefix, 1: a word inside starts with it,
    //2: contains it, -1: no match
    int sf_matchScore(const QString& arg_candidate, const QString& arg_prefix)
    {
        if(arg_prefix.isEmpty()) return 0;

        const QString candidate = arg_candidate.toLower();
        const QString prefix = arg_prefix.toLower();
        if(candidate.startsWith(prefix)) return 0;

        for(qsizetype i = 1; i < arg_candidate.size(); ++i)
        {
            const QChar previous = arg_candidate[i - 1];
            const bool boundary = previous == '_' || previous == '-' || previous == ':' || previous == '.'
                                  || previous == '/' || (arg_candidate[i].isUpper() && previous.isLower());
            if(boundary && candidate.mid(i).startsWith(prefix)) return 1;
        }

        return candidate.contains(prefix) ? 2 : -1;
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

    //Registries only add item/block/entity suggestions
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

QStringList CommandTree::suggest(const QString& arg_input, const QStringList& arg_players) const
{
    if(isEmpty()) return fallbackSuggestions(arg_input);

    const Input input = sf_parse(arg_input);
    const QString command = input.tokens.value(0, input.prefix).toLower();
    QJsonObject node = m_root;

    //Walk the finished words: literals by name, otherwise any argument
    for(qsizetype i = 0; i < input.tokens.size(); ++i)
    {
        const QJsonObject children = node.value("children").toObject();
        QString literal = sf_literalChild(children, input.tokens[i]);
        if(literal.isEmpty() && command == "gamerule" && i == 1)
            literal = sf_literalChild(children, sf_legacyGamerule(input.tokens[i]));

        if(!literal.isEmpty())
        {
            node = mf_resolveRedirect(children.value(literal).toObject());
            continue;
        }

        QJsonObject argument;
        for(const QJsonValue& child : children)
        {
            if(child.toObject().value("type").toString() == "argument")
            {
                argument = child.toObject();
                break;
            }
        }
        if(argument.isEmpty()) return {};
        node = mf_resolveRedirect(argument);
    }

    QStringList candidates;
    const QJsonObject children = node.value("children").toObject();
    const bool namingGamerule = command == "gamerule" && input.tokens.size() == 1;
    for(auto it = children.constBegin(); it != children.constEnd(); ++it)
    {
        const QJsonObject child = it.value().toObject();
        if(child.value("type").toString() == "argument")
        {
            candidates << mf_argumentCandidates(child, arg_players);
            continue;
        }

        //Skip "minecraft:rule" when "rule" is also offered
        if(namingGamerule && it.key().startsWith("minecraft:")
           && children.contains(it.key().mid(QStringLiteral("minecraft:").size()))) continue;
        candidates << it.key();
    }

    if(namingGamerule)
    {
        for(auto it = k_legacyGamerules.constBegin(); it != k_legacyGamerules.constEnd(); ++it)
        {
            if(!sf_literalChild(children, it.value()).isEmpty()) candidates << it.key();
        }
    }

    return mf_rank(candidates, input.prefix);
}

QStringList CommandTree::fallbackSuggestions(const QString& arg_input)
{
    const Input input = sf_parse(arg_input);
    if(!input.tokens.isEmpty()) return {};
    return mf_rank(k_fallbackCommands, input.prefix);
}

QString CommandTree::complete(const QString& arg_input, const QString& arg_completion)
{
    //Keep everything up to the word being typed
    const qsizetype wordStart = arg_input.lastIndexOf(' ') + 1;
    QString head = arg_input.left(wordStart);
    if(wordStart == 0 && arg_input.startsWith('/')) head = "/";
    return head + arg_completion + ' ';
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QJsonObject CommandTree::mf_resolveRedirect(const QJsonObject& arg_node) const
{
    //"msg" redirects to "tell"; one hop covers aliases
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

QStringList CommandTree::mf_argumentCandidates(const QJsonObject& arg_node, const QStringList& arg_players) const
{
    const QString parser = arg_node.value("parser").toString();

    if(parser == "minecraft:gamemode") return {"survival", "creative", "adventure", "spectator"};
    if(parser == "brigadier:bool") return {"true", "false"};
    if(parser == "minecraft:entity" || parser == "minecraft:game_profile")
        return arg_players + QStringList{"@a", "@p", "@r", "@s", "@e"};

    const auto registry = k_registryParsers.constFind(parser);
    if(registry != k_registryParsers.constEnd()) return m_registries.value(registry.value());

    //Coordinates, NBT, text and the like can't be listed
    return {};
}

QStringList CommandTree::mf_rank(const QStringList& arg_candidates, const QString& arg_prefix)
{
    struct Match
    {
        QString text;
        int score;
    };

    QList<Match> matches;
    QSet<QString> seen;
    for(const QString& candidate : arg_candidates)
    {
        const int score = sf_matchScore(candidate, arg_prefix);
        if(score < 0 || seen.contains(candidate)) continue;
        seen.insert(candidate);
        matches.append({candidate, score});
    }

    //Without a prefix keep grammar order; otherwise best matches first
    if(!arg_prefix.isEmpty())
    {
        std::stable_sort(matches.begin(), matches.end(), [](const Match& arg_left, const Match& arg_right)
        {
            if(arg_left.score != arg_right.score) return arg_left.score < arg_right.score;
            return arg_left.text.compare(arg_right.text, Qt::CaseInsensitive) < 0;
        });
    }

    QStringList ranked;
    for(const Match& match : std::as_const(matches))
    {
        if(ranked.size() == MAX_SUGGESTIONS) break;
        ranked.append(match.text);
    }
    return ranked;
}
