//---------------------------------------------------------------------------
// Filename: LogFilesModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LogFilesModel.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QLocale>
#include <algorithm>

#include "src/instance/GameInstance.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
LogFilesModel::LogFilesModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent)
{
    //New runs rotate latest.log into an archive
    QObject::connect(&m_watcher, &QFileSystemWatcher::directoryChanged,
                     this, &LogFilesModel::refresh);
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void LogFilesModel::refresh()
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
int LogFilesModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_files.size();
}

QVariant LogFilesModel::data(const QModelIndex& arg_index, int arg_role) const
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

QHash<int, QByteArray> LogFilesModel::roleNames() const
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
GameInstance* LogFilesModel::instance() const { return mp_instance; }

void LogFilesModel::setInstance(GameInstance* argp_instance)
{
    if(argp_instance == mp_instance) return;

    if(mp_instance) mp_instance->disconnect(this);
    mp_instance = argp_instance;

    //The logs folder appears when the server first starts
    if(mp_instance)
        QObject::connect(mp_instance, &GameInstance::statusChanged, this, &LogFilesModel::refresh);

    emit instanceChanged();
    refresh();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString LogFilesModel::mf_logsDir() const
{
    return mp_instance ? mp_instance->dir().absoluteFilePath("logs") : QString();
}

QString LogFilesModel::mf_sizeText(qint64 arg_bytes)
{
    return QLocale().formattedDataSize(arg_bytes, 1, QLocale::DataSizeTraditionalFormat);
}
