//---------------------------------------------------------------------------
// Filename: ServerFetcher.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerFetcher.h"
//---------------------------------------------------------------------------

#include <QJsonDocument>
#include <QJsonObject>

#include "../core/Logging.h"
#include "../core/SettingsManager.h"
#include "../server/ServerValidator.h"
#include "../server/JsonServerMetadataHandler.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
QList<Server*> *ServerFetcher::fetchServers()
{
    QList<Server*>* mp_servers = new QList<Server*>;

    QFileInfoList infoList = QDir(SettingsManager::instance().appSettings()->serversDir()).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for(const QFileInfo& info : infoList)
    {
        QDir serverDir = info.absoluteFilePath();
        QString serverName = info.fileName();

        //Load server and get report
        Server* p_server = JsonServerMetadataHandler::loadMetadata(serverName);
        ServerValidationReport report = ServerValidator::validate(serverName,
                                                                  p_server ? p_server->flavorInfo().flavor
                                                                           : FlavorInfo::VANILLA);

        // FILL IN LATER -> skip for now if no metadata
        if(!report.metadataPresent)
        {
            if(p_server) delete p_server;
            qCWarning(SERVER) << "Metadata missing in" << serverName;
            continue;
        };

        //Set servers status and save
        if(p_server)
        {
            p_server->setHasIcon(report.hasIcon);
            p_server->setStatus(report.valid ? Server::STOPPED : Server::BROKEN);
            mp_servers->append(p_server);
            qCDebug(SERVER) << "Fetched server:" << p_server->name() << '\n'
                            << "Metadata" << report.metadataPresent << '\n'
                            << "Server Jar" << report.serverJarPresent <<'\n'
                            << "EULA" << report.eulaPresent <<'\n'
                            << "EULA signed" << report.eulaSigned <<'\n'
                            << "Properties" << report.propertiesPresent <<'\n'
                            << "World" << report.worldPresent <<'\n'
                            << "Has Icon" << report.hasIcon;
        }
    }

    return mp_servers;
}
