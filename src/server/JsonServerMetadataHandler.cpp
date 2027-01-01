//---------------------------------------------------------------------------
// Filename: JsonServerMetadataHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JsonServerMetadataHandler.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <memory>

#include "../core/SettingsManager.h"
#include "../instance/InstanceMetadata.h"

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool JsonServerMetadataHandler::saveMetadata(const Server &arg_server)
{
    return InstanceMetadata::save(arg_server);
}

Server *JsonServerMetadataHandler::loadMetadata(const QString &arg_cleanedServerName)
{
    const QDir serversDir(SettingsManager::instance().appSettings()->serversDir());
    auto server = std::make_unique<Server>();
    if(!InstanceMetadata::load(QDir(serversDir.filePath(arg_cleanedServerName)), *server)) return nullptr;
    return server.release();
}
