//---------------------------------------------------------------------------
// Filename: ServerLogFilesModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerLogFilesModel.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QHash>
#include <QLocale>
#include <QSet>
#include <algorithm>

#include "src/server/Server.h"

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    bool sf_sameOrder(const QList<QString>& arg_oldPaths, const QList<QString>& arg_newPaths)
    {
        QHash<QString, qsizetype> newIndex;
        for(qsizetype i = 0; i < arg_newPaths.size(); ++i) newIndex.insert(arg_newPaths[i], i);

        qsizetype prev = -1;
        for(const QString& path : arg_oldPaths)
        {
            const auto it = newIndex.constFind(path);
            if(it == newIndex.constEnd()) continue;
            if(it.value() < prev) return false;
            prev = it.value();
        }
        return true;
    }
}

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
    QList<LogFile> updated;
    const QString logsPath = mf_logsDir();
    const QDir logsDir(logsPath);
    const bool dirExists = !logsPath.isEmpty() && logsDir.exists();
    if(dirExists)
    {
        const QFileInfoList infos = logsDir.entryInfoList({"*.log", "*.log.gz", "*.txt"}, QDir::Files);
        updated.reserve(infos.size());
        for(const QFileInfo& info : infos)
            updated.append({info.fileName(), info.absoluteFilePath(), info.size(), info.lastModified()});

        std::sort(updated.begin(), updated.end(), [](const LogFile& arg_left, const LogFile& arg_right)
        {
            if((arg_left.name == "latest.log") != (arg_right.name == "latest.log"))
                return arg_left.name == "latest.log";
            return arg_left.modified > arg_right.modified;
        });
    }

    const QStringList watchedDirs = m_watcher.directories();
    const QString targetDir = dirExists ? logsDir.absolutePath() : QString();
    if(targetDir.isEmpty())
    {
        if(!watchedDirs.isEmpty()) m_watcher.removePaths(watchedDirs);
    }
    else if(watchedDirs.size() != 1 || watchedDirs.first() != targetDir)
    {
        if(!watchedDirs.isEmpty()) m_watcher.removePaths(watchedDirs);
        m_watcher.addPath(targetDir);
    }

    const qsizetype oldCount = m_files.size();
    QList<QString> oldPaths;
    oldPaths.reserve(oldCount);
    for(const LogFile& file : std::as_const(m_files)) oldPaths.append(file.path);

    QList<QString> newPaths;
    newPaths.reserve(updated.size());
    for(const LogFile& file : std::as_const(updated)) newPaths.append(file.path);

    if(oldPaths == newPaths)
    {
        for(qsizetype row = 0; row < updated.size(); ++row)
        {
            QList<int> changedRoles;
            if(m_files[row].name != updated[row].name) changedRoles << NAME_ROLE << LATEST_ROLE;
            if(m_files[row].size != updated[row].size) changedRoles << SIZE_ROLE;
            if(m_files[row].modified != updated[row].modified) changedRoles << MODIFIED_ROLE;
            if(!changedRoles.isEmpty())
            {
                m_files[row] = updated[row];
                const QModelIndex idx = index(int(row));
                emit dataChanged(idx, idx, changedRoles);
            }
        }
        return;
    }

    if(!m_files.isEmpty() && !updated.isEmpty() && sf_sameOrder(oldPaths, newPaths))
    {
        const QSet<QString> newSet(newPaths.cbegin(), newPaths.cend());
        for(qsizetype row = m_files.size() - 1; row >= 0; --row)
        {
            if(!newSet.contains(m_files[row].path))
            {
                beginRemoveRows(QModelIndex(), int(row), int(row));
                m_files.removeAt(row);
                endRemoveRows();
            }
        }

        for(qsizetype row = 0; row < updated.size(); ++row)
        {
            if(row < m_files.size() && m_files[row].path == updated[row].path)
            {
                QList<int> changedRoles;
                if(m_files[row].name != updated[row].name) changedRoles << NAME_ROLE << LATEST_ROLE;
                if(m_files[row].size != updated[row].size) changedRoles << SIZE_ROLE;
                if(m_files[row].modified != updated[row].modified) changedRoles << MODIFIED_ROLE;
                if(!changedRoles.isEmpty())
                {
                    m_files[row] = updated[row];
                    const QModelIndex idx = index(int(row));
                    emit dataChanged(idx, idx, changedRoles);
                }
            }
            else
            {
                beginInsertRows(QModelIndex(), int(row), int(row));
                m_files.insert(row, updated[row]);
                endInsertRows();
            }
        }
    }
    else
    {
        beginResetModel();
        m_files = std::move(updated);
        endResetModel();
    }

    if(m_files.size() != oldCount) emit countChanged();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ServerLogFilesModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : int(m_files.size());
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
