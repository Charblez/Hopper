//---------------------------------------------------------------------------
// Filename: ServerValidator.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerValidator.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QTextStream>

#include "src/core/SettingsManager.h"
#include "src/server/ServerLaunchResolver.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
ServerValidationReport ServerValidator::validate(QString arg_cleanedServerName,
                                                 FlavorInfo::eFlavors arg_flavor)
{
    ServerValidationReport ret;

    QDir serverDir = QDir(SettingsManager::instance().appSettings()->serversDir()).filePath(arg_cleanedServerName);

    if(!serverDir.exists())
    {
        return ret;
    }

    //Check for eula, properties, and metadata files
    QStringList files = serverDir.entryList(QDir::Files);
    ret.eulaPresent = files.contains("eula.txt");
    ret.metadataPresent = files.contains("metadata.json");
    ret.propertiesPresent = files.contains("server.properties");
    ret.serverJarPresent = ServerLaunchResolver::hasLaunchTarget(serverDir, arg_flavor);
    ret.hasIcon = files.contains("server-icon.png") && files.contains("icon.png");

    //Check for eula signage
    if(ret.eulaPresent)
    {
        QFile eulaFile(serverDir.filePath("eula.txt"));

        if(eulaFile.open(QIODevice::ReadOnly))
        {
            QString eulaContents = eulaFile.readAll();
            ret.eulaSigned = eulaContents.contains("eula=true");
            eulaFile.close();
        }
    }

    //Check world file from properties name
    if(ret.propertiesPresent)
    {
        QFile propertiesFile(serverDir.filePath("server.properties"));

        if(propertiesFile.open(QIODevice::ReadOnly))
        {
            QString levelName;
            QTextStream fileContents(&propertiesFile);
            while(!fileContents.atEnd())
            {
                QString line = fileContents.readLine().trimmed();

                if(line.startsWith("level-name="))
                {
                    levelName = line.section('=', 1);
                }
                else continue;
            }
            propertiesFile.close();

            if(!levelName.isEmpty())
            {
                QStringList dirs = serverDir.entryList(QDir::Dirs);
                ret.worldPresent = dirs.contains(levelName);
            }
        }
    }

    //Set valid and allMissing
    ret.valid = ret.eulaPresent && ret.eulaSigned && ret.metadataPresent
                && ret.propertiesPresent && ret.serverJarPresent && ret.worldPresent;
    ret.allMissing = !(ret.eulaPresent || ret.eulaSigned || ret.metadataPresent
                       || ret.propertiesPresent || ret.serverJarPresent || ret.worldPresent);
    return ret;
}
