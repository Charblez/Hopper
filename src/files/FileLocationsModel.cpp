//---------------------------------------------------------------------------
// Filename: FileLocationsModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FileLocationsModel.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QUrl>

#include "src/properties/ServerPropertiesFile.h"
#include "src/instance/GameInstance.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
FileLocationsModel::FileLocationsModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent) {}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
bool FileLocationsModel::open(const QString& arg_key)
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

bool FileLocationsModel::copyPath(const QString& arg_key) const
{
    const Location* p_location = mf_find(arg_key);
    if(!p_location || !QGuiApplication::clipboard()) return false;

    QGuiApplication::clipboard()->setText(QDir::toNativeSeparators(p_location->path));
    return true;
}

void FileLocationsModel::refresh()
{
    beginResetModel();
    m_locations.clear();

    if(mp_instance)
    {
        if(mp_instance->isClient()) mf_addClientLocations();
        else mf_addServerLocations();
    }

    endResetModel();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int FileLocationsModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_locations.size();
}

QVariant FileLocationsModel::data(const QModelIndex& arg_index, int arg_role) const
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

QHash<int, QByteArray> FileLocationsModel::roleNames() const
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
GameInstance* FileLocationsModel::instance() const { return mp_instance; }

void FileLocationsModel::setInstance(GameInstance* argp_instance)
{
    if(argp_instance == mp_instance) return;

    if(mp_instance) mp_instance->disconnect(this);
    mp_instance = argp_instance;

    //Starting a server creates its world and logs
    if(mp_instance)
        QObject::connect(mp_instance, &GameInstance::statusChanged, this, &FileLocationsModel::refresh);

    emit instanceChanged();
    refresh();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void FileLocationsModel::mf_addServerLocations()
{
    const QDir instanceDir = mp_instance->dir();
    const QString levelName = ServerPropertiesFile::value(instanceDir.filePath("server.properties"),
                                                          "level-name", "world");
    const FlavorInfo flavorInfo = mp_instance->flavorInfo();
    const QString contentDir = flavorInfo.contentDirName();

    m_locations.append({"server", tr("Server folder"), tr("Everything that makes up this server."),
                        instanceDir.absolutePath()});
    m_locations.append({"world", tr("World"), tr("Saved world data. Created the first time the server starts."),
                        instanceDir.absoluteFilePath(levelName)});

    if(contentDir == "plugins")
    {
        m_locations.append({"content", tr("Plugins"), tr("Drop plugin jars here, then restart the server."),
                            instanceDir.absoluteFilePath(contentDir), true});
    }
    else if(contentDir == "mods")
    {
        m_locations.append({"content", tr("Mods"), tr("Drop mod jars here, then restart the server."),
                            instanceDir.absoluteFilePath(contentDir), true});
        m_locations.append({"config", tr("Mod config"), tr("Settings files for installed mods."),
                            instanceDir.absoluteFilePath("config"), true});
    }

    m_locations.append({"logs", tr("Logs"), tr("Server output from this and previous runs."),
                        instanceDir.absoluteFilePath("logs"), true});
    m_locations.append({"crashReports", tr("Crash reports"), tr("Details written when the server crashes."),
                        instanceDir.absoluteFilePath("crash-reports")});
}

void FileLocationsModel::mf_addClientLocations()
{
    const QDir instanceDir = mp_instance->dir();
    m_locations.append({"client", tr("Client folder"), tr("Everything that makes up this client."),
                        instanceDir.absolutePath()});
    m_locations.append({"saves", tr("Worlds"), tr("Your singleplayer worlds."),
                        instanceDir.absoluteFilePath("saves"), true});

    if(!mp_instance->flavorInfo().contentDirName().isEmpty())
    {
        m_locations.append({"content", tr("Mods"), tr("Drop mod jars here, then restart the game."),
                            instanceDir.absoluteFilePath(mp_instance->flavorInfo().contentDirName()), true});
        m_locations.append({"config", tr("Mod config"), tr("Settings files for installed mods."),
                            instanceDir.absoluteFilePath("config"), true});
    }

    m_locations.append({"resourcePacks", tr("Resource packs"), tr("Drop resource packs here, then pick them in the game."),
                        instanceDir.absoluteFilePath("resourcepacks"), true});
    m_locations.append({"screenshots", tr("Screenshots"), tr("Pictures taken with F2."),
                        instanceDir.absoluteFilePath("screenshots")});
    m_locations.append({"logs", tr("Logs"), tr("Game output from this and previous runs."),
                        instanceDir.absoluteFilePath("logs"), true});
    m_locations.append({"crashReports", tr("Crash reports"), tr("Details written when the game crashes."),
                        instanceDir.absoluteFilePath("crash-reports")});
}

const FileLocationsModel::Location* FileLocationsModel::mf_find(const QString& arg_key) const
{
    for(const Location& location : m_locations)
    {
        if(location.key == arg_key) return &location;
    }
    return nullptr;
}
