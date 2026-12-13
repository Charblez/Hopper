//---------------------------------------------------------------------------
// Filename: ServerFileLocationsModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerFileLocationsModel.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QUrl>

#include "src/properties/ServerPropertiesFile.h"
#include "src/server/Server.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ServerFileLocationsModel::ServerFileLocationsModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
bool ServerFileLocationsModel::open(const QString& arg_key)
{
    //Copied because refreshing rebuilds the list
    const Location* p_found = mf_find(arg_key);
    if(!p_found) return false;
    const Location location = *p_found;

    if(!QFileInfo(location.path).isDir())
    {
        if(!location.creatable || !QDir().mkpath(location.path))
        {
            emit openFailed(tr("%1 doesn't exist yet.").arg(location.label));
            return false;
        }
        refresh();
    }

    if(!QDesktopServices::openUrl(QUrl::fromLocalFile(location.path)))
    {
        emit openFailed(tr("Couldn't open %1.").arg(QDir::toNativeSeparators(location.path)));
        return false;
    }
    return true;
}

bool ServerFileLocationsModel::copyPath(const QString& arg_key) const
{
    const Location* p_location = mf_find(arg_key);
    if(!p_location || !QGuiApplication::clipboard()) return false;

    QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(p_location->path));
    return true;
}

void ServerFileLocationsModel::refresh()
{
    beginResetModel();
    m_locations.clear();

    if(mp_server)
    {
        const QDir serverDir = mp_server->serverDir();
        const QString levelName = ServerPropertiesFile::value(serverDir.filePath("server.properties"),
                                                              "level-name", "world");
        const FlavorInfo flavorInfo = mp_server->flavorInfo();
        const QString contentDir = flavorInfo.contentDirName();

        m_locations.append({"server", tr("Server folder"), tr("Everything that makes up this server."),
                            serverDir.absolutePath()});
        m_locations.append({"world", tr("World"), tr("Saved world data. Created the first time the server starts."),
                            serverDir.absoluteFilePath(levelName)});

        if(contentDir == "plugins")
        {
            m_locations.append({"content", tr("Plugins"), tr("Drop plugin jars here, then restart the server."),
                                serverDir.absoluteFilePath(contentDir), true});
        }
        else if(contentDir == "mods")
        {
            m_locations.append({"content", tr("Mods"), tr("Drop mod jars here, then restart the server."),
                                serverDir.absoluteFilePath(contentDir), true});
            m_locations.append({"config", tr("Mod config"), tr("Settings files for installed mods."),
                                serverDir.absoluteFilePath("config"), true});
        }

        m_locations.append({"logs", tr("Logs"), tr("Server output from this and previous runs."),
                            serverDir.absoluteFilePath("logs"), true});
        m_locations.append({"crashReports", tr("Crash reports"), tr("Details written when the server crashes."),
                            serverDir.absoluteFilePath("crash-reports")});
    }

    endResetModel();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ServerFileLocationsModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_locations.size();
}

QVariant ServerFileLocationsModel::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() >= m_locations.size()) return {};

    const Location& location = m_locations[arg_index.row()];
    switch(arg_role)
    {
        case KEY_ROLE: return location.key;
        case LABEL_ROLE: return location.label;
        case DESCRIPTION_ROLE: return location.description;
        case PATH_ROLE: return QDir::toNativeSeparators(location.path);
        case EXISTS_ROLE: return QFileInfo(location.path).isDir();
        case CREATABLE_ROLE: return location.creatable;
        default: return {};
    }
}

QHash<int, QByteArray> ServerFileLocationsModel::roleNames() const
{
    return {{KEY_ROLE, "key"},
            {LABEL_ROLE, "label"},
            {DESCRIPTION_ROLE, "description"},
            {PATH_ROLE, "path"},
            {EXISTS_ROLE, "exists"},
            {CREATABLE_ROLE, "creatable"}};
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ServerFileLocationsModel::server() const { return mp_server; }

void ServerFileLocationsModel::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    if(mp_server) mp_server->disconnect(this);
    mp_server = argp_server;

    //Starting a server creates its world and logs
    if(mp_server)
        QObject::connect(mp_server, &Server::statusChanged, this, &ServerFileLocationsModel::refresh);

    emit serverChanged();
    refresh();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
const ServerFileLocationsModel::Location* ServerFileLocationsModel::mf_find(const QString& arg_key) const
{
    for(const Location& location : m_locations)
    {
        if(location.key == arg_key) return &location;
    }
    return nullptr;
}
