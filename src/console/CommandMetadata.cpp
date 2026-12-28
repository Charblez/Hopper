//---------------------------------------------------------------------------
// Filename: CommandMetadata.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandMetadata.h"
//---------------------------------------------------------------------------

#include <QHash>

//---------------------------------------------------------------------------
// Tables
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
    const QMap<QString, QString> k_legacyGamerules = {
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
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString CommandMetadata::commandDescription(const QString& arg_command)
{
    return k_commandDescriptions.value(arg_command);
}

QString CommandMetadata::literalDescription(const QString& arg_literal, const QString& arg_fallback)
{
    return k_literalDescriptions.value(arg_literal, arg_fallback);
}

QString CommandMetadata::selectorDescription(const QString& arg_selector)
{
    return k_selectorDescriptions.value(arg_selector);
}

QString CommandMetadata::parserRegistry(const QString& arg_parser)
{
    return k_registryParsers.value(arg_parser);
}

QString CommandMetadata::registryLabel(const QString& arg_registry, const QString& arg_fallback)
{
    return k_registryLabels.value(arg_registry, arg_fallback);
}

QStringList CommandMetadata::popularEntries(const QString& arg_registry)
{
    return k_popularRegistryEntries.value(arg_registry);
}

const QMap<QString, QString>& CommandMetadata::legacyGamerules()
{
    return k_legacyGamerules;
}

QString CommandMetadata::modernGamerule(const QString& arg_rule)
{
    for(auto it = k_legacyGamerules.constBegin(); it != k_legacyGamerules.constEnd(); ++it)
    {
        if(it.key().compare(arg_rule, Qt::CaseInsensitive) == 0) return it.value();
    }
    return {};
}
