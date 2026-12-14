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
// Internal Helpers & Built-In Metadata
//---------------------------------------------------------------------------
namespace
{
    //Legacy parser names whose values come from a registry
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

    const QHash<QString, QString> k_registryLabels = {
        {"minecraft:item", "Item"},
        {"minecraft:block", "Block"},
        {"minecraft:entity_type", "Entity"},
        {"minecraft:mob_effect", "Effect"},
        {"minecraft:enchantment", "Enchantment"},
        {"minecraft:particle_type", "Particle"},
        {"minecraft:dimension_type", "Dimension"},
        {"minecraft:attribute", "Attribute"},
        {"minecraft:sound_event", "Sound"},
        {"minecraft:worldgen/biome", "Biome"},
        {"minecraft:worldgen/structure", "Structure"}
    };

    //Common items/effects/entities bubbled to the top when prefix is empty
    const QHash<QString, QStringList> k_popularRegistryEntries = {
        {"minecraft:item", {
            "minecraft:diamond", "minecraft:diamond_sword", "minecraft:diamond_pickaxe",
            "minecraft:netherite_ingot", "minecraft:iron_ingot", "minecraft:gold_ingot",
            "minecraft:golden_apple", "minecraft:enchanted_golden_apple", "minecraft:cooked_beef",
            "minecraft:torch", "minecraft:ender_pearl", "minecraft:elytra",
            "minecraft:firework_rocket", "minecraft:oak_log", "minecraft:cobblestone",
            "minecraft:command_block", "minecraft:barrier"
        }},
        {"minecraft:mob_effect", {
            "minecraft:speed", "minecraft:haste", "minecraft:strength", "minecraft:regeneration",
            "minecraft:resistance", "minecraft:fire_resistance", "minecraft:night_vision",
            "minecraft:invisibility", "minecraft:water_breathing", "minecraft:slow_falling",
            "minecraft:saturation", "minecraft:glowing", "minecraft:instant_health"
        }},
        {"minecraft:entity_type", {
            "minecraft:zombie", "minecraft:skeleton", "minecraft:creeper", "minecraft:spider",
            "minecraft:enderman", "minecraft:villager", "minecraft:iron_golem", "minecraft:wolf",
            "minecraft:horse", "minecraft:cow", "minecraft:pig", "minecraft:sheep",
            "minecraft:chicken", "minecraft:ender_dragon", "minecraft:wither",
            "minecraft:warden", "minecraft:lightning_bolt"
        }},
        {"minecraft:enchantment", {
            "minecraft:mending", "minecraft:unbreaking", "minecraft:sharpness", "minecraft:efficiency",
            "minecraft:fortune", "minecraft:silk_touch", "minecraft:protection", "minecraft:looting",
            "minecraft:feather_falling", "minecraft:power", "minecraft:infinity", "minecraft:fire_aspect"
        }}
    };

    const QHash<QString, QString> k_commandDescriptions = {
        {"ban", "Ban a player"},
        {"ban-ip", "Ban an IP address"},
        {"banlist", "View ban list"},
        {"clear", "Clear player inventory"},
        {"defaultgamemode", "Set default gamemode"},
        {"deop", "Revoke operator status"},
        {"difficulty", "Set world difficulty"},
        {"effect", "Add or clear status effects"},
        {"enchant", "Enchant held item"},
        {"execute", "Run conditional command"},
        {"experience", "Give or query XP"},
        {"fill", "Fill a region with blocks"},
        {"gamemode", "Change player gamemode"},
        {"gamerule", "View or set a game rule"},
        {"give", "Give items to a player"},
        {"help", "Show command help"},
        {"kick", "Disconnect a player"},
        {"kill", "Kill entities or players"},
        {"list", "List online players"},
        {"locate", "Find structure or biome"},
        {"msg", "Send private message"},
        {"op", "Grant operator status"},
        {"pardon", "Unban a player"},
        {"pardon-ip", "Unban an IP address"},
        {"reload", "Reload datapacks"},
        {"save-all", "Save the world now"},
        {"save-off", "Disable automatic saves"},
        {"save-on", "Enable automatic saves"},
        {"say", "Broadcast chat message"},
        {"scoreboard", "Manage scoreboards"},
        {"seed", "Show world seed"},
        {"setblock", "Place a single block"},
        {"setworldspawn", "Set world spawn point"},
        {"spawnpoint", "Set player spawn point"},
        {"spectate", "Spectate an entity"},
        {"stop", "Gracefully stop server"},
        {"summon", "Spawn an entity"},
        {"tag", "Manage entity tags"},
        {"team", "Manage teams"},
        {"teleport", "Teleport players or entities"},
        {"tell", "Send private message"},
        {"tellraw", "Send JSON chat message"},
        {"time", "Query or set world time"},
        {"title", "Show screen title"},
        {"tp", "Teleport players or entities"},
        {"weather", "Change world weather"},
        {"whitelist", "Manage server whitelist"},
        {"worldborder", "Configure world border"},
        {"xp", "Give or query XP"}
    };

