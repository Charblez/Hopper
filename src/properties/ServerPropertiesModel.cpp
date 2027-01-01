//---------------------------------------------------------------------------
// Filename: ServerPropertiesModel.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerPropertiesModel.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <algorithm>

#include "src/core/Logging.h"
#include "src/properties/ServerPropertiesFile.h"
#include "src/server/Server.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ServerPropertiesModel::ServerPropertiesModel(QObject* argp_parent)
    : QAbstractListModel(argp_parent)
{
    QObject::connect(&m_watcher, &QFileSystemWatcher::fileChanged,
                     this, &ServerPropertiesModel::mf_onDiskChanged);
    QObject::connect(&m_watcher, &QFileSystemWatcher::directoryChanged,
                     this, &ServerPropertiesModel::mf_onDirectoryChanged);
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
QString ServerPropertiesModel::value(const QString& arg_key) const
{
    if(m_edits.contains(arg_key)) return m_edits.value(arg_key);
    const int row = mf_row(arg_key);
    return row >= 0 ? m_rows[row].savedValue : QString();
}

void ServerPropertiesModel::setValue(const QString& arg_key, const QString& arg_value)
{
    const int row = mf_row(arg_key);
    if(row < 0) return;

    const bool wasDirty = dirty();
    if(arg_value == m_rows[row].savedValue) m_edits.remove(arg_key);
    else m_edits.insert(arg_key, arg_value);

    emit dataChanged(index(row), index(row), {VALUE_ROLE, MODIFIED_ROLE});
    if(wasDirty != dirty()) emit dirtyChanged();
    emit editsChanged();
}

bool ServerPropertiesModel::save()
{
    if(!dirty()) return true;

    QString error;
    if(!ServerPropertiesFile::write(mf_path(), m_edits, &error))
    {
        mf_setError(tr("Couldn't save server.properties: %1").arg(error));
        return false;
    }

    for(Row& row : m_rows)
    {
        if(m_edits.contains(row.schema.key)) row.savedValue = m_edits.value(row.schema.key);
    }
    m_edits.clear();
    mf_setError("");

    if(m_changedOnDisk)
    {
        m_changedOnDisk = false;
        emit changedOnDiskChanged();
    }

    emit dataChanged(index(0), index(rowCount() - 1), {VALUE_ROLE, MODIFIED_ROLE});
    emit dirtyChanged();
    emit editsChanged();
    mf_recordStamp();
    mf_watch();
    return true;
}

void ServerPropertiesModel::revert()
{
    if(!dirty()) return;
    m_edits.clear();
    mf_setError("");
    emit dataChanged(index(0), index(rowCount() - 1), {VALUE_ROLE, MODIFIED_ROLE});
    emit dirtyChanged();
    emit editsChanged();
}

void ServerPropertiesModel::revertKey(const QString& arg_key)
{
    const int row = mf_row(arg_key);
    if(row < 0 || !m_edits.contains(arg_key)) return;
    setValue(arg_key, m_rows[row].savedValue);
}

void ServerPropertiesModel::reload()
{
    QList<ServerPropertiesFile::Entry> entries;
    QString error;
    const bool exists = !mf_path().isEmpty() && QFileInfo::exists(mf_path());
    const bool read = exists && ServerPropertiesFile::read(mf_path(), entries, &error);

    beginResetModel();
    m_rows.clear();
    m_edits.clear();
    for(const ServerPropertiesFile::Entry& entry : std::as_const(entries))
        m_rows.append({ServerPropertySchema::describe(entry.key, entry.value), entry.value});

    //Group by category, keeping file order within each
    const QStringList categories = ServerPropertySchema::categories();
    std::stable_sort(m_rows.begin(), m_rows.end(), [&categories](const Row& arg_left, const Row& arg_right)
    {
        return categories.indexOf(arg_left.schema.category) < categories.indexOf(arg_right.schema.category);
    });
    endResetModel();

    m_exists = exists;
    mf_recordStamp();
    mf_setError(exists && !read ? tr("Couldn't read server.properties: %1").arg(error) : QString());

    if(m_changedOnDisk)
    {
        m_changedOnDisk = false;
        emit changedOnDiskChanged();
    }

    mf_watch();
    emit loaded();
    emit dirtyChanged();
    emit editsChanged();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ServerPropertiesModel::rowCount(const QModelIndex& arg_index) const
{
    return arg_index.isValid() ? 0 : m_rows.size();
}

QVariant ServerPropertiesModel::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() >= m_rows.size()) return {};

    const Row& row = m_rows[arg_index.row()];
    switch(arg_role)
    {
        case KEY_ROLE: return row.schema.key;
        case LABEL_ROLE: return row.schema.label;
        case DESCRIPTION_ROLE: return row.schema.description;
        case CATEGORY_ROLE: return row.schema.category;
        case CATEGORY_INDEX_ROLE: return ServerPropertySchema::categories().indexOf(row.schema.category);
        case TYPE_ROLE: return row.schema.type;
        case OPTIONS_ROLE: return row.schema.options;
        case MINIMUM_ROLE: return row.schema.minimum;
        case MAXIMUM_ROLE: return row.schema.maximum;
        case VALUE_ROLE: return m_edits.value(row.schema.key, row.savedValue);
        case MODIFIED_ROLE: return m_edits.contains(row.schema.key);
        default: return {};
    }
}

