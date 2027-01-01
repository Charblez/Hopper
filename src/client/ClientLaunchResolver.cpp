//---------------------------------------------------------------------------
// Filename: ClientLaunchResolver.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientLaunchResolver.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QUrl>

#include "AssetIndex.h"
#include "Client.h"
#include "GamePaths.h"
#include "../mods/ZipArchive.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define DEFAULT_SERVER_PORT 25565

//Lists the jars the natives folder was filled from
#define SHORTEST_TOKEN 16
#define NATIVES_MARKER ".hopper-natives"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    using Placeholders = QHash<QString, QString>;

    //One pass, so a value that looks like a placeholder stays as it is
    QString sf_fill(const QString& arg_text, const Placeholders& arg_values)
    {
        static const QRegularExpression placeholder(R"(\$\{(\w+)\})");
        QString filled;
        qsizetype end = 0;
        for(auto it = placeholder.globalMatch(arg_text); it.hasNext();)
        {
            const QRegularExpressionMatch match = it.next();
            filled += arg_text.mid(end, match.capturedStart() - end);
            filled += arg_values.value(match.captured(1), match.captured());
            end = match.capturedEnd();
        }
        return filled + arg_text.mid(end);
    }

    QStringList sf_arguments(const QJsonArray& arg_arguments, const Placeholders& arg_values,
                             const QStringList& arg_features = {})
    {
        QStringList arguments;
        for(const QJsonValue& argument : arg_arguments)
        {
            QJsonValue value = argument;
            if(argument.isObject())
            {
                if(!VersionProfile::rulesAllow(argument["rules"].toArray(), arg_features)) continue;
                value = argument["value"];
            }

            const QJsonArray texts = value.isArray() ? value.toArray() : QJsonArray{value};
            for(const QJsonValue& text : texts) arguments.append(sf_fill(text.toString(), arg_values));
        }
        return arguments;
    }

    QString sf_libraryPath(const VersionProfile::Library& arg_library)
    {
        return QDir::toNativeSeparators(GamePaths::libraries().filePath(arg_library.file.path));
    }

    QString sf_classpath(const ClientInstallation& arg_installation)
    {
        QStringList entries;
        for(const VersionProfile::Library& library : arg_installation.profile.libraries)
        {
            if(!library.natives) entries.append(sf_libraryPath(library));
        }
        entries.append(QDir::toNativeSeparators(arg_installation.clientJarPath));
        return entries.join(QDir::listSeparator());
    }

    //Newer versions unpack theirs here themselves, so it always has to exist
    bool sf_prepareNatives(const VersionProfile& arg_profile, const QString& arg_folder, QString* argp_error)
    {
        QStringList jars;
        for(const VersionProfile::Library& library : arg_profile.libraries)
        {
            if(library.natives) jars.append(sf_libraryPath(library));
        }
        if(!QDir().mkpath(arg_folder))
        {
            *argp_error = QObject::tr("Couldn't create the folder %1. Check that Hopper may write there.")
                              .arg(QDir::toNativeSeparators(arg_folder));
            return false;
        }

        //A running game keeps these files open, so they are only written once
        QFile marker(arg_folder + "/" NATIVES_MARKER);
        const QByteArray contents = jars.join('\n').toUtf8();
        if(jars.isEmpty()) return true;
        if(marker.open(QIODevice::ReadOnly))
        {
            if(marker.readAll() == contents) return true;
            marker.close();
        }

        for(const QString& jar : std::as_const(jars))
        {
            ZipArchive archive(jar);
            if(!archive.open(argp_error) || !archive.extractAll(arg_folder, argp_error))
            {
                *argp_error = QObject::tr("Couldn't unpack %1: %2").arg(QFileInfo(jar).fileName(), *argp_error);
                return false;
            }
        }

        //What Mojang's extract rules leave out: signatures of the jar itself
        QDir(arg_folder + "/META-INF").removeRecursively();
        if(!marker.open(QIODevice::WriteOnly) || marker.write(contents) != contents.size())
        {
            *argp_error = QObject::tr("Couldn't write %1. Check the free disk space and try again.")
                              .arg(QDir::toNativeSeparators(marker.fileName()));
            return false;
        }
        return true;
    }

    Placeholders sf_placeholders(const Client& arg_client, const ClientInstallation& arg_installation,
                                 const PlayerSession& arg_session)
    {
        const VersionProfile& profile = arg_installation.profile;
        return {
            {"auth_player_name", arg_session.name},
            {"auth_uuid", arg_session.uuid},
            {"auth_access_token", arg_session.accessToken},
            {"auth_session", QString("token:%1:%2").arg(arg_session.accessToken, arg_session.uuid)},
            {"auth_xuid", arg_session.xuid},
            {"clientid", arg_session.clientId},
            {"user_type", "msa"},
            {"user_properties", "{}"},
            {"version_name", profile.id},
            {"version_type", profile.type},
            {"game_directory", QDir::toNativeSeparators(arg_client.dir().absolutePath())},
            {"assets_root", QDir::toNativeSeparators(GamePaths::assets().absolutePath())},
            {"game_assets", QDir::toNativeSeparators(AssetIndex::gameAssetsPath(profile.assetIndexId))},
            {"assets_index_name", profile.assetIndexId},
            {"launcher_name", "Hopper"},
            {"launcher_version", HOPPER_VERSION},
            {"classpath", sf_classpath(arg_installation)},
            {"classpath_separator", QString(QDir::listSeparator())},
            {"library_directory", QDir::toNativeSeparators(GamePaths::libraries().absolutePath())}
        };
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QString ClientLaunchCommand::redacted() const
{
    return QString::fromUtf8(redacted((QStringList{program} + arguments).join(' ').toUtf8()));
}

QByteArray ClientLaunchCommand::redacted(const QByteArray& arg_output) const
{
    //An offline player's token is just "0"
    if(secret.size() < SHORTEST_TOKEN) return arg_output;
    return QByteArray(arg_output).replace(secret.toUtf8(), "<token>");
}

ClientLaunchCommand ClientLaunchResolver::resolve(const Client& arg_client,
                                                  const ClientInstallation& arg_installation,
                                                  const PlayerSession& arg_session,
                                                  const QString& arg_joinAddress)
{
    const VersionProfile& profile = arg_installation.profile;
    ClientLaunchCommand command;
    command.program = arg_installation.javaPath;
    command.secret = arg_session.accessToken;
    if(command.program.isEmpty() || !profile.isValid() || arg_installation.clientJarPath.isEmpty())
    {
        command.error = QObject::tr("The game files aren't complete. Launch the client again to download them.");
        return command;
    }

    //Parsed as a URL so IPv6 addresses work too
    const QString address = arg_joinAddress.trimmed();
    const QUrl server("minecraft://" + address);
    if(!address.isEmpty() && server.host().isEmpty())
    {
        command.error = QObject::tr("%1 isn't a server address.").arg(address);
        return command;
    }

    const QString natives = ZipArchive::safeJoin(GamePaths::versions().path(), profile.id + "/natives");
    if(natives.isEmpty())
    {
        command.error = QObject::tr("%1 isn't a valid version name.").arg(profile.id);
        return command;
    }
    if(!sf_prepareNatives(profile, natives, &command.error)) return command;

    Placeholders values = sf_placeholders(arg_client, arg_installation, arg_session);
    values.insert("natives_directory", QDir::toNativeSeparators(natives));
    values.insert("quickPlayMultiplayer", address);

    if(arg_client.javaXms() > 0) command.arguments.append(QString("-Xms%1M").arg(arg_client.javaXms()));
    if(arg_client.javaXmx() > 0) command.arguments.append(QString("-Xmx%1M").arg(arg_client.javaXmx()));
    for(const QString& argument : arg_client.javaArgs())
    {
        if(!argument.trimmed().isEmpty()) command.arguments.append(argument);
    }

    //Forge tells its module loader to ignore ${version_name}.jar, meaning the
    //game's own jar, which here keeps Mojang's name
    Placeholders jvmValues = values;
    jvmValues.insert("version_name", QFileInfo(arg_installation.clientJarPath).completeBaseName());
    command.arguments += sf_arguments(profile.jvmArguments, jvmValues);
    if(!profile.loggingConfig.path.isEmpty())
    {
        const QString path = QDir::toNativeSeparators(GamePaths::assets().filePath(profile.loggingConfig.path));
        command.arguments.append(sf_fill(profile.loggingArgument, {{"path", path}}));
    }

    command.arguments.append(profile.mainClass);
    const QStringList features = address.isEmpty() ? QStringList() : QStringList{"is_quick_play_multiplayer"};
    const QStringList game = sf_arguments(profile.gameArguments, values, features);
    command.arguments += game;

    //Before 1.20 there was no quick play
    if(!address.isEmpty() && !game.contains("--quickPlayMultiplayer"))
        command.arguments += {"--server", server.host(), "--port", QString::number(server.port(DEFAULT_SERVER_PORT))};
    return command;
}