    const QHash<QString, QString> k_literalDescriptions = {
        {"survival", "Standard survival mode"},
        {"creative", "Unlimited resources & flight"},
        {"adventure", "Restricted block breaking"},
        {"spectator", "Fly through blocks & observe"},
        {"peaceful", "No hostile mobs"},
        {"easy", "Reduced mob damage"},
        {"normal", "Standard challenge"},
        {"hard", "Maximum mob damage"},
        {"clear", "Clear skies"},
        {"rain", "Rain or snow"},
        {"thunder", "Thunderstorm"},
        {"day", "Morning (1000)"},
        {"noon", "Midday (6000)"},
        {"night", "Nightfall (13000)"},
        {"midnight", "Midnight (18000)"},
        {"true", "Enabled"},
        {"false", "Disabled"},
        {"on", "Enable"},
        {"off", "Disable"}
    };

    const QHash<QString, QString> k_selectorDescriptions = {
        {"@a", "All players"},
        {"@p", "Nearest player"},
        {"@r", "Random player"},
        {"@s", "Command executor"},
        {"@e", "All entities"}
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

    struct Input
    {
        QStringList tokens;     //Words already finished
        QString prefix;         //Word being typed (empty after trailing space)
        bool hasTrailingSpace = false;
    };

    //Console commands may be typed with or without a leading slash
    Input sf_parse(const QString& arg_input)
    {
        QString text = arg_input;
        if(text.startsWith('/')) text.remove(0, 1);

        Input input;
        input.hasTrailingSpace = text.endsWith(' ');
        input.tokens = text.split(' ', Qt::SkipEmptyParts);
        if(!text.isEmpty() && !input.hasTrailingSpace && !input.tokens.isEmpty())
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

    //0: starts with prefix (or minecraft:<prefix>), 1: word boundary match,
    //2: contains prefix, -1: no match
    int sf_matchScore(const QString& arg_candidate, const QString& arg_prefix)
    {
        if(arg_prefix.isEmpty()) return 0;

        const QString candidate = arg_candidate.toLower();
        const QString prefix = arg_prefix.toLower();
        if(candidate.startsWith(prefix)) return 0;
        if(!prefix.contains(':') && candidate.startsWith("minecraft:" + prefix)) return 0;

        for(qsizetype i = 1; i < arg_candidate.size(); ++i)
        {
            const QChar previous = arg_candidate[i - 1];
            const bool boundary = previous == '_' || previous == '-' || previous == ':' || previous == '.'
                                  || previous == '/' || (arg_candidate[i].isUpper() && previous.isLower());
            if(boundary && candidate.mid(i).startsWith(prefix)) return 1;
        }

        return candidate.contains(prefix) ? 2 : -1;
    }

    bool sf_tokenMatchesArgument(const QJsonObject& arg_node, const QString& arg_token)
    {
        const QString parser = arg_node.value("parser").toString();
        if(parser == "brigadier:bool")
            return arg_token.compare("true", Qt::CaseInsensitive) == 0
                   || arg_token.compare("false", Qt::CaseInsensitive) == 0;
        if(parser == "minecraft:gamemode")
        {
            static const QSet<QString> modes = {"survival", "creative", "adventure", "spectator"};
            return modes.contains(arg_token.toLower());
        }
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

    QString sf_parserDescription(const QJsonObject& arg_node, const QString& arg_name)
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
        if(parser == "minecraft:resource" || parser == "minecraft:resource_key"
           || parser == "minecraft:resource_or_tag" || parser == "minecraft:resource_or_tag_key")
        {
            QString reg = props.value("registry").toString();
            if(!reg.contains(':') && !reg.isEmpty()) reg.prepend("minecraft:");
            return k_registryLabels.value(reg, QStringLiteral("Resource ID"));
        }

        const auto regIt = k_registryParsers.constFind(parser);
        if(regIt != k_registryParsers.constEnd())
            return k_registryLabels.value(regIt.value(), QStringLiteral("ID"));

        return arg_name.isEmpty() ? QStringLiteral("Argument") : arg_name;
    }

    //Constructs a rich built-in Brigadier JSON tree + common registries so
    //smart parameter autofill works immediately offline or while generating.
    QJsonObject sf_lit(const QJsonObject& arg_children = {}, bool arg_executable = false)
    {
        QJsonObject obj{{"type", "literal"}};
        if(arg_executable) obj.insert("executable", true);
        if(!arg_children.isEmpty()) obj.insert("children", arg_children);
        return obj;
    }

    QJsonObject sf_arg(const QString& arg_parser,
                       const QJsonObject& arg_children = {},
                       bool arg_executable = false,
                       const QJsonObject& arg_props = {})
    {
        QJsonObject obj{{"type", "argument"}, {"parser", arg_parser}};
        if(arg_executable) obj.insert("executable", true);
        if(!arg_props.isEmpty()) obj.insert("properties", arg_props);
        if(!arg_children.isEmpty()) obj.insert("children", arg_children);
        return obj;
    }

    QJsonObject sf_redirect(const QString& arg_target)
    {
        return QJsonObject{{"type", "literal"}, {"redirect", QJsonArray{arg_target}}};
    }

    QJsonObject sf_literalGroup(const QStringList& arg_names,
                                const QJsonObject& arg_childChildren = {},
                                bool arg_executable = true)
    {
        QJsonObject children;
        for(const QString& name : arg_names)
            children.insert(name, sf_lit(arg_childChildren, arg_executable));
        return children;
    }

    CommandTree sf_buildFallbackTree()
    {
        const QJsonObject playersProps{{"amount", "multiple"}, {"type", "players"}};
        const QJsonObject singlePlayerProps{{"amount", "single"}, {"type", "players"}};
        const QJsonObject entitiesProps{{"amount", "multiple"}, {"type", "entities"}};
        const QJsonObject singleEntityProps{{"amount", "single"}, {"type", "entities"}};
        const QJsonObject effectReg{{"registry", "minecraft:mob_effect"}};
        const QJsonObject enchantReg{{"registry", "minecraft:enchantment"}};
        const QJsonObject entityReg{{"registry", "minecraft:entity_type"}};

        QJsonObject commands;

        //Player management
        commands.insert("op", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}}));
        commands.insert("deop", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}}));
        commands.insert("kick", sf_lit({{"targets", sf_arg("minecraft:entity", {{"reason", sf_arg("minecraft:message", {}, true)}}, true, playersProps)}}));
        commands.insert("ban", sf_lit({{"targets", sf_arg("minecraft:game_profile", {{"reason", sf_arg("minecraft:message", {}, true)}}, true)}}));
        commands.insert("ban-ip", sf_lit({{"target", sf_arg("brigadier:string", {{"reason", sf_arg("minecraft:message", {}, true)}}, true)}}));
        commands.insert("banlist", sf_lit(sf_literalGroup({"ips", "players"}), true));
        commands.insert("pardon", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}}));
        commands.insert("pardon-ip", sf_lit({{"target", sf_arg("brigadier:string", {}, true)}}));
        commands.insert("whitelist", sf_lit({
            {"add", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}})},
            {"remove", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}})},
            {"list", sf_lit({}, true)},
            {"on", sf_lit({}, true)},
            {"off", sf_lit({}, true)},
            {"reload", sf_lit({}, true)}
        }));

        //Gameplay & world state
        commands.insert("gamemode", sf_lit({
            {"gamemode", sf_arg("minecraft:gamemode", {
                {"target", sf_arg("minecraft:entity", {}, true, playersProps)}
            }, true)}
        }));
        commands.insert("defaultgamemode", sf_lit({{"gamemode", sf_arg("minecraft:gamemode", {}, true)}}));
        commands.insert("difficulty", sf_lit(sf_literalGroup({"peaceful", "easy", "normal", "hard"}), true));
        commands.insert("weather", sf_lit({
            {"clear", sf_lit({{"duration", sf_arg("minecraft:time", {}, true)}}, true)},
            {"rain", sf_lit({{"duration", sf_arg("minecraft:time", {}, true)}}, true)},
            {"thunder", sf_lit({{"duration", sf_arg("minecraft:time", {}, true)}}, true)}
        }));
        commands.insert("time", sf_lit({
            {"set", sf_lit({
                {"day", sf_lit({}, true)},
                {"noon", sf_lit({}, true)},
                {"night", sf_lit({}, true)},
                {"midnight", sf_lit({}, true)},
                {"time", sf_arg("minecraft:time", {}, true)}
            })},
            {"add", sf_lit({{"time", sf_arg("minecraft:time", {}, true)}})},
            {"query", sf_lit(sf_literalGroup({"daytime", "gametime", "day"}))}
        }));

        //Gamerules
        QJsonObject gameruleChildren;
        const QJsonObject boolVal{{"value", sf_arg("brigadier:bool", {}, true)}};
        for(auto it = k_legacyGamerules.constBegin(); it != k_legacyGamerules.constEnd(); ++it)
            gameruleChildren.insert(it.value(), sf_lit(boolVal, true));
        commands.insert("gamerule", sf_lit(gameruleChildren));

        //Items, effects, enchantments, XP
        commands.insert("give", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"item", sf_arg("minecraft:item_stack", {
                    {"count", sf_arg("brigadier:integer", {}, true)}
                }, true)}
            }, false, playersProps)}
        }));
        commands.insert("clear", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"item", sf_arg("minecraft:item_predicate", {
                    {"maxCount", sf_arg("brigadier:integer", {}, true)}
                }, true)}
            }, true, playersProps)}
        }, true));
        commands.insert("effect", sf_lit({
            {"give", sf_lit({
                {"targets", sf_arg("minecraft:entity", {
                    {"effect", sf_arg("minecraft:resource", {
                        {"seconds", sf_arg("brigadier:integer", {
                            {"amplifier", sf_arg("brigadier:integer", {
                                {"hideParticles", sf_arg("brigadier:bool", {}, true)}
                            }, true)}
                        }, true)},
                        {"infinite", sf_lit({
                            {"amplifier", sf_arg("brigadier:integer", {
                                {"hideParticles", sf_arg("brigadier:bool", {}, true)}
                            }, true)}
                        }, true)}
                    }, true, effectReg)}
                }, false, entitiesProps)}
            })},
            {"clear", sf_lit({
                {"targets", sf_arg("minecraft:entity", {
                    {"effect", sf_arg("minecraft:resource", {}, true, effectReg)}
                }, true, entitiesProps)}
            }, true)}
        }));
        commands.insert("enchant", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"enchantment", sf_arg("minecraft:resource", {
                    {"level", sf_arg("brigadier:integer", {}, true)}
                }, true, enchantReg)}
            }, false, entitiesProps)}
        }));
        const QJsonObject xpUnits = sf_literalGroup({"levels", "points"});
        commands.insert("experience", sf_lit({
            {"add", sf_lit({{"targets", sf_arg("minecraft:entity", {{"amount", sf_arg("brigadier:integer", xpUnits, true)}}, false, playersProps)}})},
            {"set", sf_lit({{"targets", sf_arg("minecraft:entity", {{"amount", sf_arg("brigadier:integer", xpUnits, true)}}, false, playersProps)}})},
            {"query", sf_lit({{"targets", sf_arg("minecraft:entity", xpUnits, false, singlePlayerProps)}})}
        }));
        commands.insert("xp", sf_redirect("experience"));

        //Teleport & entities
        commands.insert("teleport", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"destination", sf_arg("minecraft:entity", {}, true, singleEntityProps)},
                {"location", sf_arg("minecraft:vec3", {}, true)}
            }, false, entitiesProps)},
            {"location", sf_arg("minecraft:vec3", {}, true)}
        }));
        commands.insert("tp", sf_redirect("teleport"));
        commands.insert("kill", sf_lit({{"targets", sf_arg("minecraft:entity", {}, true, entitiesProps)}}, true));
        commands.insert("summon", sf_lit({
            {"entity", sf_arg("minecraft:resource", {
                {"pos", sf_arg("minecraft:vec3", {}, true)}
            }, true, entityReg)}
        }));
        commands.insert("spectate", sf_lit({
            {"target", sf_arg("minecraft:entity", {
                {"player", sf_arg("minecraft:entity", {}, true, singlePlayerProps)}
            }, true, singleEntityProps)}
        }, true));
        commands.insert("spawnpoint", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"pos", sf_arg("minecraft:block_pos", {}, true)}
            }, true, playersProps)}
        }, true));
        commands.insert("setworldspawn", sf_lit({{"pos", sf_arg("minecraft:block_pos", {}, true)}}, true));

        //Messaging & titles
        commands.insert("say", sf_lit({{"message", sf_arg("minecraft:message", {}, true)}}));
        commands.insert("me", sf_lit({{"action", sf_arg("minecraft:message", {}, true)}}));
        commands.insert("tell", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"message", sf_arg("minecraft:message", {}, true)}
            }, false, playersProps)}
        }));
        commands.insert("msg", sf_redirect("tell"));
        commands.insert("w", sf_redirect("tell"));
        commands.insert("tellraw", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"message", sf_arg("brigadier:string", {}, true)}
            }, false, playersProps)}
        }));
        commands.insert("title", sf_lit({
            {"targets", sf_arg("minecraft:entity", sf_literalGroup({"clear", "reset", "title", "subtitle", "actionbar", "times"}), false, playersProps)}
        }));

        //Server admin & misc commands
        commands.insert("list", sf_lit({{"uuids", sf_lit({}, true)}}, true));
        commands.insert("stop", sf_lit({}, true));
        commands.insert("save-all", sf_lit({{"flush", sf_lit({}, true)}}, true));
        commands.insert("save-on", sf_lit({}, true));
        commands.insert("save-off", sf_lit({}, true));
        commands.insert("reload", sf_lit({}, true));
        commands.insert("seed", sf_lit({}, true));
        commands.insert("help", sf_lit({{"command", sf_arg("brigadier:string", {}, true)}}, true));
        commands.insert("setidletimeout", sf_lit({{"minutes", sf_arg("brigadier:integer", {}, true)}}));
        commands.insert("advancement", sf_lit(sf_literalGroup({"grant", "revoke"}, {
            {"targets", sf_arg("minecraft:entity", sf_literalGroup({"everything", "only", "from", "through", "until"}), false, playersProps)}
        }, false)));
        commands.insert("bossbar", sf_lit(sf_literalGroup({"add", "get", "list", "remove", "set"})));
        commands.insert("clone", sf_lit({{"begin", sf_arg("minecraft:block_pos")}}));
        commands.insert("data", sf_lit(sf_literalGroup({"get", "merge", "modify", "remove"}, sf_literalGroup({"block", "entity", "storage"}, {}, false), false)));
        commands.insert("datapack", sf_lit(sf_literalGroup({"disable", "enable", "list"})));
        commands.insert("execute", sf_lit(sf_literalGroup({"align", "anchored", "as", "at", "facing", "if", "in", "on", "positioned", "rotated", "run", "store", "unless"}, {}, false)));
        commands.insert("fill", sf_lit({{"from", sf_arg("minecraft:block_pos", {{"to", sf_arg("minecraft:block_pos", {{"block", sf_arg("minecraft:block_state", {}, true)}})}}, false)}}));
        commands.insert("forceload", sf_lit(sf_literalGroup({"add", "remove", "query"})));
        commands.insert("function", sf_lit({{"name", sf_arg("brigadier:string", {}, true)}}));
        commands.insert("item", sf_lit(sf_literalGroup({"modify", "replace"}, {}, false)));
        commands.insert("locate", sf_lit(sf_literalGroup({"structure", "biome", "poi"}, {}, false)));
        commands.insert("loot", sf_lit(sf_literalGroup({"give", "insert", "spawn", "replace"}, {}, false)));
        commands.insert("particle", sf_lit({{"name", sf_arg("minecraft:particle", {}, true)}}));
        commands.insert("place", sf_lit(sf_literalGroup({"feature", "jigsaw", "structure", "template"}, {}, false)));
        commands.insert("playsound", sf_lit({{"sound", sf_arg("brigadier:string")}}));
        commands.insert("recipe", sf_lit(sf_literalGroup({"give", "take"}, {{"targets", sf_arg("minecraft:entity", {}, false, playersProps)}}, false)));
        commands.insert("schedule", sf_lit(sf_literalGroup({"function", "clear"}, {}, false)));
        commands.insert("scoreboard", sf_lit(sf_literalGroup({"objectives", "players"}, {}, false)));
        commands.insert("setblock", sf_lit({{"pos", sf_arg("minecraft:block_pos", {{"block", sf_arg("minecraft:block_state", {}, true)}})}}));
        commands.insert("spreadplayers", sf_lit({{"center", sf_arg("minecraft:vec2")}}));
        commands.insert("stopsound", sf_lit({{"targets", sf_arg("minecraft:entity", {}, true, playersProps)}}));
        commands.insert("tag", sf_lit({{"targets", sf_arg("minecraft:entity", sf_literalGroup({"add", "list", "remove"}), false, entitiesProps)}}));
        commands.insert("team", sf_lit(sf_literalGroup({"list", "add", "remove", "empty", "join", "leave", "modify"})));
        commands.insert("trigger", sf_lit({{"objective", sf_arg("brigadier:string", {}, true)}}));
        commands.insert("worldborder", sf_lit(sf_literalGroup({"add", "center", "damage", "get", "set", "warning"})));

        const QJsonObject root{{"type", "root"}, {"children", commands}};

        auto makeRegistry = [](const QStringList& arg_entries) {
            QJsonObject entries;
            for(const QString& e : arg_entries) entries.insert(e, QJsonObject{});
            return QJsonObject{{"entries", entries}};
        };

        QJsonObject registries;
        registries.insert("minecraft:item", makeRegistry(k_popularRegistryEntries.value("minecraft:item") + QStringList{
            "minecraft:apple", "minecraft:arrow", "minecraft:bow", "minecraft:bread",
            "minecraft:chest", "minecraft:coal", "minecraft:crafting_table", "minecraft:diamond_axe",
            "minecraft:diamond_boots", "minecraft:diamond_chestplate", "minecraft:diamond_helmet",
            "minecraft:diamond_leggings", "minecraft:emerald", "minecraft:ender_chest",
            "minecraft:experience_bottle", "minecraft:flint_and_steel", "minecraft:furnace",
            "minecraft:glass", "minecraft:glowstone", "minecraft:iron_pickaxe", "minecraft:iron_sword",
            "minecraft:lapis_lazuli", "minecraft:lava_bucket", "minecraft:netherite_pickaxe",
            "minecraft:netherite_sword", "minecraft:obsidian", "minecraft:redstone",
            "minecraft:saddle", "minecraft:shield", "minecraft:shulker_box", "minecraft:stone",
            "minecraft:tnt", "minecraft:totem_of_undying", "minecraft:trident", "minecraft:water_bucket"
        }));
        registries.insert("minecraft:block", makeRegistry({
            "minecraft:air", "minecraft:stone", "minecraft:cobblestone", "minecraft:dirt",
            "minecraft:grass_block", "minecraft:oak_planks", "minecraft:oak_log", "minecraft:glass",
            "minecraft:water", "minecraft:lava", "minecraft:sand", "minecraft:gravel",
            "minecraft:bedrock", "minecraft:obsidian", "minecraft:glowstone", "minecraft:torch",
            "minecraft:chest", "minecraft:crafting_table", "minecraft:furnace", "minecraft:tnt",
            "minecraft:diamond_block", "minecraft:iron_block", "minecraft:gold_block", "minecraft:emerald_block"
        }));
        registries.insert("minecraft:mob_effect", makeRegistry(k_popularRegistryEntries.value("minecraft:mob_effect") + QStringList{
            "minecraft:slowness", "minecraft:mining_fatigue", "minecraft:instant_damage",
            "minecraft:jump_boost", "minecraft:nausea", "minecraft:blindness", "minecraft:hunger",
            "minecraft:weakness", "minecraft:poison", "minecraft:wither", "minecraft:health_boost",
            "minecraft:absorption", "minecraft:levitation", "minecraft:luck", "minecraft:unluck",
            "minecraft:conduit_power", "minecraft:dolphins_grace", "minecraft:bad_omen",
            "minecraft:hero_of_the_village", "minecraft:darkness"
        }));
        registries.insert("minecraft:enchantment", makeRegistry(k_popularRegistryEntries.value("minecraft:enchantment") + QStringList{
            "minecraft:aqua_affinity", "minecraft:bane_of_arthropods", "minecraft:blast_protection",
            "minecraft:channeling", "minecraft:depth_strider", "minecraft:fire_protection",
            "minecraft:flame", "minecraft:frost_walker", "minecraft:impaling", "minecraft:knockback",
            "minecraft:loyalty", "minecraft:luck_of_the_sea", "minecraft:lure", "minecraft:multishot",
            "minecraft:piercing", "minecraft:projectile_protection", "minecraft:punch",
            "minecraft:quick_charge", "minecraft:respiration", "minecraft:riptide",
            "minecraft:smite", "minecraft:soul_speed", "minecraft:sweeping_edge",
            "minecraft:swift_sneak", "minecraft:thorns"
        }));
        registries.insert("minecraft:entity_type", makeRegistry(k_popularRegistryEntries.value("minecraft:entity_type") + QStringList{
            "minecraft:allay", "minecraft:axolotl", "minecraft:bee", "minecraft:blaze",
            "minecraft:cat", "minecraft:dolphin", "minecraft:drowned", "minecraft:evoker",
            "minecraft:fox", "minecraft:ghast", "minecraft:guardian", "minecraft:hoglin",
            "minecraft:llama", "minecraft:magma_cube", "minecraft:phantom", "minecraft:piglin",
            "minecraft:pillager", "minecraft:ravager", "minecraft:shulker", "minecraft:slime",
            "minecraft:strider", "minecraft:witch", "minecraft:wither_skeleton"
        }));

        CommandTree tree;
        tree.load(QJsonDocument(root).toJson(QJsonDocument::Compact),
                  QJsonDocument(registries).toJson(QJsonDocument::Compact));
        return tree;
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
                candidates << mf_argumentCandidates(it.key(), child, arg_onlinePlayers, arg_offlinePlayers, input.prefix);
                continue;
            }

            //Skip "minecraft:rule" when "rule" is also offered
            if(namingGamerule && it.key().startsWith("minecraft:")
               && children.contains(it.key().mid(QStringLiteral("minecraft:").size()))) continue;

            Suggestion item;
            item.text = it.key();
            item.insertText = it.key();
            item.kind = atRoot ? QStringLiteral("command") : QStringLiteral("subcommand");
            item.detail = atRoot ? k_commandDescriptions.value(it.key())
                                 : k_literalDescriptions.value(it.key(),
                                       namingGamerule ? QStringLiteral("Gamerule") : QStringLiteral("Option"));
            candidates << item;
        }

        if(namingGamerule)
        {
            for(auto it = k_legacyGamerules.constBegin(); it != k_legacyGamerules.constEnd(); ++it)
            {
                if(!sf_literalChild(children, it.value()).isEmpty())
                {
                    candidates << Suggestion{it.key(), QStringLiteral("subcommand"), QStringLiteral("Gamerule"), it.key(), true};
                }
            }
        }
    }

    return mf_rank(candidates, input.prefix);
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
                    argDesc = sf_parserDescription(child, it.key());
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
    const QList<Suggestion> rich = suggestRich(arg_input, arg_players, {});
    QStringList plain;
    plain.reserve(rich.size());
    for(const Suggestion& item : rich) plain.append(item.text);
    return plain;
}

