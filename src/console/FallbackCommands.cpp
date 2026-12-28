//---------------------------------------------------------------------------
// Filename: FallbackCommands.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FallbackCommands.h"
//---------------------------------------------------------------------------

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>

#include "src/console/CommandMetadata.h"

//---------------------------------------------------------------------------
// Tree Builders
//---------------------------------------------------------------------------
namespace
{
    const QJsonObject k_players{{"amount", "multiple"}, {"type", "players"}};
    const QJsonObject k_singlePlayer{{"amount", "single"}, {"type", "players"}};
    const QJsonObject k_entities{{"amount", "multiple"}, {"type", "entities"}};
    const QJsonObject k_singleEntity{{"amount", "single"}, {"type", "entities"}};
    const QJsonObject k_effects{{"registry", "minecraft:mob_effect"}};
    const QJsonObject k_enchantments{{"registry", "minecraft:enchantment"}};
    const QJsonObject k_entityTypes{{"registry", "minecraft:entity_type"}};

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

    void sf_addPlayerManagement(QJsonObject& arg_commands)
    {
        arg_commands.insert("op", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}}));
        arg_commands.insert("deop", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}}));
        arg_commands.insert("kick", sf_lit({{"targets", sf_arg("minecraft:entity", {{"reason", sf_arg("minecraft:message", {}, true)}}, true, k_players)}}));
        arg_commands.insert("ban", sf_lit({{"targets", sf_arg("minecraft:game_profile", {{"reason", sf_arg("minecraft:message", {}, true)}}, true)}}));
        arg_commands.insert("ban-ip", sf_lit({{"target", sf_arg("brigadier:string", {{"reason", sf_arg("minecraft:message", {}, true)}}, true)}}));
        arg_commands.insert("banlist", sf_lit(sf_literalGroup({"ips", "players"}), true));
        arg_commands.insert("pardon", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}}));
        arg_commands.insert("pardon-ip", sf_lit({{"target", sf_arg("brigadier:string", {}, true)}}));
        arg_commands.insert("whitelist", sf_lit({
            {"add", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}})},
            {"remove", sf_lit({{"targets", sf_arg("minecraft:game_profile", {}, true)}})},
            {"list", sf_lit({}, true)},
            {"on", sf_lit({}, true)},
            {"off", sf_lit({}, true)},
            {"reload", sf_lit({}, true)}
        }));
    }

    void sf_addWorld(QJsonObject& arg_commands)
    {
        arg_commands.insert("gamemode", sf_lit({
            {"gamemode", sf_arg("minecraft:gamemode", {
                {"target", sf_arg("minecraft:entity", {}, true, k_players)}
            }, true)}
        }));
        arg_commands.insert("defaultgamemode", sf_lit({{"gamemode", sf_arg("minecraft:gamemode", {}, true)}}));
        arg_commands.insert("difficulty", sf_lit(sf_literalGroup({"peaceful", "easy", "normal", "hard"}), true));
        arg_commands.insert("weather", sf_lit({
            {"clear", sf_lit({{"duration", sf_arg("minecraft:time", {}, true)}}, true)},
            {"rain", sf_lit({{"duration", sf_arg("minecraft:time", {}, true)}}, true)},
            {"thunder", sf_lit({{"duration", sf_arg("minecraft:time", {}, true)}}, true)}
        }));
        arg_commands.insert("time", sf_lit({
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
    }

    void sf_addGamerules(QJsonObject& arg_commands)
    {
        QJsonObject gameruleChildren;
        const QJsonObject boolVal{{"value", sf_arg("brigadier:bool", {}, true)}};
        for(const QString& rule : CommandMetadata::legacyGamerules())
            gameruleChildren.insert(rule, sf_lit(boolVal, true));
        arg_commands.insert("gamerule", sf_lit(gameruleChildren));
    }

    void sf_addItems(QJsonObject& arg_commands)
    {
        arg_commands.insert("give", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"item", sf_arg("minecraft:item_stack", {
                    {"count", sf_arg("brigadier:integer", {}, true)}
                }, true)}
            }, false, k_players)}
        }));
        arg_commands.insert("clear", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"item", sf_arg("minecraft:item_predicate", {
                    {"maxCount", sf_arg("brigadier:integer", {}, true)}
                }, true)}
            }, true, k_players)}
        }, true));
        arg_commands.insert("effect", sf_lit({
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
                    }, true, k_effects)}
                }, false, k_entities)}
            })},
            {"clear", sf_lit({
                {"targets", sf_arg("minecraft:entity", {
                    {"effect", sf_arg("minecraft:resource", {}, true, k_effects)}
                }, true, k_entities)}
            }, true)}
        }));
        arg_commands.insert("enchant", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"enchantment", sf_arg("minecraft:resource", {
                    {"level", sf_arg("brigadier:integer", {}, true)}
                }, true, k_enchantments)}
            }, false, k_entities)}
        }));
        const QJsonObject xpUnits = sf_literalGroup({"levels", "points"});
        arg_commands.insert("experience", sf_lit({
            {"add", sf_lit({{"targets", sf_arg("minecraft:entity", {{"amount", sf_arg("brigadier:integer", xpUnits, true)}}, false, k_players)}})},
            {"set", sf_lit({{"targets", sf_arg("minecraft:entity", {{"amount", sf_arg("brigadier:integer", xpUnits, true)}}, false, k_players)}})},
            {"query", sf_lit({{"targets", sf_arg("minecraft:entity", xpUnits, false, k_singlePlayer)}})}
        }));
        arg_commands.insert("xp", sf_redirect("experience"));
    }

    void sf_addEntities(QJsonObject& arg_commands)
    {
        arg_commands.insert("teleport", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"destination", sf_arg("minecraft:entity", {}, true, k_singleEntity)},
                {"location", sf_arg("minecraft:vec3", {}, true)}
            }, false, k_entities)},
            {"location", sf_arg("minecraft:vec3", {}, true)}
        }));
        arg_commands.insert("tp", sf_redirect("teleport"));
        arg_commands.insert("kill", sf_lit({{"targets", sf_arg("minecraft:entity", {}, true, k_entities)}}, true));
        arg_commands.insert("summon", sf_lit({
            {"entity", sf_arg("minecraft:resource", {
                {"pos", sf_arg("minecraft:vec3", {}, true)}
            }, true, k_entityTypes)}
        }));
        arg_commands.insert("spectate", sf_lit({
            {"target", sf_arg("minecraft:entity", {
                {"player", sf_arg("minecraft:entity", {}, true, k_singlePlayer)}
            }, true, k_singleEntity)}
        }, true));
        arg_commands.insert("spawnpoint", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"pos", sf_arg("minecraft:block_pos", {}, true)}
            }, true, k_players)}
        }, true));
        arg_commands.insert("setworldspawn", sf_lit({{"pos", sf_arg("minecraft:block_pos", {}, true)}}, true));
    }

    void sf_addMessaging(QJsonObject& arg_commands)
    {
        arg_commands.insert("say", sf_lit({{"message", sf_arg("minecraft:message", {}, true)}}));
        arg_commands.insert("me", sf_lit({{"action", sf_arg("minecraft:message", {}, true)}}));
        arg_commands.insert("tell", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"message", sf_arg("minecraft:message", {}, true)}
            }, false, k_players)}
        }));
        arg_commands.insert("msg", sf_redirect("tell"));
        arg_commands.insert("w", sf_redirect("tell"));
        arg_commands.insert("tellraw", sf_lit({
            {"targets", sf_arg("minecraft:entity", {
                {"message", sf_arg("brigadier:string", {}, true)}
            }, false, k_players)}
        }));
        arg_commands.insert("title", sf_lit({
            {"targets", sf_arg("minecraft:entity", sf_literalGroup({"clear", "reset", "title", "subtitle", "actionbar", "times"}), false, k_players)}
        }));
    }

    void sf_addServer(QJsonObject& arg_commands)
    {
        arg_commands.insert("list", sf_lit({{"uuids", sf_lit({}, true)}}, true));
        arg_commands.insert("stop", sf_lit({}, true));
        arg_commands.insert("save-all", sf_lit({{"flush", sf_lit({}, true)}}, true));
        arg_commands.insert("save-on", sf_lit({}, true));
        arg_commands.insert("save-off", sf_lit({}, true));
        arg_commands.insert("reload", sf_lit({}, true));
        arg_commands.insert("seed", sf_lit({}, true));
        arg_commands.insert("help", sf_lit({{"command", sf_arg("brigadier:string", {}, true)}}, true));
        arg_commands.insert("setidletimeout", sf_lit({{"minutes", sf_arg("brigadier:integer", {}, true)}}));
        arg_commands.insert("advancement", sf_lit(sf_literalGroup({"grant", "revoke"}, {
            {"targets", sf_arg("minecraft:entity", sf_literalGroup({"everything", "only", "from", "through", "until"}), false, k_players)}
        }, false)));
        arg_commands.insert("bossbar", sf_lit(sf_literalGroup({"add", "get", "list", "remove", "set"})));
        arg_commands.insert("clone", sf_lit({{"begin", sf_arg("minecraft:block_pos")}}));
        arg_commands.insert("data", sf_lit(sf_literalGroup({"get", "merge", "modify", "remove"}, sf_literalGroup({"block", "entity", "storage"}, {}, false), false)));
        arg_commands.insert("datapack", sf_lit(sf_literalGroup({"disable", "enable", "list"})));
        arg_commands.insert("execute", sf_lit(sf_literalGroup({"align", "anchored", "as", "at", "facing", "if", "in", "on", "positioned", "rotated", "run", "store", "unless"}, {}, false)));
        arg_commands.insert("fill", sf_lit({{"from", sf_arg("minecraft:block_pos", {{"to", sf_arg("minecraft:block_pos", {{"block", sf_arg("minecraft:block_state", {}, true)}})}}, false)}}));
        arg_commands.insert("forceload", sf_lit(sf_literalGroup({"add", "remove", "query"})));
        arg_commands.insert("function", sf_lit({{"name", sf_arg("brigadier:string", {}, true)}}));
        arg_commands.insert("item", sf_lit(sf_literalGroup({"modify", "replace"}, {}, false)));
        arg_commands.insert("locate", sf_lit(sf_literalGroup({"structure", "biome", "poi"}, {}, false)));
        arg_commands.insert("loot", sf_lit(sf_literalGroup({"give", "insert", "spawn", "replace"}, {}, false)));
        arg_commands.insert("particle", sf_lit({{"name", sf_arg("minecraft:particle", {}, true)}}));
        arg_commands.insert("place", sf_lit(sf_literalGroup({"feature", "jigsaw", "structure", "template"}, {}, false)));
        arg_commands.insert("playsound", sf_lit({{"sound", sf_arg("brigadier:string")}}));
        arg_commands.insert("recipe", sf_lit(sf_literalGroup({"give", "take"}, {{"targets", sf_arg("minecraft:entity", {}, false, k_players)}}, false)));
        arg_commands.insert("schedule", sf_lit(sf_literalGroup({"function", "clear"}, {}, false)));
        arg_commands.insert("scoreboard", sf_lit(sf_literalGroup({"objectives", "players"}, {}, false)));
        arg_commands.insert("setblock", sf_lit({{"pos", sf_arg("minecraft:block_pos", {{"block", sf_arg("minecraft:block_state", {}, true)}})}}));
        arg_commands.insert("spreadplayers", sf_lit({{"center", sf_arg("minecraft:vec2")}}));
        arg_commands.insert("stopsound", sf_lit({{"targets", sf_arg("minecraft:entity", {}, true, k_players)}}));
        arg_commands.insert("tag", sf_lit({{"targets", sf_arg("minecraft:entity", sf_literalGroup({"add", "list", "remove"}), false, k_entities)}}));
        arg_commands.insert("team", sf_lit(sf_literalGroup({"list", "add", "remove", "empty", "join", "leave", "modify"})));
        arg_commands.insert("trigger", sf_lit({{"objective", sf_arg("brigadier:string", {}, true)}}));
        arg_commands.insert("worldborder", sf_lit(sf_literalGroup({"add", "center", "damage", "get", "set", "warning"})));
    }

    QJsonObject sf_registry(const QStringList& arg_entries)
    {
        QJsonObject entries;
        for(const QString& entry : arg_entries) entries.insert(entry, QJsonObject{});
        return QJsonObject{{"entries", entries}};
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QByteArray FallbackCommands::commandsJson()
{
    QJsonObject commands;
    sf_addPlayerManagement(commands);
    sf_addWorld(commands);
    sf_addGamerules(commands);
    sf_addItems(commands);
    sf_addEntities(commands);
    sf_addMessaging(commands);
    sf_addServer(commands);

    const QJsonObject root{{"type", "root"}, {"children", commands}};
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QByteArray FallbackCommands::registriesJson()
{
    QJsonObject registries;
    registries.insert("minecraft:item", sf_registry(CommandMetadata::popularEntries("minecraft:item") + QStringList{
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
    registries.insert("minecraft:block", sf_registry({
        "minecraft:air", "minecraft:stone", "minecraft:cobblestone", "minecraft:dirt",
        "minecraft:grass_block", "minecraft:oak_planks", "minecraft:oak_log", "minecraft:glass",
        "minecraft:water", "minecraft:lava", "minecraft:sand", "minecraft:gravel",
        "minecraft:bedrock", "minecraft:obsidian", "minecraft:glowstone", "minecraft:torch",
        "minecraft:chest", "minecraft:crafting_table", "minecraft:furnace", "minecraft:tnt",
        "minecraft:diamond_block", "minecraft:iron_block", "minecraft:gold_block", "minecraft:emerald_block"
    }));
    registries.insert("minecraft:mob_effect", sf_registry(CommandMetadata::popularEntries("minecraft:mob_effect") + QStringList{
        "minecraft:slowness", "minecraft:mining_fatigue", "minecraft:instant_damage",
        "minecraft:jump_boost", "minecraft:nausea", "minecraft:blindness", "minecraft:hunger",
        "minecraft:weakness", "minecraft:poison", "minecraft:wither", "minecraft:health_boost",
        "minecraft:absorption", "minecraft:levitation", "minecraft:luck", "minecraft:unluck",
        "minecraft:conduit_power", "minecraft:dolphins_grace", "minecraft:bad_omen",
        "minecraft:hero_of_the_village", "minecraft:darkness"
    }));
    registries.insert("minecraft:enchantment", sf_registry(CommandMetadata::popularEntries("minecraft:enchantment") + QStringList{
        "minecraft:aqua_affinity", "minecraft:bane_of_arthropods", "minecraft:blast_protection",
        "minecraft:channeling", "minecraft:depth_strider", "minecraft:fire_protection",
        "minecraft:flame", "minecraft:frost_walker", "minecraft:impaling", "minecraft:knockback",
        "minecraft:loyalty", "minecraft:luck_of_the_sea", "minecraft:lure", "minecraft:multishot",
        "minecraft:piercing", "minecraft:projectile_protection", "minecraft:punch",
        "minecraft:quick_charge", "minecraft:respiration", "minecraft:riptide",
        "minecraft:smite", "minecraft:soul_speed", "minecraft:sweeping_edge",
        "minecraft:swift_sneak", "minecraft:thorns"
    }));
    registries.insert("minecraft:entity_type", sf_registry(CommandMetadata::popularEntries("minecraft:entity_type") + QStringList{
        "minecraft:allay", "minecraft:axolotl", "minecraft:bee", "minecraft:blaze",
        "minecraft:cat", "minecraft:dolphin", "minecraft:drowned", "minecraft:evoker",
        "minecraft:fox", "minecraft:ghast", "minecraft:guardian", "minecraft:hoglin",
        "minecraft:llama", "minecraft:magma_cube", "minecraft:phantom", "minecraft:piglin",
        "minecraft:pillager", "minecraft:ravager", "minecraft:shulker", "minecraft:slime",
        "minecraft:strider", "minecraft:witch", "minecraft:wither_skeleton"
    }));

    return QJsonDocument(registries).toJson(QJsonDocument::Compact);
}
