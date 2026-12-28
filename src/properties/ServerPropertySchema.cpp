//---------------------------------------------------------------------------
// Filename: ServerPropertySchema.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerPropertySchema.h"
//---------------------------------------------------------------------------

#include <QHash>
#include <QObject>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    const QString k_gameplay = QObject::tr("Gameplay");
    const QString k_players = QObject::tr("Players");
    const QString k_world = QObject::tr("World");
    const QString k_performance = QObject::tr("Performance");
    const QString k_network = QObject::tr("Network");
    const QString k_advanced = QObject::tr("Advanced");

    ServerPropertySchema sf_bool(const QString& arg_label, const QString& arg_category, const QString& arg_description)
    {
        return {{}, arg_label, arg_description, arg_category, "bool", {}};
    }

    ServerPropertySchema sf_int(const QString& arg_label, const QString& arg_category, const QString& arg_description,
                                int arg_minimum = 0, int arg_maximum = INT_MAX)
    {
        return {{}, arg_label, arg_description, arg_category, "int", {}, arg_minimum, arg_maximum};
    }

    ServerPropertySchema sf_enum(const QString& arg_label, const QString& arg_category, const QString& arg_description,
                                 const QStringList& arg_options)
    {
        return {{}, arg_label, arg_description, arg_category, "enum", arg_options};
    }

    ServerPropertySchema sf_text(const QString& arg_label, const QString& arg_category, const QString& arg_description)
    {
        return {{}, arg_label, arg_description, arg_category, "text", {}};
    }

    const QHash<QString, ServerPropertySchema>& sf_known()
    {
        static const QHash<QString, ServerPropertySchema> known = {
            //Gameplay
            {"gamemode", sf_enum(QObject::tr("Game mode"), k_gameplay, QObject::tr("Mode new players start in."),
                                 {"survival", "creative", "adventure", "spectator"})},
            {"difficulty", sf_enum(QObject::tr("Difficulty"), k_gameplay, QObject::tr("How dangerous mobs and hunger are."),
                                   {"peaceful", "easy", "normal", "hard"})},
            {"hardcore", sf_bool(QObject::tr("Hardcore"), k_gameplay, QObject::tr("Players are banned from the server when they die."))},
            {"pvp", sf_bool(QObject::tr("PvP"), k_gameplay, QObject::tr("Let players damage each other."))},
            {"force-gamemode", sf_bool(QObject::tr("Force game mode"), k_gameplay, QObject::tr("Put players back in the default game mode each time they join."))},
            {"allow-flight", sf_bool(QObject::tr("Allow flight"), k_gameplay, QObject::tr("Don't kick players for flying. Some mods and plugins need this."))},
            {"allow-nether", sf_bool(QObject::tr("Allow the Nether"), k_gameplay, QObject::tr("Let players travel to the Nether."))},
            {"enable-command-block", sf_bool(QObject::tr("Command blocks"), k_gameplay, QObject::tr("Let command blocks run commands."))},
            {"spawn-monsters", sf_bool(QObject::tr("Spawn monsters"), k_gameplay, QObject::tr("Hostile mobs spawn naturally."))},
            {"spawn-animals", sf_bool(QObject::tr("Spawn animals"), k_gameplay, QObject::tr("Animals spawn naturally."))},
            {"spawn-npcs", sf_bool(QObject::tr("Spawn villagers"), k_gameplay, QObject::tr("Villagers spawn naturally."))},

            //Players
            {"max-players", sf_int(QObject::tr("Max players"), k_players, QObject::tr("Most players that can be online at once."))},
            {"online-mode", sf_bool(QObject::tr("Online mode"), k_players, QObject::tr("Verify players with Mojang. Only turn off for networks behind a proxy."))},
            {"white-list", sf_bool(QObject::tr("Whitelist"), k_players, QObject::tr("Only players on the whitelist can join."))},
            {"enforce-whitelist", sf_bool(QObject::tr("Enforce whitelist"), k_players, QObject::tr("Kick online players who aren't on the whitelist when it's reloaded."))},
            {"spawn-protection", sf_int(QObject::tr("Spawn protection"), k_players, QObject::tr("Radius around spawn that only operators can build in. 0 turns it off."))},
            {"player-idle-timeout", sf_int(QObject::tr("Idle timeout (minutes)"), k_players, QObject::tr("Kick players idle this long. 0 never kicks."))},
            {"op-permission-level", sf_int(QObject::tr("Operator level"), k_players, QObject::tr("Default permission level for operators, 1 to 4."), 1, 4)},
            {"function-permission-level", sf_int(QObject::tr("Function level"), k_players, QObject::tr("Permission level functions run with, 1 to 4."), 1, 4)},
            {"enforce-secure-profile", sf_bool(QObject::tr("Require signed chat"), k_players, QObject::tr("Players must have a Mojang-signed key to chat."))},
            {"hide-online-players", sf_bool(QObject::tr("Hide player list"), k_players, QObject::tr("Don't show who's online in the server list."))},

            //World
            {"level-name", sf_text(QObject::tr("World folder"), k_world, QObject::tr("Folder the world is saved in. A new name starts a new world."))},
            {"level-seed", sf_text(QObject::tr("Seed"), k_world, QObject::tr("Seed for new worlds. Empty picks a random one."))},
            {"level-type", sf_enum(QObject::tr("World type"), k_world, QObject::tr("Generator for new worlds."),
                                   {"minecraft:normal", "minecraft:flat", "minecraft:large_biomes",
                                    "minecraft:amplified", "minecraft:single_biome_surface"})},
            {"generate-structures", sf_bool(QObject::tr("Generate structures"), k_world, QObject::tr("Villages, temples and other structures appear in new chunks."))},
            {"max-world-size", sf_int(QObject::tr("World border radius"), k_world, QObject::tr("Largest distance from the center players can go."), 1, 29999984)},

            //Performance
            {"view-distance", sf_int(QObject::tr("View distance"), k_performance, QObject::tr("Chunks sent to players in each direction."), 3, 32)},
            {"simulation-distance", sf_int(QObject::tr("Simulation distance"), k_performance, QObject::tr("Chunks around players that keep updating."), 3, 32)},
            {"entity-broadcast-range-percentage", sf_int(QObject::tr("Entity range (%)"), k_performance, QObject::tr("How far away entities are shown, as a percentage of the default."), 10, 1000)},
            {"max-tick-time", sf_int(QObject::tr("Watchdog timeout (ms)"), k_performance, QObject::tr("Stop the server if one tick takes this long. -1 turns it off."), -1)},
            {"sync-chunk-writes", sf_bool(QObject::tr("Synchronous chunk writes"), k_performance, QObject::tr("Safer saving at some cost to performance."))},
            {"pause-when-empty-seconds", sf_int(QObject::tr("Pause when empty (s)"), k_performance, QObject::tr("Pause the world after it's been empty this long. 0 never pauses."))},

            //Network
            {"server-port", sf_int(QObject::tr("Port"), k_network, QObject::tr("TCP port players connect to. The default is 25565."), 1, 65535)},
            {"server-ip", sf_text(QObject::tr("Bind address"), k_network, QObject::tr("Leave empty to accept connections on every network interface."))},
            {"network-compression-threshold", sf_int(QObject::tr("Compression threshold"), k_network, QObject::tr("Compress packets larger than this many bytes. -1 turns it off."), -1)},
            {"rate-limit", sf_int(QObject::tr("Packet rate limit"), k_network, QObject::tr("Kick players sending more packets per second than this. 0 turns it off."))},
            {"motd", sf_text(QObject::tr("MOTD"), k_network, QObject::tr("Message shown under the name in the server list."))},
            {"enable-status", sf_bool(QObject::tr("Show in server list"), k_network, QObject::tr("Answer server list pings with the MOTD and player count."))},
            {"prevent-proxy-connections", sf_bool(QObject::tr("Block proxies"), k_network, QObject::tr("Kick players whose connection comes from a different address than Mojang saw."))},
            {"enable-query", sf_bool(QObject::tr("Query"), k_network, QObject::tr("Answer GameSpy4 query requests."))},
            {"query.port", sf_int(QObject::tr("Query port"), k_network, QObject::tr("UDP port for query requests."), 1, 65535)},
            {"enable-rcon", sf_bool(QObject::tr("RCON"), k_network, QObject::tr("Allow remote console connections."))},
            {"rcon.port", sf_int(QObject::tr("RCON port"), k_network, QObject::tr("TCP port for remote console connections."), 1, 65535)},
            {"rcon.password", sf_text(QObject::tr("RCON password"), k_network, QObject::tr("Password for remote console connections."))},
            {"accepts-transfers", sf_bool(QObject::tr("Accept transfers"), k_network, QObject::tr("Let other servers send players here."))},
        };
        return known;
    }

    //"entity-broadcast-range" -> "Entity broadcast range"
    QString sf_labelFromKey(const QString& arg_key)
    {
        QString label = arg_key;
        label.replace('-', ' ').replace('.', ' ').replace('_', ' ');
        if(!label.isEmpty()) label[0] = label[0].toUpper();
        return label;
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
ServerPropertySchema ServerPropertySchema::describe(const QString& arg_key, const QString& arg_value)
{
    ServerPropertySchema schema = sf_known().value(arg_key);
    schema.key = arg_key;
    if(!schema.type.isEmpty()) return schema;

    schema.label = sf_labelFromKey(arg_key);
    schema.category = k_advanced;

    bool isNumber = false;
    arg_value.toInt(&isNumber);
    if(arg_value == "true" || arg_value == "false") schema.type = "bool";
    else if(isNumber) schema.type = "int";
    else schema.type = "text";
    return schema;
}

QStringList ServerPropertySchema::categories()
{
    return {k_gameplay, k_players, k_world, k_performance, k_network, k_advanced};
}