QStringList CommandTree::fallbackSuggestions(const QString& arg_input,
                                             const QStringList& arg_onlinePlayers,
                                             const QStringList& arg_offlinePlayers)
{
    const QList<Suggestion> rich = fallbackTree().suggestRich(arg_input, arg_onlinePlayers, arg_offlinePlayers);
    QStringList plain;
    plain.reserve(rich.size());
    for(const Suggestion& item : rich) plain.append(item.text);
    return plain;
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
                literal = sf_literalChild(children, sf_legacyGamerule(arg_tokens[i]));

            if(!literal.isEmpty())
            {
                literalNext.append(mf_resolveRedirect(children.value(literal).toObject()));
                continue;
            }

            for(const QJsonValue& childVal : children)
            {
                const QJsonObject child = childVal.toObject();
                if(child.value("type").toString() == "argument"
                   && sf_tokenMatchesArgument(child, arg_tokens[i]))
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

QStringList CommandTree::mf_registryEntries(const QString& arg_registry) const
{
    QString key = arg_registry;
    if(!key.contains(':') && !key.isEmpty()) key.prepend("minecraft:");
    return m_registries.value(key);
}

QList<CommandTree::Suggestion> CommandTree::mf_argumentCandidates(const QString& arg_name,
                                                                  const QJsonObject& arg_node,
                                                                  const QStringList& arg_onlinePlayers,
                                                                  const QStringList& arg_offlinePlayers,
                                                                  const QString& arg_prefix) const
{
    const QString parser = arg_node.value("parser").toString();
    const QJsonObject props = arg_node.value("properties").toObject();
    QList<Suggestion> out;

    if(parser == "minecraft:gamemode")
    {
        for(const QString& mode : {"survival", "creative", "adventure", "spectator"})
            out << Suggestion{mode, QStringLiteral("option"), k_literalDescriptions.value(mode), mode, true};
        return out;
    }

    if(parser == "brigadier:bool")
    {
        out << Suggestion{"true", QStringLiteral("option"), QStringLiteral("Enabled"), "true", true};
        out << Suggestion{"false", QStringLiteral("option"), QStringLiteral("Disabled"), "false", true};
        return out;
    }

    if(parser == "minecraft:entity" || parser == "minecraft:game_profile" || parser == "minecraft:score_holder")
    {
        QSet<QString> onlineLower;
        for(const QString& player : arg_onlinePlayers)
        {
            if(player.trimmed().isEmpty()) continue;
            onlineLower.insert(player.toLower());
            out << Suggestion{player, QStringLiteral("player"), QStringLiteral("Online"), player, true};
        }

        for(const QString& offline : arg_offlinePlayers)
        {
            if(offline.trimmed().isEmpty() || onlineLower.contains(offline.toLower())) continue;
            out << Suggestion{offline, QStringLiteral("offline"), QStringLiteral("Offline"), offline, true};
        }

        const bool playersOnly = (parser == "minecraft:game_profile")
                                 || (props.value("type").toString() == "players");
        const bool singleOnly = (props.value("amount").toString() == "single");

        QStringList selectors;
        if(singleOnly) selectors = {"@p", "@r", "@s"};
        else if(playersOnly) selectors = {"@a", "@p", "@r", "@s"};
        else selectors = {"@a", "@p", "@r", "@s", "@e"};

        for(const QString& sel : selectors)
            out << Suggestion{sel, QStringLiteral("selector"), k_selectorDescriptions.value(sel), sel, true};
        return out;
    }

    if(parser == "minecraft:color")
    {
        for(const QString& c : {"white", "gold", "green", "red", "aqua", "yellow", "blue", "gray",
                                "dark_green", "dark_red", "dark_aqua", "dark_blue", "dark_purple",
                                "dark_gray", "light_purple", "black", "reset"})
            out << Suggestion{c, QStringLiteral("option"), QStringLiteral("Color"), c, true};
        return out;
    }

    if(parser == "minecraft:scoreboard_slot")
    {
        for(const QString& s : {"sidebar", "list", "below_name"})
            out << Suggestion{s, QStringLiteral("option"), QStringLiteral("Display slot"), s, true};
        return out;
    }

    if(parser == "minecraft:entity_anchor")
    {
        out << Suggestion{"eyes", QStringLiteral("option"), QStringLiteral("Eye level"), "eyes", true};
        out << Suggestion{"feet", QStringLiteral("option"), QStringLiteral("Feet position"), "feet", true};
        return out;
    }

    if(parser == "minecraft:heightmap")
    {
        for(const QString& h : {"world_surface", "motion_blocking", "motion_blocking_no_leaves", "ocean_floor"})
            out << Suggestion{h, QStringLiteral("option"), QStringLiteral("Heightmap"), h, true};
        return out;
    }

    if(parser == "minecraft:swizzle")
    {
        for(const QString& sw : {"x", "y", "z", "xy", "xz", "yz", "xyz"})
            out << Suggestion{sw, QStringLiteral("option"), QStringLiteral("Axes"), sw, true};
        return out;
    }

    if(parser == "minecraft:item_slot" || parser == "minecraft:item_slots")
    {
        for(const QString& slot : {"weapon.mainhand", "weapon.offhand", "armor.head", "armor.chest",
                                   "armor.legs", "armor.feet", "hotbar.0", "hotbar.1", "hotbar.2"})
            out << Suggestion{slot, QStringLiteral("option"), QStringLiteral("Slot"), slot, true};
        return out;
    }

    //General coordinate & time snippets when user hasn't started typing yet (or starts matching)
    if(parser == "minecraft:vec3" || parser == "minecraft:block_pos")
    {
        out << Suggestion{"~ ~ ~", QStringLiteral("snippet"), QStringLiteral("Current position"), "~ ~ ~", true};
        out << Suggestion{"0 64 0", QStringLiteral("snippet"), QStringLiteral("World origin"), "0 64 0", true};
        return out;
    }

    if(parser == "minecraft:vec2" || parser == "minecraft:column_pos" || parser == "minecraft:rotation")
    {
        out << Suggestion{"~ ~", QStringLiteral("snippet"), QStringLiteral("Relative (x z)"), "~ ~", true};
        return out;
    }

    if(parser == "minecraft:time")
    {
        out << Suggestion{"1d", QStringLiteral("snippet"), QStringLiteral("1 in-game day"), "1d", true};
        out << Suggestion{"60s", QStringLiteral("snippet"), QStringLiteral("60 seconds"), "60s", true};
        out << Suggestion{"1000", QStringLiteral("snippet"), QStringLiteral("1000 ticks"), "1000", true};
        return out;
    }

    if(parser == "brigadier:integer" && arg_prefix.isEmpty())
    {
        const QString lower = arg_name.toLower();
        if(lower.contains("count") || lower.contains("amount"))
        {
            out << Suggestion{"1", QStringLiteral("snippet"), QStringLiteral("Single item"), "1", true};
            out << Suggestion{"16", QStringLiteral("snippet"), QStringLiteral("Quarter stack"), "16", true};
            out << Suggestion{"64", QStringLiteral("snippet"), QStringLiteral("Full stack"), "64", true};
        }
        else if(lower.contains("second") || lower.contains("duration"))
        {
            out << Suggestion{"30", QStringLiteral("snippet"), QStringLiteral("30 seconds"), "30", true};
            out << Suggestion{"60", QStringLiteral("snippet"), QStringLiteral("1 minute"), "60", true};
            out << Suggestion{"300", QStringLiteral("snippet"), QStringLiteral("5 minutes"), "300", true};
        }
        else if(lower.contains("level") || lower.contains("amplifier"))
        {
            out << Suggestion{"1", QStringLiteral("snippet"), QStringLiteral("Level 1"), "1", true};
            out << Suggestion{"2", QStringLiteral("snippet"), QStringLiteral("Level 2"), "2", true};
            out << Suggestion{"5", QStringLiteral("snippet"), QStringLiteral("Level 5"), "5", true};
        }
        return out;
    }

    //Modern Brigadier resource parsers ("minecraft:resource", "minecraft:resource_key", etc.)
    QString registryKey;
    if(parser == "minecraft:resource" || parser == "minecraft:resource_key"
       || parser == "minecraft:resource_or_tag" || parser == "minecraft:resource_or_tag_key")
    {
        registryKey = props.value("registry").toString();
        if(!registryKey.contains(':') && !registryKey.isEmpty()) registryKey.prepend("minecraft:");
    }
    else
    {
        const auto legacy = k_registryParsers.constFind(parser);
        if(legacy != k_registryParsers.constEnd()) registryKey = legacy.value();
    }

    if(!registryKey.isEmpty())
    {
        const QStringList entries = mf_registryEntries(registryKey);
        if(entries.isEmpty()) return {};

        const QString label = k_registryLabels.value(registryKey, QStringLiteral("Resource"));
        QSet<QString> emitted;

        //When prefix is empty, bubble popular/general entries to the top
        if(arg_prefix.isEmpty() && k_popularRegistryEntries.contains(registryKey))
        {
            const QSet<QString> entrySet(entries.cbegin(), entries.cend());
            for(const QString& popular : k_popularRegistryEntries.value(registryKey))
            {
                if(entrySet.contains(popular))
                {
                    emitted.insert(popular);
                    out << Suggestion{popular, QStringLiteral("registry"), label, popular, true};
                }
            }
        }

        for(const QString& entry : entries)
        {
            if(emitted.contains(entry)) continue;
            out << Suggestion{entry, QStringLiteral("registry"), label, entry, true};
        }
        return out;
    }

    return {};
}

QList<CommandTree::Suggestion> CommandTree::mf_rank(const QList<Suggestion>& arg_candidates,
                                                    const QString& arg_prefix)
{
    struct Match
    {
        Suggestion item;
        int score;
        int categoryOrder;
    };

    auto categoryPriority = [](const QString& kind) {
        if(kind == "player") return 0;
        if(kind == "offline") return 1;
        if(kind == "option" || kind == "subcommand" || kind == "command") return 2;
        if(kind == "selector") return 3;
        if(kind == "registry") return 4;
        return 5;
    };

    QList<Match> matches;
    QSet<QString> seen;
    for(const Suggestion& candidate : arg_candidates)
    {
        const int score = sf_matchScore(candidate.text, arg_prefix);
        if(score < 0 || seen.contains(candidate.text)) continue;
        seen.insert(candidate.text);
        matches.append({candidate, score, categoryPriority(candidate.kind)});
    }

    if(!arg_prefix.isEmpty())
    {
        std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b)
        {
            if(a.score != b.score) return a.score < b.score;
            if(a.categoryOrder != b.categoryOrder) return a.categoryOrder < b.categoryOrder;
            return a.item.text.compare(b.item.text, Qt::CaseInsensitive) < 0;
        });
    }
    else
    {
        //With empty prefix keep natural order within each category, but always keep
        //online players -> offline players -> options -> selectors -> registries -> snippets
        std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b)
        {
            return a.categoryOrder < b.categoryOrder;
        });
    }

    QList<Suggestion> ranked;
    for(const Match& match : std::as_const(matches))
    {
        if(ranked.size() == MAX_SUGGESTIONS) break;
        ranked.append(match.item);
    }
    return ranked;
}