QHash<int, QByteArray> ServerPropertiesModel::roleNames() const
{
    return {{KEY_ROLE, "key"},
            {LABEL_ROLE, "label"},
            {DESCRIPTION_ROLE, "description"},
            {CATEGORY_ROLE, "category"},
            {CATEGORY_INDEX_ROLE, "categoryIndex"},
            {TYPE_ROLE, "type"},
            {OPTIONS_ROLE, "options"},
            {MINIMUM_ROLE, "minimum"},
            {MAXIMUM_ROLE, "maximum"},
            {VALUE_ROLE, "value"},
            {MODIFIED_ROLE, "modified"}};
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ServerPropertiesModel::server() const { return mp_server; }
bool ServerPropertiesModel::exists() const { return m_exists; }
bool ServerPropertiesModel::dirty() const { return !m_edits.isEmpty(); }
QStringList ServerPropertiesModel::editedLabels() const
{
    QStringList labels;
    for(const Row& row : m_rows)
        if(m_edits.contains(row.schema.key)) labels << row.schema.label;
    return labels;
}

bool ServerPropertiesModel::changedOnDisk() const { return m_changedOnDisk; }
QString ServerPropertiesModel::errorText() const { return m_errorText; }
QStringList ServerPropertiesModel::categories() const { return ServerPropertySchema::categories(); }

void ServerPropertiesModel::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;

    if(mp_server) mp_server->disconnect(this);
    mp_server = argp_server;
    if(mp_server)
        QObject::connect(mp_server, &Server::serverDirChanged, this, &ServerPropertiesModel::reload);

    emit serverChanged();
    reload();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
QString ServerPropertiesModel::mf_path() const
{
    return mp_server ? mp_server->serverDir().filePath("server.properties") : QString();
}

void ServerPropertiesModel::mf_watch()
{
    //Atomic replacements drop the file from the watch list, so re-add it
    if(!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
    if(!m_watcher.directories().isEmpty()) m_watcher.removePaths(m_watcher.directories());
    if(!mp_server) return;

    //The folder catches the file being created or replaced
    const QString dir = mp_server->serverDir().absolutePath();
    if(QFileInfo::exists(dir)) m_watcher.addPath(dir);
    if(QFileInfo::exists(mf_path())) m_watcher.addPath(mf_path());
}

void ServerPropertiesModel::mf_recordStamp()
{
    const QString path = mf_path();
    if(path.isEmpty())
    {
        m_stampValid = false;
        m_lastModifiedMs = 0;
        m_fileSize = -1;
        return;
    }

    const QFileInfo info(path);
    const bool exists = info.exists();
    m_stampValid = true;
    m_lastModifiedMs = exists ? info.lastModified().toMSecsSinceEpoch() : 0;
    m_fileSize = exists ? info.size() : -1;
}

void ServerPropertiesModel::mf_onDirectoryChanged()
{
    const QString path = mf_path();
    if(path.isEmpty()) return;

    const QFileInfo info(path);
    const bool exists = info.exists();
    const qint64 mtime = exists ? info.lastModified().toMSecsSinceEpoch() : 0;
    const qint64 size = exists ? info.size() : -1;
    if(m_stampValid && exists == m_exists && (!exists || (mtime == m_lastModifiedMs && size == m_fileSize)))
        return;

    mf_onDiskChanged();
}

void ServerPropertiesModel::mf_onDiskChanged()
{
    QList<ServerPropertiesFile::Entry> entries;
    const bool exists = QFileInfo::exists(mf_path());
    if(exists) ServerPropertiesFile::read(mf_path(), entries);

    //Ignore folder noise and our own saves
    bool same = exists == m_exists && entries.size() == m_rows.size();
    for(const ServerPropertiesFile::Entry& entry : std::as_const(entries))
    {
        if(!same) break;
        const int row = mf_row(entry.key);
        same = row >= 0 && m_rows[row].savedValue == entry.value;
    }

    if(same)
    {
        mf_recordStamp();
        mf_watch();
        return;
    }

    //Don't throw away edits; let the user choose to reload
    if(dirty())
    {
        if(!m_changedOnDisk)
        {
            m_changedOnDisk = true;
            emit changedOnDiskChanged();
        }
        mf_watch();
        return;
    }

    qCDebug(FS) << "server.properties changed on disk, reloading";
    reload();
}

void ServerPropertiesModel::mf_setError(const QString& arg_error)
{
    if(arg_error == m_errorText) return;
    m_errorText = arg_error;
    if(!arg_error.isEmpty()) qCWarning(FS) << arg_error;
    emit errorTextChanged();
}

int ServerPropertiesModel::mf_row(const QString& arg_key) const
{
    for(int i = 0; i < m_rows.size(); ++i)
    {
        if(m_rows[i].schema.key == arg_key) return i;
    }
    return -1;
}
