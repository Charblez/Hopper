//---------------------------------------------------------------------------
// Filename: ServerLogFilesModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerLogFilesModel.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QLocale>
#include <algorithm>

#include "src/server/Server.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ServerLogFilesModel::ServerLogFilesModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent)
{
    //New runs rotate latest.log into an archive
    QObject::connect(&m_watcher, &QFileSystemWatcher::directoryChanged,
                     this, &ServerLogFilesModel::refresh);
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ServerLogFilesModel::refresh()
{
    beginResetModel();
    m_files.clear();

    const QDir logsDir(mf_logsDir());
    if(!mf_logsDir().isEmpty() && logsDir.exists())
    {
        const QFileInfoList infos = logsDir.entryInfoList({"*.log", "*.log.gz", "*.txt"}, QDir::Files);
        for(const QFileInfo& info : infos)
            m_files.append({info.fileName(), info.absoluteFilePath(), info.size(), info.lastModified()});

        std::sort(m_files.begin(), m_files.end(), [](const LogFile& arg_left, const LogFile& arg_right)
        {
            if((arg_left.name == "latest.log") != (arg_right.name == "latest.log"))
                return arg_left.name == "latest.log";
            return arg_left.modified > arg_right.modified;
        });
    }
    endResetModel();
    emit countChanged();

    if(!m_watcher.directories().isEmpty()) m_watcher.removePaths(m_watcher.directories());
    if(logsDir.exists()) m_watcher.addPath(logsDir.absolutePath());
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ServerLogFilesModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_files.size();
}

QVariant ServerLogFilesModel::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() >= m_files.size()) return {};

    const LogFile& file = m_files[arg_index.row()];
    switch(arg_role)
    {
        case NAME_ROLE: return file.name;
        case PATH_ROLE: return file.path;
        case SIZE_ROLE: return mf_sizeText(file.size);
        case MODIFIED_ROLE: return QLocale().toString(file.modified, QLocale::ShortFormat);
        case LATEST_ROLE: return file.name == "latest.log";
        default: return {};
    }
}

QHash<int, QByteArray> ServerLogFilesModel::roleNames() const
{
    return {{NAME_ROLE, "name"},
            {PATH_ROLE, "path"},
            {SIZE_ROLE, "size"},
            {MODIFIED_ROLE, "modified"},
            {LATEST_ROLE, "latest"}};
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ServerLogFilesModel::server() const { return mp_server; }

void ServerLogFilesModel::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    if(mp_server) mp_server->disconnect(this);
    mp_server = argp_server;

    //The logs folder appears when the server first starts
    if(mp_server)
        QObject::connect(mp_server, &Server::statusChanged, this, &ServerLogFilesModel::refresh);

    emit serverChanged();
    refresh();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString ServerLogFilesModel::mf_logsDir() const
{
    return mp_server ? mp_server->serverDir().absoluteFilePath("logs") : QString();
}

QString ServerLogFilesModel::mf_sizeText(qint64 arg_bytes)
{
    return QLocale().formattedDataSize(arg_bytes, 1, QLocale::DataSizeTraditionalFormat);
}
