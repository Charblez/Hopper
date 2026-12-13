//---------------------------------------------------------------------------
// Filename: ServerLaunchResolver.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerLaunchResolver.h"
//---------------------------------------------------------------------------

#include <QDirIterator>
#include <QFileInfo>

#include "../server/Server.h"
#include "../version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#ifdef Q_OS_WIN
#define ARGS_FILE_NAME "win_args.txt"
#else
#define ARGS_FILE_NAME "unix_args.txt"
#endif

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    QString sf_librariesPath(FlavorInfo::eFlavors arg_flavor)
    {
        switch(arg_flavor)
        {
            case FlavorInfo::FORGE: return "libraries/net/minecraftforge/forge";
            case FlavorInfo::NEOFORGE: return "libraries/net/neoforged/neoforge";
            default: return {};
        }
    }

    QString sf_jarPrefix(FlavorInfo::eFlavors arg_flavor)
    {
        switch(arg_flavor)
        {
            case FlavorInfo::FORGE: return "forge-";
            case FlavorInfo::NEOFORGE: return "neoforge-";
            default: return {};
        }
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
ServerLaunchCommand ServerLaunchResolver::resolve(const Server& arg_server)
{
    ServerLaunchCommand command;
    command.program = arg_server.javaBinary().trimmed().isEmpty() ? QStringLiteral("java")
                                                                  : arg_server.javaBinary().trimmed();

    const QStringList target = targetArguments(arg_server.serverDir(), arg_server.flavorInfo().flavor);
    if(target.isEmpty())
    {
        command.error = QObject::tr("No server jar or launch files were found in the server folder.");
        return command;
    }

    command.arguments = {QString("-Xms%1M").arg(arg_server.javaXms()),
                         QString("-Xmx%1M").arg(arg_server.javaXmx())};

    // Older metadata stored an empty settings string as [""]. Before
    // -jar, Java interprets that empty token as the main class to run.
    for(const QString& argument : arg_server.javaArgs())
        if(!argument.trimmed().isEmpty()) command.arguments.append(argument);

    command.arguments += target;
    command.arguments.append("nogui");
    return command;
}

QStringList ServerLaunchResolver::targetArguments(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor)
{
    const QString argsFile = mf_argsFile(arg_serverDir, arg_flavor);
    if(!argsFile.isEmpty()) return {"@" + argsFile};

    const QString runnableJar = mf_runnableJar(arg_serverDir, arg_flavor);
    if(!runnableJar.isEmpty()) return {"-jar", runnableJar};

    if(QFileInfo::exists(arg_serverDir.filePath("server.jar"))) return {"-jar", "server.jar"};
    return {};
}

bool ServerLaunchResolver::hasLaunchTarget(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor)
{
    return !targetArguments(arg_serverDir, arg_flavor).isEmpty();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString ServerLaunchResolver::mf_argsFile(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor)
{
    const QString librariesPath = sf_librariesPath(arg_flavor);
    if(librariesPath.isEmpty() || !arg_serverDir.exists(librariesPath)) return {};

    //One folder per installed version; launch the newest. Forge folders are
    //"<minecraft>-<forge>", NeoForge folders are just its version.
    QString newestVersion;
    QString newestFile;
    QDirIterator it(arg_serverDir.filePath(librariesPath), {ARGS_FILE_NAME}, QDir::Files,
                    QDirIterator::Subdirectories);
    while(it.hasNext())
    {
        const QFileInfo info(it.next());
        const QString folder = info.dir().dirName();
        const QString version = arg_flavor == FlavorInfo::FORGE ? folder.section('-', 1, 1) : folder;
        if(newestFile.isEmpty() || VersionUtils::compare(version, newestVersion) > 0)
        {
            newestVersion = version;
            newestFile = info.absoluteFilePath();
        }
    }

    return newestFile.isEmpty() ? QString() : arg_serverDir.relativeFilePath(newestFile);
}

QString ServerLaunchResolver::mf_runnableJar(const QDir& arg_serverDir, FlavorInfo::eFlavors arg_flavor)
{
    const QString prefix = sf_jarPrefix(arg_flavor);
    if(prefix.isEmpty()) return {};

    const QStringList jars = arg_serverDir.entryList({prefix + "*.jar"}, QDir::Files, QDir::Name);
    for(auto it = jars.crbegin(); it != jars.crend(); ++it)
    {
        if(!it->contains("-installer", Qt::CaseInsensitive)) return *it;
    }
    return {};
}
